// SPDX-License-Identifier: MIT
#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace wimukthi::win32_theme {

enum class Mode {
    system,
    light,
    dark,
    classic,
};

struct Palette {
    COLORREF background = RGB(32, 32, 32);
    COLORREF control_background = RGB(37, 37, 38);
    COLORREF hot_background = RGB(54, 54, 58);
    COLORREF dialog_background = RGB(32, 32, 32);
    COLORREF error_background = RGB(86, 38, 38);

    COLORREF text = RGB(241, 241, 241);
    COLORREF secondary_text = RGB(180, 180, 180);
    COLORREF disabled_text = RGB(128, 128, 128);
    COLORREF link_text = RGB(90, 120, 200);

    COLORREF edge = RGB(64, 64, 64);
    COLORREF hot_edge = RGB(90, 120, 200);
    COLORREF disabled_edge = RGB(72, 72, 72);
    COLORREF highlight = RGB(60, 78, 128);

    COLORREF view_background = RGB(37, 37, 38);
    COLORREF view_text = RGB(241, 241, 241);
    COLORREF view_gridlines = RGB(64, 64, 64);
    COLORREF header_background = RGB(45, 45, 48);
    COLORREF header_hot_background = RGB(54, 54, 58);
    COLORREF header_text = RGB(241, 241, 241);
    COLORREF header_edge = RGB(64, 64, 64);
};

struct Configuration {
    Mode mode = Mode::system;
    bool use_custom_palette = false;
    Palette palette{};
    bool use_windows_11_features = true;
    bool colorize_title_bar = false;
};

struct AttachOptions {
    bool title_bar = true;
    bool menu_bar = true;
    bool child_controls = true;
    bool control_colours = true;
    bool custom_draw_notifications = true;
    bool erase_background = false;
};

// Call before creating the first top-level window. Repeated calls update the
// active mode and palette, so applications can expose live appearance settings.
void initialize(const Configuration& configuration = {});
void configure(const Configuration& configuration);

[[nodiscard]] Configuration current_configuration();
[[nodiscard]] bool is_dark();
[[nodiscard]] bool system_prefers_dark();
[[nodiscard]] bool is_high_contrast();
[[nodiscard]] bool follows_system();

// Call from WM_SETTINGCHANGE. Returns true when the active appearance changed
// and attached windows should be refreshed.
bool handle_setting_change(LPARAM lparam);

// High-level setup for standard windows and dialogs. For heavily owner-drawn
// windows, turn off child_controls/control_colours/custom_draw_notifications
// and use the narrower helpers below.
void attach(HWND window, const AttachOptions& options = {});
void refresh(HWND window, const AttachOptions& options = {});

void apply_title_bar(HWND window);
void apply_menu_bar(HWND window);
void apply_theme_class(HWND control, const wchar_t* dark_theme,
                       const wchar_t* light_theme = L"Explorer");
void apply_control(HWND control);
void apply_control(HWND control, const wchar_t* light_theme);
void apply_combo_box(HWND combo_box);
// Applies a flat, borderless painter in dark mode and restores the native
// renderer in light, classic, and High Contrast modes.
void apply_progress_bar(HWND progress_bar);
void apply_children(HWND parent, bool subclass = true);

int message_box(HWND owner, const wchar_t* text, const wchar_t* caption, UINT type);

} // namespace wimukthi::win32_theme
