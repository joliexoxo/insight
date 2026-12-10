#pragma once
#include "imgui/imgui.h"

struct ID3D11Device;

namespace avatar
{
    bool load(ID3D11Device *device);
    void release();
    ImTextureID texture();
}
