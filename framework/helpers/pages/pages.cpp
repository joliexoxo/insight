#include "helpers/pages/pages.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "settings/element.h"
#include "settings/variables.h"
#include <array>

namespace pages
{
    namespace
    {
        struct tab_pages_t
        {
                std::vector<const char *> names;
                std::vector<std::vector<std::function<void()>>> pages;
                int selected = 0;
        };

        std::array<tab_pages_t, variables::tab_count> registry;
        int current_tab = variables::tab_aim;
        int current_subtab = 0;
        float fade = 0.0f;

        bool valid(int tab)
        {
            return tab >= 0 && tab < variables::tab_count;
        }
    }

    void set_subtabs(int tab, std::vector<const char *> names)
    {
        if (!valid(tab)) return;
        registry[tab].names = std::move(names);
        if (registry[tab].pages.size() < registry[tab].names.size()) registry[tab].pages.resize(registry[tab].names.size());
    }

    const std::vector<const char *> &subtabs(int tab)
    {
        static const std::vector<const char *> empty;
        return valid(tab) ? registry[tab].names : empty;
    }

    int *subtab(int tab)
    {
        return valid(tab) ? &registry[tab].selected : nullptr;
    }

    void add(int tab, std::function<void()> page)
    {
        add(tab, 0, std::move(page));
    }

    void add(int tab, int subtab, std::function<void()> page)
    {
        if (!valid(tab) || subtab < 0) return;
        auto &pages = registry[tab].pages;
        if (static_cast<int>(pages.size()) <= subtab) pages.resize(subtab + 1);
        pages[subtab].emplace_back(std::move(page));
    }

    void update(int requested_tab)
    {
        if (!valid(requested_tab)) return;
        const int requested_subtab = registry[requested_tab].selected;
        const bool same = requested_tab == current_tab && requested_subtab == current_subtab;
        fade = ImLerp(fade, same ? 1.0f : 0.0f, ImMin(1.0f, ImGui::GetIO().DeltaTime * element::page::fade_speed));
        if (!same && fade < 0.01f)
        {
            current_tab = requested_tab;
            current_subtab = requested_subtab;
            fade = 0.0f;
        }
    }

    void render()
    {
        const auto &pages = registry[current_tab].pages;
        if (current_subtab < 0 || current_subtab >= static_cast<int>(pages.size())) return;
        for (const auto &page : pages[current_subtab]) page();
    }

    float alpha()
    {
        return fade;
    }
}
