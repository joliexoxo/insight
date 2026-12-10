#pragma once
#include <functional>
#include <vector>

namespace pages
{
    void set_subtabs(int tab, std::vector<const char *> names);
    const std::vector<const char *> &subtabs(int tab);
    int *subtab(int tab);

    void add(int tab, std::function<void()> page);
    void add(int tab, int subtab, std::function<void()> page);
    void update(int requested_tab);
    void render();
    float alpha();
}
