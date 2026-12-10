#define IMGUI_DEFINE_MATH_OPERATORS
#include "headers/widgets.h"
#include "helpers/texture/shadow_texture.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

namespace widgets
{
    void shadow(ImDrawList *draw, const ImVec2 &min, const ImVec2 &max, float rounding, float offset_y, float blur, float alpha)
    {
        if (!draw || alpha <= 0.001f) return;
        const shadow_texture::slice_t slice = shadow_texture::get(rounding, blur);
        if (!slice.texture) return;

        const ImVec2 offset(0.0f, offset_y);
        const ImVec2 a = min - ImVec2(slice.extent, slice.extent) + offset, b = max + ImVec2(slice.extent, slice.extent) + offset;
        const float edge = ImMin(slice.margin, ImMin(b.x - a.x, b.y - a.y) * 0.5f);
        const float xs[4] = {a.x, a.x + edge, b.x - edge, b.x};
        const float ys[4] = {a.y, a.y + edge, b.y - edge, b.y};
        const float uv[4] = {0.0f, slice.margin / slice.size, (slice.margin + 1.0f) / slice.size, 1.0f};
        const ImU32 col = ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, alpha));
        for (int y = 0; y < 3; ++y)
            for (int x = 0; x < 3; ++x)
                if (xs[x + 1] > xs[x] && ys[y + 1] > ys[y]) draw->AddImage(slice.texture, ImVec2(xs[x], ys[y]), ImVec2(xs[x + 1], ys[y + 1]), ImVec2(uv[x], uv[y]), ImVec2(uv[x + 1], uv[y + 1]), col);
    }
}
