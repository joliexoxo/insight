#include "helpers/texture/logo.h"
#include "data/images/logo.h"
#include "helpers/texture/upload.h"
#include "helpers/theme/accent.h"
#include "settings/element.h"
#include <cmath>
#include <string>
#include <vector>
#pragma warning(push, 0)
#include "nanosvg/nanosvg.h"
#include "nanosvg/nanosvgrast.h"
#pragma warning(pop)

namespace logo
{
    namespace
    {
        ID3D11Device *device_ref = nullptr;
        ID3D11ShaderResourceView *view = nullptr;
        ImVec2 extent = ImVec2(0.0f, 0.0f);
        std::vector<unsigned char> source;

        void upload(const std::vector<unsigned char> &pixels)
        {
            if (!device_ref || pixels.empty()) return;
            if (view) view->Release();
            view = texture::create_rgba(device_ref, pixels.data(), static_cast<int>(extent.x), static_cast<int>(extent.y));
        }
    }

    bool load(ID3D11Device *device)
    {
        std::string text(reinterpret_cast<const char *>(logo_svg), sizeof(logo_svg));
        NSVGimage *image = nsvgParse(text.data(), "px", 96.0f);
        if (!image) return false;

        const float scale = element::header::logo_height / image->height;
        const int width = static_cast<int>(std::ceil(image->width * scale));
        const int height = static_cast<int>(element::header::logo_height);

        bool ok = false;
        if (NSVGrasterizer *rasterizer = nsvgCreateRasterizer())
        {
            std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 4, 0);
            nsvgRasterize(rasterizer, image, 0.0f, 0.0f, scale, pixels.data(), width, height, width * 4);
            nsvgDeleteRasterizer(rasterizer);
            device_ref = device;
            extent = ImVec2(static_cast<float>(width), static_cast<float>(height));
            source = pixels;
            upload(source);
            ok = view != nullptr;
        }
        nsvgDelete(image);
        return ok;
    }

    void recolor()
    {
        std::vector<unsigned char> pixels = source;
        for (size_t i = 0; i + 3 < pixels.size(); i += 4)
        {
            if (pixels[i + 3] == 0 || (pixels[i] == pixels[i + 1] && pixels[i + 1] == pixels[i + 2])) continue;
            const ImU32 shifted = accent::shift(IM_COL32(pixels[i], pixels[i + 1], pixels[i + 2], 255));
            pixels[i] = static_cast<unsigned char>((shifted >> IM_COL32_R_SHIFT) & 0xFF);
            pixels[i + 1] = static_cast<unsigned char>((shifted >> IM_COL32_G_SHIFT) & 0xFF);
            pixels[i + 2] = static_cast<unsigned char>((shifted >> IM_COL32_B_SHIFT) & 0xFF);
        }
        upload(pixels);
    }

    void release()
    {
        if (view) view->Release();
        view = nullptr;
        device_ref = nullptr;
        source.clear();
    }

    ImTextureID texture()
    {
        return reinterpret_cast<ImTextureID>(view);
    }

    ImVec2 size()
    {
        return extent;
    }
}
