#pragma once
#include "imgui/imgui.h"

namespace color
{
    inline constexpr ImU32 rgb(int r, int g, int b, int a = 255)
    {
        return IM_COL32(r, g, b, a);
    }

    namespace base
    {
        inline constexpr ImU32 accent = rgb(246, 139, 97);
        inline constexpr ImU32 icon_gradient_top = rgb(246, 211, 190);
        inline constexpr ImU32 icon_gradient_middle = rgb(243, 153, 112);
        inline constexpr ImU32 icon_gradient_bottom = rgb(216, 75, 67);
        inline constexpr ImU32 music_skeleton = rgb(246, 139, 97, 31);
        inline constexpr ImU32 subtab_active = rgb(246, 175, 126);
        inline constexpr ImU32 spectrum_stops[4] = {rgb(255, 228, 185), rgb(248, 204, 152), rgb(239, 154, 111), rgb(217, 91, 67)};
    }

    inline const ImU32 window_background = rgb(22, 13, 11);
    inline const ImU32 sidebar_background = rgb(22, 13, 11);
    inline const ImU32 icon_idle = rgb(130, 117, 112);
    inline const ImU32 icon_hovered = rgb(184, 170, 164);
    inline const ImU32 header_icon = rgb(138, 121, 117);
    inline ImU32 icon_gradient_top = rgb(246, 211, 190);
    inline ImU32 icon_gradient_middle = rgb(243, 153, 112);
    inline ImU32 icon_gradient_bottom = rgb(216, 75, 67);
    inline ImU32 accent = rgb(246, 139, 97);
    inline const ImU32 check_mark = rgb(255, 255, 255);
    inline const ImU32 widget_background = rgb(24, 16, 13);
    inline const ImU32 widget_border = rgb(55, 40, 32);
    inline const ImU32 text = rgb(229, 216, 209);
    inline const ImU32 breadcrumb_icon = rgb(177, 164, 158);
    inline const ImU32 breadcrumb_chevron = rgb(119, 105, 99);
    inline const ImU32 dropdown_background = rgb(24, 15, 12);
    inline const ImU32 dropdown_border = rgb(48, 34, 29);
    inline const ImU32 dropdown_arrow = rgb(153, 140, 134);
    inline const ImU32 dropdown_hovered = rgb(36, 25, 21);
    inline const ImU32 child_divider = rgb(51, 36, 30);
    inline const ImU32 slider_track = rgb(48, 34, 27);
    inline const ImU32 slider_thumb = rgb(255, 244, 236);
    inline const ImU32 watermark_background = rgb(22, 14, 12);
    inline const ImU32 watermark_separator = rgb(66, 48, 41);
    inline const ImU32 watermark_brand = rgb(255, 255, 255);
    inline const ImU32 music_background = rgb(20, 13, 11);
    inline const ImU32 music_title = rgb(255, 244, 239);
    inline const ImU32 music_control = rgb(130, 117, 112);
    inline const ImU32 music_spectrum = rgb(17, 10, 8);
    inline const ImU32 music_spectrum_border = rgb(31, 19, 14);
    inline ImU32 music_skeleton = rgb(246, 139, 97, 31);
    inline ImU32 spectrum_stops[4] = {rgb(255, 228, 185), rgb(248, 204, 152), rgb(239, 154, 111), rgb(217, 91, 67)};
    inline constexpr float spectrum_positions[4] = {0.0f, 0.13f, 0.5f, 1.0f};
    inline const ImU32 slider_value = rgb(129, 118, 114);
    inline ImU32 subtab_active = rgb(246, 175, 126);
    inline const ImU32 keybind_background = rgb(16, 19, 19);
    inline const ImU32 keybind_border = rgb(40, 45, 43);
    inline const ImU32 keybind_text = rgb(137, 146, 148);
    inline const ImU32 status_online = rgb(67, 214, 122);
    inline const ImU32 text_disabled = rgb(120, 105, 98);
}
