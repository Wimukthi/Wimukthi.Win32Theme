// SPDX-License-Identifier: MIT
#include "wimukthi/win32_theme.hpp"

#include <Darkmodelib.h>
#include <uxtheme.h>

#include <cwchar>
#include <mutex>

namespace wimukthi::win32_theme {
namespace {

std::mutex state_mutex;
Configuration active_configuration{};
bool initialized = false;
bool last_high_contrast = false;
bool last_dark = false;

UINT darkmodelib_mode(Mode mode) {
    switch (mode) {
        case Mode::light:
            return static_cast<UINT>(dmlib::DarkModeType::light);
        case Mode::dark:
            return static_cast<UINT>(dmlib::DarkModeType::dark);
        case Mode::classic:
            return static_cast<UINT>(dmlib::DarkModeType::classic);
        case Mode::system:
        default:
            return static_cast<UINT>(dmlib::isDarkModeReg() ? dmlib::DarkModeType::dark
                                                            : dmlib::DarkModeType::classic);
    }
}

bool high_contrast_enabled() {
    HIGHCONTRASTW value{};
    value.cbSize = sizeof(value);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(value), &value, 0) != FALSE &&
           (value.dwFlags & HCF_HIGHCONTRASTON) != 0;
}

void apply_palette(const Configuration& configuration) {
    dmlib::setDefaultColors(true);
    if (!configuration.use_custom_palette || high_contrast_enabled() ||
        configuration.mode == Mode::classic) {
        return;
    }

    const Palette& source = configuration.palette;
    const dmlib::Colors colours{
        source.background,
        source.control_background,
        source.hot_background,
        source.dialog_background,
        source.error_background,
        source.text,
        source.secondary_text,
        source.disabled_text,
        source.link_text,
        source.edge,
        source.hot_edge,
        source.disabled_edge,
        source.highlight,
    };
    const dmlib::ColorsView view_colours{
        source.view_background,
        source.view_text,
        source.view_gridlines,
        source.header_background,
        source.header_hot_background,
        source.header_text,
        source.header_edge,
    };

    dmlib::setThemeColors(&colours);
    dmlib::setViewColors(&view_colours);
    dmlib::updateThemeBrushesAndPens();
    dmlib::updateViewBrushesAndPens();
    dmlib::setSysColor(COLOR_WINDOW, source.control_background);
    dmlib::setSysColor(COLOR_WINDOWTEXT, source.text);
    dmlib::setSysColor(COLOR_3DFACE, source.view_gridlines);
    dmlib::updateCommonDlgsBrushes();
}

void apply_configuration(const Configuration& configuration) {
    const UINT mode = high_contrast_enabled()
                          ? static_cast<UINT>(dmlib::DarkModeType::classic)
                          : darkmodelib_mode(configuration.mode);
    dmlib::setDarkModeConfigEx(mode);
    dmlib::setColorizeTitleBarConfig(configuration.colorize_title_bar);
    apply_palette(configuration);

    last_high_contrast = high_contrast_enabled();
    last_dark = dmlib::isExperimentalActive() && !last_high_contrast;
}

bool setting_name_is(LPARAM lparam, const wchar_t* expected) {
    if (lparam == 0) return false;
    return _wcsicmp(reinterpret_cast<const wchar_t*>(lparam), expected) == 0;
}

} // namespace

void initialize(const Configuration& configuration) {
    std::scoped_lock lock(state_mutex);
    if (!initialized) {
        dmlib::initDarkMode();
        initialized = true;
    }
    active_configuration = configuration;
    apply_configuration(active_configuration);
}

void configure(const Configuration& configuration) {
    initialize(configuration);
}

Configuration current_configuration() {
    std::scoped_lock lock(state_mutex);
    return active_configuration;
}

bool is_dark() {
    std::scoped_lock lock(state_mutex);
    return initialized ? dmlib::isExperimentalActive() && !high_contrast_enabled()
                       : system_prefers_dark();
}

bool system_prefers_dark() {
    return dmlib::isDarkModeReg() && !high_contrast_enabled();
}

bool is_high_contrast() {
    return high_contrast_enabled();
}

bool follows_system() {
    std::scoped_lock lock(state_mutex);
    return active_configuration.mode == Mode::system;
}

bool handle_setting_change(LPARAM lparam) {
    std::scoped_lock lock(state_mutex);
    if (!initialized) return false;

    const bool relevant_message =
        setting_name_is(lparam, L"ImmersiveColorSet") ||
        setting_name_is(lparam, L"WindowsThemeElement") ||
        setting_name_is(lparam, L"HighContrast") ||
        setting_name_is(lparam, L"Accessibility");
    if (!relevant_message) return false;

    const bool previous_dark = last_dark;
    const bool previous_high_contrast = last_high_contrast;

    if (active_configuration.mode == Mode::system) {
        // Allows Darkmodelib to refresh its internal Windows API state before
        // our selected palette is applied again.
        dmlib::handleSettingChange(lparam);
    }
    apply_configuration(active_configuration);
    return previous_dark != last_dark || previous_high_contrast != last_high_contrast ||
           setting_name_is(lparam, L"ImmersiveColorSet");
}

void apply_title_bar(HWND window) {
    if (window == nullptr) return;
    Configuration configuration = current_configuration();
    dmlib::setDarkTitleBarEx(window, configuration.use_windows_11_features);
}

void apply_menu_bar(HWND window) {
    if (window == nullptr) return;
    dmlib::setWindowMenuBarSubclass(window);
    DrawMenuBar(window);
}

void apply_theme_class(HWND control, const wchar_t* dark_theme, const wchar_t* light_theme) {
    if (control == nullptr) return;
    if (is_high_contrast()) {
        SetWindowTheme(control, nullptr, nullptr);
    } else {
        dmlib::setDarkThemeExperimentalEx(control, is_dark() ? dark_theme : light_theme);
    }
    InvalidateRect(control, nullptr, FALSE);
}

void apply_control(HWND control) {
    apply_control(control, L"Explorer");
}

void apply_control(HWND control, const wchar_t* light_theme) {
    apply_theme_class(control, dmlib::getDarkModeThemeName(), light_theme);
}

void apply_combo_box(HWND combo_box) {
    apply_theme_class(combo_box, L"DarkMode_CFD");
}

void apply_children(HWND parent, bool subclass) {
    if (parent == nullptr) return;
    dmlib::setChildCtrlsSubclassAndThemeEx(parent, subclass, true);
}

void attach(HWND window, const AttachOptions& options) {
    if (window == nullptr) return;
    if (options.title_bar) apply_title_bar(window);
    if (options.control_colours) dmlib::setWindowCtlColorSubclass(window);
    if (options.custom_draw_notifications) dmlib::setWindowNotifyCustomDrawSubclass(window);
    if (options.child_controls) apply_children(window);
    if (options.menu_bar) apply_menu_bar(window);
    if (options.erase_background) dmlib::setWindowEraseBgSubclass(window);
}

void refresh(HWND window, const AttachOptions& options) {
    if (window == nullptr) return;
    attach(window, options);
    RedrawWindow(window, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

int message_box(HWND owner, const wchar_t* text, const wchar_t* caption, UINT type) {
    return dmlib::darkMessageBoxW(owner, text, caption, type);
}

} // namespace wimukthi::win32_theme
