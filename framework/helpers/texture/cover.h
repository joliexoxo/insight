#pragma once
#include "imgui/imgui.h"
#include <cstdint>
#include <vector>

struct ID3D11Device;

namespace cover
{
    void set_device(ID3D11Device *device);
    ImTextureID update(const std::vector<std::uint8_t> &bytes);
    void release();
}
