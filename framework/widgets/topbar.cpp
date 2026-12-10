#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "helpers/texture/logo.h"
#include "helpers/texture/tab_icons.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "headers/fonts.h"
#include "settings/element.h"

namespace widgets
{
    namespace
    {
        ImU32 lerp_color(ImU32 a, ImU32 b, float t)
        {
            return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
        }

        bool icon_button(const char *str_id, const ImRect &rect, ImU32 *col)
        {
            const ImGuiID id = ImGui::GetID(str_id);
            if (!ImGui::ItemAdd(rect, id)) return false;

            bool hovered = false, held = false;
            const bool pressed = ImGui::ButtonBehavior(rect, id, &hovered, &held);
            if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

            ImGuiStorage *storage = ImGui::GetStateStorage();
            float hover = storage->GetFloat(id, 0.0f);
            const float target = hovered ? 1.0f : 0.0f;
            hover = ImLerp(hover, target, ImMin(1.0f, ImGui::GetIO().DeltaTime * element::header::animation_speed));
            storage->SetFloat(id, hover);

            *col = lerp_color(color::header_icon, color::icon_hovered, hover);
            return pressed;
        }

    }

    void subtabs(int tab, const char *title, const std::vector<const char *> &names, int *selected)
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems || names.empty() || !selected) return;

        namespace hd = element::header;
        ImDrawList *draw = window->DrawList;
        ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
        const ImVec2 origin = ImTrunc(ImGui::GetCursorScreenPos() + ImVec2(0.0f, hd::subtab_top));
        const float text_y = text::centered_y(font, origin.y, hd::subtab_height);
        const float end_x = window->WorkRect.Max.x;
        ImGuiStorage *storage = ImGui::GetStateStorage();

        const ImVec2 icon_pos = ImTrunc(ImVec2(origin.x, origin.y + (hd::subtab_height - hd::breadcrumb_icon) * 0.5f));
        draw->AddImage(tab_icons::texture(static_cast<tab_icons::icon_t>(tab)), icon_pos, icon_pos + ImVec2(hd::breadcrumb_icon, hd::breadcrumb_icon), ImVec2(0, 0), ImVec2(1, 1), ImGui::GetColorU32(color::breadcrumb_icon));
        if (title) draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(origin.x + hd::breadcrumb_label_x), text_y), color::icon_idle, title);
        const ImVec2 chevron = origin + ImVec2(hd::breadcrumb_width - 7.0f + 2.625f, 4.75f);
        draw->AddLine(chevron, chevron + ImVec2(1.75f, 1.75f), color::breadcrumb_chevron, hd::breadcrumb_chevron_stroke);
        draw->AddLine(chevron + ImVec2(1.75f, 1.75f), chevron + ImVec2(0.0f, 3.5f), color::breadcrumb_chevron, hd::breadcrumb_chevron_stroke);
        float x = origin.x + hd::breadcrumb_width + hd::subtab_spacing;

        for (int i = 0; i < static_cast<int>(names.size()); ++i)
        {
            const ImVec2 size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, names[i]);
            if (x + size.x > end_x) break;

            const ImRect rect(ImVec2(x, origin.y), ImVec2(x + size.x, origin.y + hd::subtab_height));
            ImGui::PushID(i);
            const ImGuiID id = ImGui::GetID("##subtab");
            ImGui::PopID();
            bool hovered = false, held = false;
            if (ImGui::ItemAdd(rect, id) && ImGui::ButtonBehavior(rect, id, &hovered, &held)) *selected = i;
            if (hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

            const bool active = *selected == i;
            float t = storage->GetFloat(id, 0.0f);
            t = ImLerp(t, hovered ? 0.5f : 0.0f, ImMin(1.0f, ImGui::GetIO().DeltaTime * hd::animation_speed));
            storage->SetFloat(id, t);
            if (active) t = 1.0f;

            draw->AddText(font, font->FontSize, ImVec2(x, text_y), lerp_color(color::icon_idle, color::subtab_active, t), names[i]);
            x += size.x + hd::subtab_spacing;
        }

        ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + hd::subtab_height + hd::subtab_gap));
    }

    header_action_t header()
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return header_action_t::none;

        namespace hd = element::header;
        ImDrawList *draw = window->DrawList;
        draw->PushClipRect(window->Pos, window->Pos + window->Size, false);
        const ImVec2 origin = window->Pos;
        const float width = window->Size.x;

        const ImVec2 logo_pos = ImTrunc(origin + ImVec2(hd::padding_left, hd::logo_y));
        draw->AddImage(logo::texture(), logo_pos, logo_pos + logo::size());

        const float actions_width = hd::search_size + hd::actions_spacing + hd::close_size;
        const ImVec2 search_pos = ImTrunc(origin + ImVec2(width - hd::padding_right - actions_width, hd::actions_y));
        const ImVec2 close_pos = search_pos + ImVec2(hd::search_size + hd::actions_spacing, (hd::search_size - hd::close_size) * 0.5f);

        header_action_t action = header_action_t::none;
        ImU32 col = 0;
        if (icon_button("##header_search", ImRect(search_pos, search_pos + ImVec2(hd::search_size, hd::search_size)), &col)) action = header_action_t::search;
        draw->AddImage(tab_icons::texture(tab_icons::icon_t::search), search_pos, search_pos + ImVec2(hd::search_size, hd::search_size), ImVec2(0, 0), ImVec2(1, 1), col);
        if (icon_button("##header_close", ImRect(close_pos, close_pos + ImVec2(hd::close_size, hd::close_size)), &col)) action = header_action_t::close;
        draw->AddImage(tab_icons::texture(tab_icons::icon_t::close), close_pos, close_pos + ImVec2(hd::close_size, hd::close_size), ImVec2(0, 0), ImVec2(1, 1), col);

        const float line_y = origin.y + hd::height - hd::separator;
        draw->AddRectFilled(ImVec2(origin.x, line_y), ImVec2(origin.x + width, line_y + hd::separator), color::accent);
        draw->PopClipRect();

        ImGui::SetCursorScreenPos(ImVec2(origin.x, origin.y + hd::height));
        return action;
    }
}
