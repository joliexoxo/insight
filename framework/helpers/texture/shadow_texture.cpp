#include "helpers/texture/shadow_texture.h"
#include "helpers/texture/upload.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

namespace shadow_texture
{
    namespace
    {
        ID3D11Device *device = nullptr;
        std::map<std::pair<int, int>, std::pair<ID3D11ShaderResourceView *, slice_t>> cache;

        float rounded_box(float px, float py, float half, float r)
        {
            const float qx = std::fabs(px) - (half - r), qy = std::fabs(py) - (half - r);
            const float ox = (std::max)(qx, 0.0f), oy = (std::max)(qy, 0.0f);
            return std::sqrt(ox * ox + oy * oy) + (std::min)((std::max)(qx, qy), 0.0f) - r;
        }

        slice_t build(int rounding, int blur, ID3D11ShaderResourceView **view)
        {
            const int extent = static_cast<int>(std::ceil(blur * 1.5f));
            const int margin = extent * 2 + rounding;
            const int size = margin * 2 + 1;
            const float sigma = (std::max)(blur * 0.5f, 0.5f);
            const float center = size * 0.5f, half = center - extent;

            std::vector<unsigned char> pixels(static_cast<size_t>(size) * size * 4);
            for (int y = 0; y < size; ++y)
                for (int x = 0; x < size; ++x)
                {
                    const float d = rounded_box(x + 0.5f - center, y + 0.5f - center, half, static_cast<float>(rounding));
                    const float a = 0.5f * std::erfc(d / (sigma * 1.41421356f));
                    unsigned char *p = &pixels[(static_cast<size_t>(y) * size + x) * 4];
                    p[0] = p[1] = p[2] = 255;
                    p[3] = static_cast<unsigned char>(std::clamp(a, 0.0f, 1.0f) * 255.0f + 0.5f);
                }
            *view = device ? texture::create_rgba(device, pixels.data(), size, size) : nullptr;
            return {reinterpret_cast<ImTextureID>(*view), static_cast<float>(margin), static_cast<float>(extent), static_cast<float>(size)};
        }
    }

    void set_device(ID3D11Device *value)
    {
        device = value;
    }

    slice_t get(float rounding, float blur)
    {
        const std::pair<int, int> key(static_cast<int>(rounding + 0.5f), static_cast<int>(blur + 0.5f));
        auto it = cache.find(key);
        if (it != cache.end()) return it->second.second;
        ID3D11ShaderResourceView *view = nullptr;
        const slice_t slice = build(key.first, key.second, &view);
        cache[key] = {view, slice};
        return slice;
    }

    void release()
    {
        for (auto &entry : cache)
            if (entry.second.first) entry.second.first->Release();
        cache.clear();
    }
}
