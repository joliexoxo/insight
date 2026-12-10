#pragma once

namespace variables
{
    enum tab_t
    {
        tab_aim,
        tab_visuals,
        tab_misc,
        tab_players,
        tab_settings,
        tab_count
    };

    inline int tab = tab_aim;
    inline bool menu_open = true;
    inline bool search_open = false;
    inline bool profile_open = false;
    inline const char *profile_name = "jolie";
    inline const char *profile_expiry = "12/10/2027";
    inline bool watermark = true;
    inline const char *watermark_brand = "insight";
    inline const char *watermark_tag = "[beta]";
    inline const char *watermark_role = "dev";
    inline float watermark_x = -1.0f;
    inline float watermark_y = -1.0f;
    inline float accent[4] = {246.0f / 255.0f, 139.0f / 255.0f, 97.0f / 255.0f, 1.0f};
    inline unsigned int capturing_keybind = 0;
    inline unsigned int open_picker = 0;
    inline unsigned int open_dropdown = 0;
    inline int escape_frame = -1;
    inline bool music = true;
    inline float music_x = -1.0f;
    inline float music_y = -1.0f;
}
