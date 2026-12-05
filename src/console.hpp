#pragma once

namespace park::internal {

// Configure text streams for UTF-8 where the platform provides a switch.
void configure_utf8_console() noexcept;

}  // namespace park::internal
