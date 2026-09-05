// SPDX-License-Identifier: MIT
#include "wimukthi/win32_theme.hpp"

#include <Darkmodelib.h>
#include <uxtheme.h>

#include <algorithm>
#include <cwchar>
#include <mutex>

namespace wimukthi::win32_theme {
namespace {

std::mutex state_mutex;
Configuration active_configuration{};
bool initialized = false;
bool last_high_contrast = false;
bool last_dark = false;
constexpr UINT_PTR kFlatProgressSubclass = 0x57465042; // "WFPB"

void fill_solid_rect(HDC dc, const RECT& rect, COLORREF color) {
    SetDCBrushColor(dc, color);
    FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void paint_flat_progress_bar(HWND progress_bar, HDC dc) {
    RECT client{};
    GetClientRect(progress_bar, &client);

    const Configuration configuration = current_configuration();
    const Palette palette = configuration.palette;
    const COLORREF track = configuration.use_custom_palette
                               ? palette.control_background
                               : RGB(37, 37, 38);
    const COLORREF fill = configuration.use_custom_palette
                              ? palette.highlight
                              : RGB(60, 78, 128);
    fill_solid_rect(dc, client, track);

    PBRANGE range{};
    SendMessageW(progress_bar, PBM_GETRANGE, TRUE,
                 reinterpret_cast<LPARAM>(&range));
    const int position = static_cast<int>(
        SendMessageW(progress_bar, PBM_GETPOS, 0, 0));
    const long long span = static_cast<long long>(range.iHigh) - range.iLow;
    if (span <= 0 || position <= range.iLow) return;

    const double fraction = static_cast<double>(
        std::clamp(position, range.iLow, range.iHigh) - range.iLow) /
        static_cast<double>(span);
    RECT completed{client};
    const LONG_PTR style = GetWindowLongPtrW(progress_bar, GWL_STYLE);
    if ((style & PBS_VERTICAL) != 0) {
        const int height = client.bottom - client.top;
        completed.top = completed.bottom -
            static_cast<LONG>(fraction * static_cast<double>(height));
    } else {
        const int width = client.right - client.left;
        completed.right = completed.left +
            static_cast<LONG>(fraction * static_cast<double>(width));
    }
    if (!IsRectEmpty(&completed)) fill_solid_rect(dc, completed, fill);
}

LRESULT CALLBACK flat_progress_subclass_proc(
    HWND window, UINT message, WPARAM wparam, LPARAM lparam,
    UINT_PTR subclass_id, DWORD_PTR) {
    switch (message) {
        case WM_ERASEBKGND:
            if (is_dark() && !is_high_contrast()) return TRUE;
            break;
        case WM_PAINT:
            if (is_dark() && !is_high_contrast()) {
                PAINTSTRUCT paint{};
                HDC dc = BeginPaint(window, &paint);
                paint_flat_progress_bar(window, dc);
                EndPaint(window, &paint);
                return 0;
            }
            break;
        case WM_PRINTCLIENT:
            if (is_dark() && !is_high_contrast()) {
                paint_flat_progress_bar(window, reinterpret_cast<HDC>(wparam));
                return 0;
            }
            break;
        case WM_NCDESTROY:
            RemoveWindowSubclass(window, flat_progress_subclass_proc, subclass_id);
            break;
    }

    const LRESULT result = DefSubclassProc(window, message, wparam, lparam);
    switch (message) {
        case PBM_DELTAPOS:
        case PBM_SETPOS:
        case PBM_SETRANGE:
        case PBM_SETRANGE32:
        case PBM_SETSTATE:
        case PBM_STEPIT:
            InvalidateRect(window, nullptr, FALSE);
            break;
    }
    return result;
}

void remove_progress_edges(HWND progress_bar) {
    const LONG_PTR style = GetWindowLongPtrW(progress_bar, GWL_STYLE);
    const LONG_PTR extended_style = GetWindowLongPtrW(progress_bar, GWL_EXSTYLE);
    const LONG_PTR flat_style = style & ~static_cast<LONG_PTR>(WS_BORDER);
    const LONG_PTR flat_extended_style = extended_style &
        ~static_cast<LONG_PTR>(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE | WS_EX_WINDOWEDGE);
    if (flat_style == style && flat_extended_style == extended_style) return;

    SetWindowLongPtrW(progress_bar, GWL_STYLE, flat_style);
    SetWindowLongPtrW(progress_bar, GWL_EXSTYLE, flat_extended_style);
    SetWindowPos(progress_bar, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                     SWP_FRAMECHANGED);
}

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

void apply_progress_bar(HWND progress_bar) {
    if (progress_bar == nullptr) return;

    if (is_dark() && !is_high_contrast()) {
        // The themed progress renderer can add its own light bevel even when
        // the HWND has no border styles. Own the entire client area so the
        // result stays flat across Windows versions and theme revisions.
        dmlib::removeProgressBarCtrlSubclass(progress_bar);
        SetWindowTheme(progress_bar, L"", L"");
        // Disabling visual styles can itself add WS_EX_STATICEDGE to a
        // progress control, so strip edge styles after the theme transition.
        remove_progress_edges(progress_bar);
        SetWindowSubclass(progress_bar, flat_progress_subclass_proc,
                          kFlatProgressSubclass, 0);
    } else {
        RemoveWindowSubclass(progress_bar, flat_progress_subclass_proc,
                             kFlatProgressSubclass);
        dmlib::removeProgressBarCtrlSubclass(progress_bar);
        apply_control(progress_bar);
    }
    RedrawWindow(progress_bar, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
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
