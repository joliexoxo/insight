#pragma once
#include <d3d11.h>

namespace texture
{
    inline ID3D11ShaderResourceView *create_rgba(ID3D11Device *device, const unsigned char *pixels, int width, int height)
    {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = static_cast<UINT>(width);
        desc.Height = static_cast<UINT>(height);
        desc.MipLevels = desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        const D3D11_SUBRESOURCE_DATA data{pixels, static_cast<UINT>(width * 4), 0};
        ID3D11Texture2D *resource = nullptr;
        if (FAILED(device->CreateTexture2D(&desc, &data, &resource))) return nullptr;

        D3D11_SHADER_RESOURCE_VIEW_DESC view_desc{};
        view_desc.Format = desc.Format;
        view_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        view_desc.Texture2D.MipLevels = 1;
        ID3D11ShaderResourceView *view = nullptr;
        device->CreateShaderResourceView(resource, &view_desc, &view);
        resource->Release();
        return view;
    }
}
