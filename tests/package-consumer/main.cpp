#include <wimukthi/win32_theme.hpp>

int main() {
    const wimukthi::win32_theme::Configuration configuration{};
    return configuration.mode == wimukthi::win32_theme::Mode::system ? 0 : 1;
}
