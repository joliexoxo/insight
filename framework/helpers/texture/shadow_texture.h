#pragma once
#include "imgui/imgui.h"

struct ID3D11Device;

namespace shadow_texture
{
    struct slice_t
    {
            ImTextureID texture = nullptr;
            float margin = 0.0f;
            float extent = 0.0f;
            float size = 0.0f;
    };

    void set_device(ID3D11Device *device);
    slice_t get(float rounding, float blur);
    void release();
}
