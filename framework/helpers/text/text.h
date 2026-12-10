#pragma once
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

namespace text
{
    inline float centered_y(const ImFont *font, float top, float height)
    {
        return IM_ROUND(top + (height - (font->Ascent - font->Descent)) * 0.5f);
    }
}
