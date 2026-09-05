// SPDX-License-Identifier: MIT
#include "wimukthi/win32_theme.hpp"

#include <commctrl.h>

#include <cstdint>
#include <iostream>
#include <type_traits>

static_assert(std::is_trivially_copyable_v<wimukthi::win32_theme::Palette>);
static_assert(std::is_trivially_copyable_v<wimukthi::win32_theme::Configuration>);

namespace {

std::uint32_t dib_pixel(COLORREF color) {
    return static_cast<std::uint32_t>(GetBValue(color)) |
           (static_cast<std::uint32_t>(GetGValue(color)) << 8) |
           (static_cast<std::uint32_t>(GetRValue(color)) << 16);
}

bool flat_progress_bar_smoke_test() {
    constexpr int width = 100;
    constexpr int height = 8;
    constexpr COLORREF track = RGB(10, 20, 30);
    constexpr COLORREF fill = RGB(40, 50, 60);

    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_PROGRESS_CLASS};
    if (!InitCommonControlsEx(&controls)) return false;

    auto configuration = wimukthi::win32_theme::Configuration{};
    configuration.mode = wimukthi::win32_theme::Mode::dark;
    configuration.use_custom_palette = true;
    configuration.palette.control_background = track;
    configuration.palette.highlight = fill;
    wimukthi::win32_theme::initialize(configuration);

    const HINSTANCE instance = GetModuleHandleW(nullptr);
    HWND parent = CreateWindowExW(0, L"STATIC", L"", WS_POPUP,
                                  0, 0, width, height,
                                  nullptr, nullptr, instance, nullptr);
    HWND progress = parent == nullptr ? nullptr : CreateWindowExW(
        WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, PROGRESS_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | WS_BORDER | PBS_SMOOTH,
        0, 0, width, height, parent, nullptr, instance, nullptr);
    if (progress == nullptr) {
        if (parent != nullptr) DestroyWindow(parent);
        return false;
    }

    wimukthi::win32_theme::apply_progress_bar(progress);
    SendMessageW(progress, PBM_SETRANGE32, 0, 100);
    SendMessageW(progress, PBM_SETPOS, 50, 0);

    const LONG_PTR style = GetWindowLongPtrW(progress, GWL_STYLE);
    const LONG_PTR extended_style = GetWindowLongPtrW(progress, GWL_EXSTYLE);
    bool valid = (style & WS_BORDER) == 0 &&
                 (extended_style & (WS_EX_CLIENTEDGE | WS_EX_STATICEDGE |
                                    WS_EX_WINDOWEDGE)) == 0;
    if (!valid) {
        std::cerr << "progress edge styles remain: style=" << std::hex << style
                  << " exstyle=" << extended_style << std::dec << '\n';
    }

    BITMAPINFO bitmap_info{};
    bitmap_info.bmiHeader.biSize = sizeof(bitmap_info.bmiHeader);
    bitmap_info.bmiHeader.biWidth = width;
    bitmap_info.bmiHeader.biHeight = -height;
    bitmap_info.bmiHeader.biPlanes = 1;
    bitmap_info.bmiHeader.biBitCount = 32;
    bitmap_info.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap = CreateDIBSection(dc, &bitmap_info, DIB_RGB_COLORS,
                                      &pixels, nullptr, 0);
    HGDIOBJ old_bitmap = bitmap == nullptr ? nullptr : SelectObject(dc, bitmap);
    if (dc == nullptr || bitmap == nullptr || pixels == nullptr || old_bitmap == nullptr) {
        valid = false;
    } else {
        PatBlt(dc, 0, 0, width, height, WHITENESS);
        SendMessageW(progress, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
                     PRF_CLIENT | PRF_ERASEBKGND);

        const auto* rendered = static_cast<const std::uint32_t*>(pixels);
        const std::uint32_t expected_track = dib_pixel(track);
        const std::uint32_t expected_fill = dib_pixel(fill);
        for (int y = 0; y < height && valid; ++y) {
            for (int x = 0; x < width; ++x) {
                const std::uint32_t expected = x < width / 2
                                                   ? expected_fill
                                                   : expected_track;
                if ((rendered[y * width + x] & 0x00FFFFFFu) != expected) {
                    std::cerr << "unexpected progress pixel at " << x << ',' << y
                              << ": actual=" << std::hex
                              << (rendered[y * width + x] & 0x00FFFFFFu)
                              << " expected=" << expected << std::dec
                              << " dark=" << wimukthi::win32_theme::is_dark()
                              << " high_contrast="
                              << wimukthi::win32_theme::is_high_contrast() << '\n';
                    valid = false;
                    break;
                }
            }
        }
    }

    if (old_bitmap != nullptr) SelectObject(dc, old_bitmap);
    if (bitmap != nullptr) DeleteObject(bitmap);
    if (dc != nullptr) DeleteDC(dc);
    DestroyWindow(progress);
    DestroyWindow(parent);
    return valid;
}

} // namespace

int main() {
    const wimukthi::win32_theme::Configuration configuration{};
    const auto progress_bar_helper =
        &wimukthi::win32_theme::apply_progress_bar;
    (void)progress_bar_helper;
    (void)wimukthi::win32_theme::system_prefers_dark();
    if (configuration.mode != wimukthi::win32_theme::Mode::system) return 1;
    return flat_progress_bar_smoke_test() ? 0 : 2;
}
