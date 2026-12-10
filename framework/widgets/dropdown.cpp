#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "headers/fonts.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"

namespace widgets
{
    namespace
    {
        ImU32 mix(ImU32 a, ImU32 b, float t)
        {
            return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
        }

        ImU32 style_color(ImU32 col)
        {
            return ImGui::GetColorU32(col);
        }

        void draw_arrow(ImDrawList *draw, const ImVec2 &pos, float open, ImU32 col)
        {
            namespace dd = element::dropdown;
            const ImVec2 c = pos + ImVec2(dd::arrow_size * 0.5f, dd::arrow_size * 0.5f);
            const float dy = ImLerp(1.25f, -1.25f, open);
            draw->PathLineTo(c + ImVec2(-2.5f, -dy));
            draw->PathLineTo(c + ImVec2(0.0f, dy));
            draw->PathLineTo(c + ImVec2(2.5f, -dy));
            draw->PathStroke(col, 0, dd::arrow_stroke);
        }
    }

    bool dropdown(const char *label, int *current, const std::vector<const char *> &items)
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems || !current) return false;

        namespace dd = element::dropdown;
        ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
        const ImGuiID id = window->GetID(label);
        const ImVec2 pos = window->DC.CursorPos;
        const float width = ImGui::GetContentRegionAvail().x;
        const float total = dd::top_padding + dd::label_height + dd::label_spacing + dd::height;
        const ImRect bb(pos, pos + ImVec2(width, total));
        const ImRect box(ImVec2(pos.x, bb.Max.y - dd::height), bb.Max);

        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, id)) return false;

        const bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
        bool hovered = false, held = false;
        const bool pressed = ImGui::ButtonBehavior(box, id, &hovered, &held);
        if (hovered && !disabled) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGuiStorage *storage = ImGui::GetStateStorage();
        const ImGuiID open_id = id + 2;
        bool is_open = storage->GetBool(open_id, false);
        if (pressed && !disabled) is_open = !is_open;
        if (pressed && is_open) variables::open_dropdown = id;
        if (disabled || !variables::menu_open || (is_open && variables::open_dropdown != id)) is_open = false;
        if (is_open && variables::capturing_keybind == 0 && variables::open_picker == 0 && variables::escape_frame != ImGui::GetFrameCount() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            is_open = false;
            variables::escape_frame = ImGui::GetFrameCount();
        }

        const float dt = ImGui::GetIO().DeltaTime;
        const float speed = ImMin(1.0f, dt * dd::animation_speed);
        float open = storage->GetFloat(id, 0.0f);
        open = ImClamp(open + (is_open ? dt : -dt) / dd::open_duration, 0.0f, 1.0f);
        storage->SetFloat(id, open);
        float hover = storage->GetFloat(id + 1, 0.0f);
        hover = ImLerp(hover, (hovered || is_open) ? 1.0f : 0.0f, speed);
        storage->SetFloat(id + 1, hover);

        ImDrawList *draw = window->DrawList;
        const ImVec2 label_pos(IM_TRUNC(pos.x), text::centered_y(font, pos.y + dd::top_padding, dd::label_height));
        draw->AddText(font, font->FontSize, label_pos, style_color(color::text), label, ImGui::FindRenderedTextEnd(label));

        draw->AddRectFilled(box.Min, box.Max, style_color(color::dropdown_background), dd::rounding);
        draw->AddRect(box.Min, box.Max, style_color(mix(color::dropdown_border, color::widget_border, hover)), dd::rounding, 0, dd::border);

        const bool valid = *current >= 0 && *current < static_cast<int>(items.size());
        const ImVec2 value_pos(IM_TRUNC(box.Min.x + dd::padding_x + 1.0f), text::centered_y(font, box.Min.y, dd::height));
        const ImVec2 arrow_pos = ImTrunc(ImVec2(box.Max.x - dd::padding_x - 1.0f - dd::arrow_size, box.Min.y + (dd::height - dd::arrow_size) * 0.5f));
        if (valid)
        {
            draw->PushClipRect(box.Min, ImVec2(arrow_pos.x - 4.0f, box.Max.y), true);
            draw->AddText(font, font->FontSize, value_pos, style_color(color::text), items[*current]);
            draw->PopClipRect();
        }
        draw_arrow(draw, arrow_pos, open * open * (3.0f - 2.0f * open), style_color(mix(color::dropdown_arrow, color::text, hover * 0.5f)));

        bool changed = false;
        if (open > 0.0f)
        {
            const float eased = open * open * (3.0f - 2.0f * open);
            const float full_h = dd::item_height * items.size() + dd::list_padding * 2.0f;
            const float list_h = ImMax(1.0f, IM_ROUND(full_h * eased));
            const ImVec2 list_pos = ImTrunc(ImVec2(box.Min.x, box.Max.y + dd::popup_spacing));
            char name[64];
            ImFormatString(name, IM_ARRAYSIZE(name), "##dropdown_%08X", id);

            ImGui::SetNextWindowPos(list_pos);
            ImGui::SetNextWindowSize(ImVec2(width, list_h));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * eased);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(dd::list_padding, dd::list_padding));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, dd::rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, dd::border);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, color::dropdown_background);
            ImGui::PushStyleColor(ImGuiCol_Border, color::dropdown_border);
            const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | (is_open ? 0 : ImGuiWindowFlags_NoInputs);
            ImGui::Begin(name, nullptr, flags);
            ImGuiWindow *popup = ImGui::GetCurrentWindow();
            ImGui::BringWindowToDisplayFront(popup);
            ImDrawList *pd = popup->DrawList;
            for (int i = 0; i < static_cast<int>(items.size()); ++i)
            {
                const ImVec2 ip = popup->DC.CursorPos;
                const ImRect row(ip, ip + ImVec2(width - dd::list_padding * 2.0f, dd::item_height));
                ImGui::PushID(i);
                const ImGuiID row_id = popup->GetID("##item");
                ImGui::PopID();
                ImGui::ItemSize(row);
                if (!ImGui::ItemAdd(row, row_id)) continue;
                bool row_hovered = false, row_held = false;
                if (ImGui::ButtonBehavior(row, row_id, &row_hovered, &row_held) && is_open)
                {
                    *current = i;
                    changed = true;
                    is_open = false;
                }
                float h = storage->GetFloat(row_id, 0.0f);
                h = ImLerp(h, row_hovered ? 1.0f : 0.0f, speed);
                storage->SetFloat(row_id, h);
                if (row_hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if (h > 0.01f) pd->AddRectFilled(row.Min, row.Max, ImGui::GetColorU32(mix(color::dropdown_background, color::dropdown_hovered, h)), dd::row_rounding);
                const ImU32 col = *current == i ? color::subtab_active : mix(color::icon_idle, color::text, h);
                pd->AddText(font, font->FontSize, ImVec2(IM_TRUNC(box.Min.x + dd::padding_x + 1.0f), text::centered_y(font, row.Min.y, dd::item_height)), ImGui::GetColorU32(col), items[i]);
            }
            const bool list_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
            ImGui::End();
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(6);

            if (is_open && !pressed && !list_hovered && !hovered && (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))) is_open = false;
        }
        storage->SetBool(open_id, is_open);
        if (!is_open && variables::open_dropdown == id) variables::open_dropdown = 0;
        return changed;
    }
}
