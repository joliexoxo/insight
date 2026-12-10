#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "helpers/overlay/drag.h"
#include "headers/fonts.h"
#include "helpers/text/text.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"
#include "settings/element.h"
#include "settings/variables.h"
#include <ctime>

namespace widgets
{
    namespace
    {
        namespace wm = element::watermark;

        ImU32 fade(ImU32 col, float alpha)
        {
            ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
            c.w *= alpha;
            return ImGui::ColorConvertFloat4ToU32(c);
        }

        float text_width(ImFont *font, const char *text)
        {
            return font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, text).x;
        }
    }

    void watermark(bool enabled)
    {
        static float shown = 0.0f;
        static float width = 0.0f;
        const float dt = ImGui::GetIO().DeltaTime;
        shown = ImLerp(shown, enabled ? 1.0f : 0.0f, ImMin(1.0f, dt * wm::animation_speed));
        if (ImFabs(shown - (enabled ? 1.0f : 0.0f)) < 0.005f) shown = enabled ? 1.0f : 0.0f;
        if (shown <= 0.0f) return;

        ImFont *bold = fonts::bold ? fonts::bold : ImGui::GetFont();
        ImFont *regular = fonts::value ? fonts::value : ImGui::GetFont();

        char clock[16];
        const std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        std::strftime(clock, sizeof(clock), "%H:%M:%S", &local);

        const char *brand = variables::watermark_brand;
        const char *tag = variables::watermark_tag;
        const char *role = variables::watermark_role;
        const float content = text_width(bold, brand) + wm::brand_spacing + text_width(regular, tag) + wm::spacing * 4.0f + wm::separator * 2.0f + text_width(regular, role) + text_width(regular, "00:00:00");
        const float target = IM_TRUNC(content + wm::padding_x * 2.0f);
        width = width <= 0.0f ? target : ImLerp(width, target, ImMin(1.0f, dt * wm::animation_speed));
        if (ImFabs(width - target) < 0.5f) width = target;

        ImDrawList *draw = ImGui::GetForegroundDrawList();
        const ImVec2 base = overlay::place(ImHashStr("##watermark"), &variables::watermark_x, &variables::watermark_y, ImVec2(IM_TRUNC(width), wm::height), ImVec2(wm::margin, wm::margin), shown > 0.99f);
        const ImVec2 min = ImTrunc(base - ImVec2(0.0f, wm::slide * (1.0f - shown)));
        const ImVec2 max = min + ImVec2(IM_TRUNC(width), wm::height);

        shadow(draw, min, max, wm::rounding, wm::shadow_offset, wm::shadow_size, wm::shadow_alpha * shown);
        draw->AddRectFilled(min, max, fade(color::watermark_background, shown), wm::rounding);
        draw->PushClipRect(min, ImVec2(max.x, min.y + wm::accent), true);
        draw->AddRectFilled(min, max, fade(color::accent, shown), wm::rounding);
        draw->PopClipRect();

        float x = min.x + wm::padding_x;
        const float mid = min.y + wm::height * 0.5f;
        auto text = [&](ImFont *font, ImU32 col, const char *str) {
            draw->AddText(font, font->FontSize, ImVec2(IM_TRUNC(x), text::centered_y(font, min.y, wm::height)), fade(col, shown), str);
            x += text_width(font, str);
        };
        auto separator = [&]() {
            x += wm::spacing;
            draw->AddRectFilled(ImVec2(IM_TRUNC(x), IM_TRUNC(mid - wm::separator_height * 0.5f)), ImVec2(IM_TRUNC(x) + wm::separator, IM_TRUNC(mid - wm::separator_height * 0.5f) + wm::separator_height), fade(color::watermark_separator, shown));
            x += wm::separator + wm::spacing;
        };

        draw->PushClipRect(min, max, true);
        text(bold, color::watermark_brand, brand);
        x += wm::brand_spacing;
        text(regular, color::slider_value, tag);
        separator();
        text(regular, color::accent, role);
        separator();
        text(regular, color::text, clock);
        draw->PopClipRect();
    }
}
