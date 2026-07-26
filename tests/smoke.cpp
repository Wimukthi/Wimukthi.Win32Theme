// SPDX-License-Identifier: MIT
#include "wimukthi/win32_theme.hpp"

#include <type_traits>

static_assert(std::is_trivially_copyable_v<wimukthi::win32_theme::Palette>);
static_assert(std::is_trivially_copyable_v<wimukthi::win32_theme::Configuration>);

int main() {
    const wimukthi::win32_theme::Configuration configuration{};
    (void)wimukthi::win32_theme::system_prefers_dark();
    return configuration.mode == wimukthi::win32_theme::Mode::system ? 0 : 1;
}
