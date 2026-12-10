#pragma once
#include "imgui/imgui.h"

struct ID3D11Device;

namespace logo
{
    bool load(ID3D11Device *device);
    void recolor();
    void release();
    ImTextureID texture();
    ImVec2 size();
}
