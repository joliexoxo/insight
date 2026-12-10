#define NOMINMAX
#define NANOSVG_IMPLEMENTATION
#define NANOSVGRAST_IMPLEMENTATION
#include "helpers/texture/tab_icons.h"
#include "data/icons/icons.h"
#pragma warning(push, 0)
#include "nanosvg/nanosvg.h"
#include "nanosvg/nanosvgrast.h"
#pragma warning(pop)
#include "helpers/texture/upload.h"
#include "imgui/imgui_internal.h"
#include "settings/element.h"
#include <string>
#include <vector>

namespace tab_icons
{
    namespace
    {
        struct source_t
        {
                const unsigned char *data;
                size_t size;
        };

        const source_t sources[] = {
            {icon_crosshair, sizeof(icon_crosshair)},
            {icon_eye, sizeof(icon_eye)},
            {icon_sparkles, sizeof(icon_sparkles)},
            {icon_user, sizeof(icon_user)},
            {icon_sliders, sizeof(icon_sliders)},
            {icon_close, sizeof(icon_close)},
            {icon_search, sizeof(icon_search)},
            {icon_skip_back, sizeof(icon_skip_back)},
            {icon_pause, sizeof(icon_pause)},
            {icon_play, sizeof(icon_play)},
            {icon_skip_forward, sizeof(icon_skip_forward)},
            {icon_spotify, sizeof(icon_spotify)},
        };
        static_assert(sizeof(sources) / sizeof(sources[0]) == static_cast<size_t>(icon_t::count));

        ID3D11ShaderResourceView *views[static_cast<int>(icon_t::count)]{};

        bool rasterize(NSVGrasterizer *rasterizer, const source_t &source, int size, std::vector<unsigned char> &pixels)
        {
            std::string text(reinterpret_cast<const char *>(source.data), source.size);
            NSVGimage *image = nsvgParse(text.data(), "px", 96.0f);
            if (!image) return false;
            pixels.assign(static_cast<size_t>(size) * size * 4, 0);
            nsvgRasterize(rasterizer, image, 0.0f, 0.0f, static_cast<float>(size) / image->width, pixels.data(), size, size, size * 4);
            nsvgDelete(image);
            return true;
        }

    }

    bool load(ID3D11Device *device)
    {
        NSVGrasterizer *rasterizer = nsvgCreateRasterizer();
        if (!rasterizer) return false;

        bool ok = true;
        std::vector<unsigned char> pixels;
        for (int i = 0; i < static_cast<int>(icon_t::count); ++i)
        {
            const icon_t icon = static_cast<icon_t>(i);
            float display = element::icon::size;
            if (icon >= icon_t::skip_back && icon <= icon_t::skip_forward) display = element::music::control_size;
            if (icon == icon_t::spotify) display = element::music::logo_size;
            if (icon == icon_t::search) display = element::header::search_size;
            if (icon == icon_t::close) display = element::header::close_size;
            const bool half_size = icon == icon_t::search || icon == icon_t::close || icon >= icon_t::skip_back;
            const int size = static_cast<int>(display * (half_size ? element::icon::raster_scale : 1.0f));
            if (rasterize(rasterizer, sources[i], size, pixels)) views[i] = texture::create_rgba(device, pixels.data(), size, size);
            ok &= views[i] != nullptr;
        }
        nsvgDeleteRasterizer(rasterizer);
        return ok;
    }

    void release()
    {
        for (auto &view : views)
        {
            if (view) view->Release();
            view = nullptr;
        }
    }

    ImTextureID texture(icon_t icon)
    {
        return reinterpret_cast<ImTextureID>(views[static_cast<int>(icon)]);
    }

    void draw(ImDrawList *draw, icon_t icon, const ImVec2 &pos, ImU32 col)
    {
        const float size = element::icon::size;
        draw->AddImage(texture(icon), pos, ImVec2(pos.x + size, pos.y + size), ImVec2(0, 0), ImVec2(1, 1), col);
    }

    namespace
    {
        ImU32 mix(ImU32 a, ImU32 b, float t)
        {
            return ImGui::GetColorU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a), ImGui::ColorConvertU32ToFloat4(b), t));
        }

        ImU32 sample(const gradient_t &gradient, float v)
        {
            float x = ImFmod(v + gradient.offset, 2.0f);
            if (x < 0.0f) x += 2.0f;
            if (x > 1.0f) x = 2.0f - x;
            const ImU32 col = x < gradient.middle_at ? mix(gradient.top, gradient.middle, x / gradient.middle_at) : mix(gradient.middle, gradient.bottom, (x - gradient.middle_at) / (1.0f - gradient.middle_at));
            return gradient.strength >= 1.0f ? col : mix(gradient.base, col, gradient.strength);
        }
    }

    void draw_gradient(ImDrawList *draw, icon_t icon, const ImVec2 &pos, const gradient_t &gradient)
    {
        constexpr int bands = 12;
        const float size = element::icon::size;

        draw->PushTextureID(texture(icon));
        draw->PrimReserve(bands * 6, bands * 4);
        ImU32 top_col = sample(gradient, 0.0f);
        for (int i = 0; i < bands; ++i)
        {
            const float v0 = static_cast<float>(i) / bands;
            const float v1 = static_cast<float>(i + 1) / bands;
            const ImU32 bottom_col = sample(gradient, v1);
            const float y0 = pos.y + size * v0;
            const float y1 = pos.y + size * v1;
            const ImDrawIdx idx = static_cast<ImDrawIdx>(draw->_VtxCurrentIdx);
            draw->PrimWriteIdx(idx);
            draw->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 1));
            draw->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 2));
            draw->PrimWriteIdx(idx);
            draw->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 2));
            draw->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 3));
            draw->PrimWriteVtx(ImVec2(pos.x, y0), ImVec2(0, v0), top_col);
            draw->PrimWriteVtx(ImVec2(pos.x + size, y0), ImVec2(1, v0), top_col);
            draw->PrimWriteVtx(ImVec2(pos.x + size, y1), ImVec2(1, v1), bottom_col);
            draw->PrimWriteVtx(ImVec2(pos.x, y1), ImVec2(0, v1), bottom_col);
            top_col = bottom_col;
        }
        draw->PopTextureID();
    }
}
