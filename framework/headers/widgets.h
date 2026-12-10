#pragma once
#include <functional>
#include <vector>
#include "imgui/imgui.h"
#include "settings/element.h"

namespace widgets
{
    enum class header_action_t
    {
        none,
        search,
        close
    };

    header_action_t header();
    void subtabs(int tab, const char *title, const std::vector<const char *> &names, int *selected);
    void sidebar(int *tab);
    void profile(bool *open);
    void watermark(bool enabled);
    void music(bool enabled);
    void music_release();
    void shadow(ImDrawList *draw, const ImVec2 &min, const ImVec2 &max, float rounding, float offset_y, float blur, float alpha);
    void search(bool *open, int *tab, const char *const *tab_titles, int tab_count);

    struct child_t
    {
        const char *id;
        const char *title;
        std::function<void()> draw;
        float spacing = element::child::content_spacing;
    };

    void spacing(float top, float bottom, const std::function<void()> &content);

    void child_columns(const std::vector<std::function<void()>> &columns);
    void child_stack(const std::vector<child_t> &children);

    bool checkbox(const char *label, bool *value);
    bool checkbox(const char *label, bool *value, int *key);

    bool dropdown(const char *label, int *current, const std::vector<const char *> &items);

    bool slider_float(const char *label, float *value, float min, float max, const char *format = "%.1f");
    bool color_edit(const char *label, float color[4]);
    bool slider_int(const char *label, int *value, int min, int max, const char *format = "%d");

    bool keybind(const char *label, int *key);
    bool keybind_button(const char *str_id, int *key);
}
