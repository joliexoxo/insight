#pragma once
#include <windows.h>
#include <cstdio>
#include <mutex>
#include <string>
#include <string_view>

namespace app_log
{
    namespace style
    {
        struct rgb
        {
                int r, g, b;
        };

        inline constexpr rgb start{214, 168, 255};
        inline constexpr rgb end{93, 0, 255};
        inline constexpr std::string_view label = "framework";
        inline constexpr const wchar_t *title = L"framework - Logs";
    }

    inline bool initialized = false;
    inline bool virtual_terminal = false;
    inline bool owns_console = false;
    inline std::mutex output_mutex;

    inline bool initialize()
    {
        if (initialized) return true;
        if (!GetConsoleWindow())
        {
            if (!AllocConsole()) return false;
            owns_console = true;
        }
        FILE *stream = nullptr;
        freopen_s(&stream, "CONOUT$", "w", stdout);
        freopen_s(&stream, "CONOUT$", "w", stderr);
        SetConsoleTitleW(style::title);
        SetConsoleOutputCP(CP_UTF8);
        const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (GetConsoleMode(output, &mode)) virtual_terminal = SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != FALSE;
        initialized = true;
        return true;
    }

    inline void write(std::string_view message)
    {
        const std::lock_guard<std::mutex> lock(output_mutex);
        std::string line = "[";
        for (size_t i = 0; i < style::label.size(); ++i)
        {
            if (virtual_terminal)
            {
                const float t = static_cast<float>(i) / static_cast<float>(style::label.size() - 1);
                const auto interpolate = [t](int a, int b) { return static_cast<int>(a + (b - a) * t); };
                char escape[48]{};
                snprintf(escape, sizeof(escape), "\x1b[38;2;%d;%d;%dm", interpolate(style::start.r, style::end.r), interpolate(style::start.g, style::end.g), interpolate(style::start.b, style::end.b));
                line += escape;
            }
            line += style::label[i];
        }
        if (virtual_terminal) line += "\x1b[39m";
        line += "] - ";
        line.append(message);
        line += '\n';
        fwrite(line.data(), 1, line.size(), stdout);
        fflush(stdout);
    }

    inline void shutdown()
    {
        fflush(stdout);
        if (owns_console) FreeConsole();
        initialized = virtual_terminal = owns_console = false;
    }

    struct console_session
    {
            console_session() { initialize(); }

            ~console_session() { shutdown(); }
    };
}
