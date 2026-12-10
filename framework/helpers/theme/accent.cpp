#include "helpers/theme/accent.h"
#include "helpers/texture/logo.h"
#include "imgui/imgui_internal.h"
#include "settings/color.h"

namespace accent
{
    namespace
    {
        ImVec4 base_hsv;
        ImVec4 target_hsv;
        bool ready = false;

        ImVec4 to_hsv(ImU32 col)
        {
            const ImVec4 c = ImGui::ColorConvertU32ToFloat4(col);
            ImVec4 out(0, 0, 0, c.w);
            ImGui::ColorConvertRGBtoHSV(c.x, c.y, c.z, out.x, out.y, out.z);
            return out;
        }

        void ensure()
        {
            if (ready) return;
            base_hsv = to_hsv(color::base::accent);
            target_hsv = base_hsv;
            ready = true;
        }
    }

    ImU32 shift(ImU32 col)
    {
        ensure();
        const ImVec4 hsv = to_hsv(col);
        float h = ImFmod(hsv.x + target_hsv.x - base_hsv.x + 1.0f, 1.0f);
        const float s = base_hsv.y > 0.0f ? ImSaturate(hsv.y * target_hsv.y / base_hsv.y) : hsv.y;
        const float v = base_hsv.z > 0.0f ? ImSaturate(hsv.z * target_hsv.z / base_hsv.z) : hsv.z;
        ImVec4 out(0, 0, 0, hsv.w);
        ImGui::ColorConvertHSVtoRGB(h, s, v, out.x, out.y, out.z);
        return ImGui::ColorConvertFloat4ToU32(out);
    }

    void apply(const float rgba[4])
    {
        ensure();
        const ImU32 picked = ImGui::ColorConvertFloat4ToU32(ImVec4(rgba[0], rgba[1], rgba[2], 1.0f));
        target_hsv = to_hsv(picked);
        if (target_hsv.y <= 0.0f || target_hsv.z <= 0.0f) target_hsv.x = base_hsv.x;

        color::accent = picked;
        color::icon_gradient_top = shift(color::base::icon_gradient_top);
        color::icon_gradient_middle = shift(color::base::icon_gradient_middle);
        color::icon_gradient_bottom = shift(color::base::icon_gradient_bottom);
        color::music_skeleton = shift(color::base::music_skeleton);
        color::subtab_active = shift(color::base::subtab_active);
        for (int i = 0; i < 4; ++i) color::spectrum_stops[i] = shift(color::base::spectrum_stops[i]);
        logo::recolor();
    }
}
