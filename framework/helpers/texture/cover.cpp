#include "helpers/texture/cover.h"
#include "helpers/texture/upload.h"
#pragma warning(push, 0)
#include "stb/stb_image.h"
#pragma warning(pop)
#include <functional>
#include <string_view>

namespace cover
{
    namespace
    {
        ID3D11Device *device = nullptr;
        ID3D11ShaderResourceView *view = nullptr;
        std::size_t current = 0;
    }

    void set_device(ID3D11Device *value)
    {
        device = value;
    }

    ImTextureID update(const std::vector<std::uint8_t> &bytes)
    {
        if (bytes.empty() || !device) return reinterpret_cast<ImTextureID>(view);
        const std::size_t key = std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()));
        if (key == current) return reinterpret_cast<ImTextureID>(view);
        current = key;
        release();
        current = key;
        int width = 0, height = 0, channels = 0;
        unsigned char *pixels = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 4);
        if (!pixels) return nullptr;
        view = texture::create_rgba(device, pixels, width, height);
        stbi_image_free(pixels);
        return reinterpret_cast<ImTextureID>(view);
    }

    void release()
    {
        if (view) view->Release();
        view = nullptr;
        current = 0;
    }
}
