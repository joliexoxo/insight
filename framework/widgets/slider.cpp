#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "headers/fonts.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"

namespace widgets
{
    namespace
    {
        ImU32 mix(ImU32 a, ImU32 b, float t)
        {
            return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
        }

        bool slider_behavior(const char *label, float *value, float min, float max, bool integer, const char *text)
        {
            ImGuiWindow *window = ImGui::GetCurrentWindow();
            if (window->SkipItems) return false;

            namespace sl = element::slider;
            const ImGuiID id = window->GetID(label);
            const ImVec2 pos = window->DC.CursorPos;
            const float width = ImGui::GetContentRegionAvail().x;
            const ImRect bb(pos, pos + ImVec2(width, sl::label_height + sl::track_height));
            const ImRect track(ImVec2(bb.Min.x, bb.Max.y - sl::track_height), bb.Max);

            ImGui::ItemSize(bb);
            if (!ImGui::ItemAdd(bb, id)) return false;

            const bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
            bool hovered = false, held = false;
            ImGui::ButtonBehavior(bb, id, &hovered, &held, ImGuiButtonFlags_PressedOnClick);

            bool changed = false;
            if (held && !disabled && max > min)
            {
                float t = ImSaturate((ImGui::GetIO().MousePos.x - track.Min.x) / track.GetWidth());
                float next = min + (max - min) * t;
                if (integer) next = IM_ROUND(next);
                if (next != *value)
                {
                    *value = next;
                    changed = true;
                    ImGui::MarkItemEdited(id);
                }
            }

            ImGuiStorage *storage = ImGui::GetStateStorage();
            const float speed = ImMin(1.0f, ImGui::GetIO().DeltaTime * sl::animation_speed);
            const float target = max > min ? ImSaturate((*value - min) / (max - min)) : 0.0f;
            float shown = storage->GetFloat(id, target);
            shown = ImLerp(shown, target, speed);
            if (ImFabs(shown - target) < 0.0005f) shown = target;
            storage->SetFloat(id, shown);
            float active = ImLerp(storage->GetFloat(id + 1, 0.0f), (held || hovered) && !disabled ? 1.0f : 0.0f, speed);
            storage->SetFloat(id + 1, active);

            ImDrawList *draw = window->DrawList;
            ImFont *font = fonts::label ? fonts::label : ImGui::GetFont();
            ImFont *value_font = fonts::value ? fonts::value : font;
            const char *end = ImGui::FindRenderedTextEnd(label);
            draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(pos.x), text::centered_y(font, pos.y, sl::label_height)), ImGui::GetColorU32(disabled ? color::text_disabled : color::text), label, end);
            const ImVec2 value_size = value_font->CalcTextSizeA(value_font->FontSize, FLT_MAX, 0.0f, text);
            draw->AddText(value_font, value_font->FontSize, ImVec2(IM_TRUNC(bb.Max.x - value_size.x), text::centered_y(value_font, pos.y, sl::label_height)), ImGui::GetColorU32(mix(color::slider_value, color::text, active * 0.6f)), text);

            const float line_y = IM_TRUNC(track.GetCenter().y - sl::line * 0.5f);
            const float fill_x = track.Min.x + track.GetWidth() * shown;
            draw->AddRectFilled(ImVec2(track.Min.x, line_y), ImVec2(track.Max.x, line_y + sl::line), ImGui::GetColorU32(color::slider_track));
            if (fill_x > track.Min.x) draw->AddRectFilled(ImVec2(track.Min.x, line_y), ImVec2(fill_x, line_y + sl::line), ImGui::GetColorU32(disabled ? color::text_disabled : color::accent));
            const float radius = ImLerp(sl::thumb_radius, sl::thumb_radius_active, active);
            const float thumb_x = ImClamp(fill_x, track.Min.x + radius, track.Max.x - radius);
            const ImVec2 thumb_center(thumb_x, track.GetCenter().y);
            draw->PushClipRect(thumb_center - ImVec2(radius + 1.0f, radius + 1.0f), thumb_center + ImVec2(radius + 1.0f, radius + 1.0f), false);
            draw->AddCircleFilled(thumb_center, radius, ImGui::GetColorU32(disabled ? color::text_disabled : color::slider_thumb), 16);
            draw->PopClipRect();
            return changed;
        }
    }

    bool slider_float(const char *label, float *value, float min, float max, const char *format)
    {
        char text[32];
        ImFormatString(text, IM_ARRAYSIZE(text), format, *value);
        return slider_behavior(label, value, min, max, false, text);
    }

    bool slider_int(const char *label, int *value, int min, int max, const char *format)
    {
        char text[32];
        ImFormatString(text, IM_ARRAYSIZE(text), format, *value);
        float v = static_cast<float>(*value);
        const bool changed = slider_behavior(label, &v, static_cast<float>(min), static_cast<float>(max), true, text);
        *value = static_cast<int>(v);
        return changed;
    }
}
