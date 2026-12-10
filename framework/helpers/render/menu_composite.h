#pragma once

struct ID3D11Device;
struct ImDrawData;

namespace menu_composite
{
    void initialize(ID3D11Device *device);
    void render(ImDrawData *data);
    void release();
}
