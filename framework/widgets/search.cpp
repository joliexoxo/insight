#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "headers/fonts.h"
#include "helpers/pages/pages.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"
#include <cctype>
#include <cstring>
#include <string>

namespace widgets
{
    namespace
    {
        namespace se = element::search;

        struct result_t
        {
            int tab;
            int subtab;
        };

        bool contains(const char *text, const char *query)
        {
            std::string a(text), b(query);
            for (char &c : a) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (char &c : b) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return a.find(b) != std::string::npos;
        }

        ImU32 mix(ImU32 a, ImU32 b, float t)
        {
            return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
        }

        float animate(ImGuiStorage *storage, ImGuiID key, float target)
        {
            float value = ImLerp(storage->GetFloat(key, 0.0f), target, ImMin(1.0f, ImGui::GetIO().DeltaTime * se::animation_speed));
            if (ImFabs(value - target) < 0.005f) value = target;
            storage->SetFloat(key, value);
            return value;
        }

        void go_to(const result_t &result, int *tab, bool *open, char *query)
        {
            *tab = result.tab;
            if (int *sub = pages::subtab(result.tab)) *sub = result.subtab;
            *open = false;
            query[0] = '\0';
        }
    }

    void search(bool *open, int *tab, const char *const *tab_titles, int tab_count)
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return;

        namespace hd = element::header;
        static char query[64] = {};
        ImGuiStorage *storage = ImGui::GetStateStorage();
        const ImGuiID id = window->GetID("##header_search_box");
        const float shown = animate(storage, id, *open ? 1.0f : 0.0f);
        if (shown <= 0.0f) return;

