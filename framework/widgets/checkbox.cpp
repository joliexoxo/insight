#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"

namespace
{
    void draw_check(ImDrawList *draw, const ImVec2 &min, float size, ImU32 col, float progress)
    {
        const ImVec2 a(min.x + size * 0.25f, min.y + size * 0.52f);
        const ImVec2 b(min.x + size * 0.43f, min.y + size * 0.70f);
        const ImVec2 c(min.x + size * 0.76f, min.y + size * 0.32f);
        const float thickness = element::checkbox::check_thickness;
        const float first = ImClamp(progress * 2.0f, 0.0f, 1.0f);
        const float second = ImClamp(progress * 2.0f - 1.0f, 0.0f, 1.0f);
        if (first <= 0.0f) return;
        draw->PathLineTo(a);
        draw->PathLineTo(ImLerp(a, b, first));
        if (second > 0.0f) draw->PathLineTo(ImLerp(b, c, second));
        draw->PathStroke(col, ImDrawFlags_None, thickness);
    }
}

namespace widgets
{
    bool checkbox(const char *label, bool *value)
    {
        ImGuiWindow *window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        using namespace element::checkbox;
        ImGuiContext &g = *GImGui;
        const ImGuiID id = window->GetID(label);
        const ImVec2 label_size = ImGui::CalcTextSize(label, nullptr, true);
        const float height = ImMax(size, label_size.y);
        const float width = label_size.x > 0.0f ? size + label_spacing + label_size.x : size;
        const ImRect bb(window->DC.CursorPos, window->DC.CursorPos + ImVec2(width, height));

        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, id)) return false;

        bool hovered, held;
        const bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
        if (hovered && !(g.CurrentItemFlags & ImGuiItemFlags_Disabled)) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (pressed)
        {
            *value = !*value;
            ImGui::MarkItemEdited(id);
        }

        ImGuiStorage *storage = ImGui::GetStateStorage();
        const ImGuiID anim_id = id + 1;
        float t = storage->GetFloat(anim_id, *value ? 1.0f : 0.0f);
        t = ImLerp(t, *value ? 1.0f : 0.0f, ImMin(1.0f, g.IO.DeltaTime * animation_speed));
        if (ImAbs(t - (*value ? 1.0f : 0.0f)) < 0.001f) t = *value ? 1.0f : 0.0f;
        storage->SetFloat(anim_id, t);

        const bool disabled = (g.CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
        ImDrawList *draw = window->DrawList;
        const ImVec2 box_min(ImTrunc(bb.Min.x), ImTrunc(bb.Min.y + (height - size) * 0.5f));
        const ImVec2 box_max = box_min + ImVec2(size, size);

        draw->AddRectFilled(box_min, box_max, ImGui::GetColorU32(color::widget_background), rounding);
        draw->AddRect(box_min, box_max, ImGui::GetColorU32(hovered && !disabled ? color::accent & 0x80FFFFFF : color::widget_border), rounding, 0, border);
        if (t > 0.0f) draw->AddRectFilled(box_min, box_max, ImGui::GetColorU32((color::accent & 0x00FFFFFF) | (static_cast<ImU32>(t * 255.0f) << IM_COL32_A_SHIFT)), rounding);
        draw_check(draw, box_min, size, ImGui::GetColorU32(color::check_mark), t);

        if (label_size.x > 0.0f)
        {
            const ImVec2 text_pos(box_max.x + label_spacing, text::centered_y(ImGui::GetFont(), bb.Min.y, height));
            draw->AddText(text_pos, ImGui::GetColorU32(disabled ? color::text_disabled : color::text), label, ImGui::FindRenderedTextEnd(label));
        }
        return pressed;
    }

    bool checkbox(const char *label, bool *value, int *key)
    {
        ImGui::PushID(label);
        const float right = ImGui::GetContentRegionMax().x;
        const bool changed = checkbox(label, value);
        ImGui::SameLine(right - element::keybind::width);
        keybind_button("##key", key);
        ImGui::PopID();
        return changed;
    }
}
