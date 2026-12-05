#include "console.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace park::internal {

void configure_utf8_console() noexcept {
#ifdef _WIN32
    // Source literals and CSV data are UTF-8. Switch both directions so the
    // classic Console Host and Windows Terminal decode/encode Chinese text.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    // macOS terminals are UTF-8 by default, so no runtime switch is required.
}

}  // namespace park::internal