        const ImVec2 origin = window->Pos;
        const float icon_x = origin.x + window->Size.x - hd::padding_right - (hd::search_size + hd::actions_spacing + hd::close_size);
        const float box_w = IM_TRUNC(se::width * shown);
        const ImVec2 min(icon_x - se::icon_spacing - box_w, IM_TRUNC(origin.y + hd::actions_y + (hd::search_size - se::height) * 0.5f));
        const ImRect box(min, min + ImVec2(box_w, se::height));

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * shown);
        ImDrawList *draw = window->DrawList;
        const bool focused = ImGui::GetActiveID() == window->GetID("##search_input");
        const float focus = animate(storage, id + 1, focused ? 1.0f : 0.0f);
        draw->AddRectFilled(box.Min, box.Max, ImGui::GetColorU32(color::dropdown_background), se::rounding);
        draw->AddRect(box.Min, box.Max, ImGui::GetColorU32(mix(color::dropdown_border, color::accent, focus * 0.6f)), se::rounding, 0, se::border);

        ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
        bool enter = false;
        if (box_w > se::padding_x * 2.0f)
        {
            const ImGuiID input_id = window->GetID("##search_input");
            const float pad_y = IM_TRUNC((se::height - font->FontSize) * 0.5f);
            const ImVec2 text_pos(box.Min.x + se::padding_x, text::centered_y(font, box.Min.y, se::height));
            ImGui::PushFont(font);
            ImGui::SetCursorScreenPos(box.Min);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(se::padding_x, pad_y + se::text_offset));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, mix(color::dropdown_background, color::accent, 0.45f));
            ImGui::SetNextItemWidth(box_w);
            if (*open && storage->GetInt(id + 2, 0) == 0) ImGui::SetKeyboardFocusHere();
            storage->SetInt(id + 2, *open ? 1 : 0);
            enter = ImGui::InputText("##search_input", query, sizeof(query), ImGuiInputTextFlags_EnterReturnsTrue);
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar();
            ImGui::PopFont();

            draw->PushClipRect(box.Min + ImVec2(se::padding_x * 0.5f, 0.0f), box.Max - ImVec2(se::padding_x * 0.5f, 0.0f), true);
            ImGuiInputTextState *state = ImGui::GetInputTextState(input_id);
            const float scroll = state ? state->ScrollX : 0.0f;
            if (query[0]) draw->AddText(font, font->FontSize, ImVec2(text_pos.x - scroll, text_pos.y), ImGui::GetColorU32(color::text), query);
            else draw->AddText(font, font->FontSize, text_pos, ImGui::GetColorU32(color::slider_value), "search...");

            if (state && ImGui::GetActiveID() == input_id)
            {
                const int cursor = ImClamp(state->GetCursorPos(), 0, static_cast<int>(strlen(query)));
                const float target = text_pos.x + font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, query, query + cursor).x - scroll;
                if (storage->GetFloat(id + 5, -1.0f) != target)
                {
                    storage->SetFloat(id + 5, target);
                    storage->SetFloat(id + 6, static_cast<float>(ImGui::GetTime()));
                }
                float x = storage->GetFloat(id + 4, target);
                x = ImLerp(x, target, ImMin(1.0f, ImGui::GetIO().DeltaTime * se::caret_speed));
                if (ImFabs(x - target) < 0.05f) x = target;
                storage->SetFloat(id + 4, x);
                const float since = static_cast<float>(ImGui::GetTime()) - storage->GetFloat(id + 6, 0.0f);
                const float blink = since < se::caret_hold ? 1.0f : 0.5f + 0.5f * ImCos((since - se::caret_hold) * se::caret_blink);
                const float cx = IM_ROUND(x);
                ImVec4 caret = ImGui::ColorConvertU32ToFloat4(color::accent);
                caret.w *= blink;
                draw->AddRectFilled(ImVec2(cx, text_pos.y), ImVec2(cx + se::caret_width, text_pos.y + font->FontSize), ImGui::GetColorU32(caret));
            }
            else storage->SetFloat(id + 4, text_pos.x);
            draw->PopClipRect();
        }

        ImVector<result_t> results;
        if (query[0])
            for (int t = 0; t < tab_count; ++t)
            {
                const auto &names = pages::subtabs(t);
                for (int s = 0; s < static_cast<int>(names.size()) && results.Size < se::max_results; ++s)
                    if (contains(names[s], query) || contains(tab_titles[t], query)) results.push_back({t, s});
            }

        const float list_h = animate(storage, id + 3, *open && results.Size > 0 ? results.Size * se::item_height + se::list_padding * 2.0f : 0.0f);
        bool clicked_inside = box.Contains(ImGui::GetIO().MousePos);
        if (list_h > 1.0f)
        {
            const ImVec2 list_pos(box.Min.x, box.Max.y + se::results_spacing);
            ImGui::SetNextWindowPos(list_pos);
            ImGui::SetNextWindowSize(ImVec2(box_w, IM_TRUNC(list_h)));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, se::rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, se::border);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, color::dropdown_background);
            ImGui::PushStyleColor(ImGuiCol_Border, color::dropdown_border);
            ImGui::Begin("##search_results", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            ImGuiWindow *list = ImGui::GetCurrentWindow();
            clicked_inside |= list->Rect().Contains(ImGui::GetIO().MousePos);
            ImFont *small = fonts::value ? fonts::value : font;
            for (int i = 0; i < results.Size; ++i)
            {
                const result_t &r = results[i];
                const ImVec2 row_min = list->Pos + ImVec2(se::list_padding, se::list_padding + i * se::item_height);
                const ImRect row(row_min, row_min + ImVec2(box_w - se::list_padding * 2.0f, se::item_height));
                ImGui::PushID(i);
                const ImGuiID rid = ImGui::GetID("##result");
                ImGui::PopID();
                bool hovered = false, held = false;
                if (ImGui::ItemAdd(row, rid) && ImGui::ButtonBehavior(row, rid, &hovered, &held)) go_to(r, tab, open, query);
                if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                const float h = animate(storage, rid, hovered ? 1.0f : 0.0f);
                if (h > 0.0f) list->DrawList->AddRectFilled(row.Min, row.Max, ImGui::GetColorU32(mix(color::dropdown_background, color::dropdown_hovered, h)), se::row_rounding);
                const char *sub = pages::subtabs(r.tab)[r.subtab];
                const float text_x = box.Min.x + se::padding_x;
                list->DrawList->AddText(font, font->FontSize, ImVec2(IM_TRUNC(text_x), text::centered_y(font, row.Min.y, se::item_height)), ImGui::GetColorU32(mix(color::text, color::subtab_active, h)), sub);
                const float tw = small->CalcTextSizeA(small->FontSize, FLT_MAX, 0.0f, tab_titles[r.tab]).x;
                list->DrawList->AddText(small, small->FontSize, ImVec2(IM_TRUNC(box.Max.x - se::padding_x - tw), text::centered_y(small, row.Min.y, se::item_height)), ImGui::GetColorU32(mix(color::slider_value, color::text, h * 0.5f)), tab_titles[r.tab]);
            }
            ImGui::End();
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(4);
        }
        ImGui::PopStyleVar();

        if (*open && enter && results.Size > 0) go_to(results[0], tab, open, query);
        const bool escape_free = variables::capturing_keybind == 0 && variables::open_picker == 0 && variables::open_dropdown == 0 && !variables::profile_open && variables::escape_frame != ImGui::GetFrameCount();
        if (*open && escape_free && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            *open = false;
            variables::escape_frame = ImGui::GetFrameCount();
        }
        const ImVec2 icon_min(icon_x, origin.y + hd::actions_y);
        const bool on_icon = ImRect(icon_min, icon_min + ImVec2(hd::search_size, hd::search_size)).Contains(ImGui::GetIO().MousePos);
        if (*open && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !clicked_inside && !on_icon) *open = false;
        if (!*open) query[0] = '\0';
    }
}
