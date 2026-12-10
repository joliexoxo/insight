#pragma once
#include "imgui/imgui.h"

struct ID3D11Device;

namespace tab_icons
{
    enum class icon_t
    {
        crosshair,
        eye,
        sparkles,
        user,
        sliders,
        close,
        search,
        skip_back,
        pause,
        play,
        skip_forward,
        spotify,
        count
    };

    bool load(ID3D11Device *device);
    void release();

    ImTextureID texture(icon_t icon);
    void draw(ImDrawList *draw, icon_t icon, const ImVec2 &pos, ImU32 col);
    struct gradient_t
    {
            ImU32 top;
            ImU32 middle;
            ImU32 bottom;
            float middle_at;
            float offset;
            ImU32 base;
            float strength;
    };

    void draw_gradient(ImDrawList *draw, icon_t icon, const ImVec2 &pos, const gradient_t &gradient);
}
