#pragma once
struct ImFont;
struct ImGuiIO;

namespace fonts
{
    inline ImFont *label = nullptr;
    inline ImFont *keybind = nullptr;
    inline ImFont *value = nullptr;
    inline ImFont *bold = nullptr;
    inline ImFont *title = nullptr;
    inline ImFont *heading = nullptr;

    void load(ImGuiIO &io);
}
