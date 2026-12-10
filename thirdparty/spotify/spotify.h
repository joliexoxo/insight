#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace spotify
{
    inline constexpr int level_count = 35;

    struct track_t
    {
            std::string title;
            std::string artist;
            std::string album;
            std::string source_app;
            double position_seconds = 0.0;
            double duration_seconds = 0.0;
            bool playing = false;
            bool valid = false;
            std::vector<std::uint8_t> thumbnail;
    };

    class c_watcher
    {
        public:
            c_watcher();
            c_watcher(const c_watcher &) = delete;
            c_watcher &operator=(const c_watcher &) = delete;
            ~c_watcher();

            void start(float interval_seconds = 0.4f);
            void stop();
            track_t snapshot() const;
            std::array<float, level_count> audio_levels() const;
            std::array<float, level_count> spectrum() const;
            bool spectrum_live() const;
            void previous();
            void toggle();
            void next();

        private:
            struct impl;
            std::unique_ptr<impl> m_impl;
    };
}
