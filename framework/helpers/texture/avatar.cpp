#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "helpers/texture/avatar.h"
#include "data/images/avatar.h"
#include "helpers/texture/upload.h"
#pragma warning(push, 0)
#include "stb/stb_image.h"
#pragma warning(pop)

namespace avatar
{
    namespace
    {
        ID3D11ShaderResourceView *view = nullptr;
    }

    bool load(ID3D11Device *device)
    {
        int width = 0, height = 0, channels = 0;
        unsigned char *pixels = stbi_load_from_memory(avatar_png, sizeof(avatar_png), &width, &height, &channels, 4);
        if (!pixels) return false;
        view = texture::create_rgba(device, pixels, width, height);
        stbi_image_free(pixels);
        return view != nullptr;
    }

    void release()
    {
        if (view) view->Release();
        view = nullptr;
    }

    ImTextureID texture()
    {
        return reinterpret_cast<ImTextureID>(view);
    }
}
