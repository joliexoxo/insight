#include "headers/fonts.h"
#include "data/fonts/bytes/inter_bold.h"
#include "data/fonts/bytes/inter_regular.h"
#include "imgui/imgui.h"
#include "imgui/imgui_freetype.h"
#include "settings/element.h"

namespace fonts
{
    namespace
    {
        ImFont *add(ImGuiIO &io, const unsigned char *data, int data_size, float size)
        {
            ImFontConfig config;
            config.FontDataOwnedByAtlas = false;
            config.PixelSnapH = true;
            config.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_LightHinting | ImGuiFreeTypeBuilderFlags_NominalSize;
            return io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char *>(data), data_size, size, &config);
        }
    }

    void load(ImGuiIO &io)
    {
        label = add(io, inter_regular, sizeof(inter_regular), element::font::label_size);
        keybind = add(io, inter_regular, sizeof(inter_regular), element::keybind::font_size);
        value = add(io, inter_regular, sizeof(inter_regular), element::slider::value_size);
        bold = add(io, inter_bold, sizeof(inter_bold), element::watermark::font_size);
        heading = add(io, inter_bold, sizeof(inter_bold), element::profile::heading_size);
        title = add(io, inter_bold, sizeof(inter_bold), element::music::title_size);
        io.FontDefault = label;
    }
}
