# Wimukthi.Win32Theme

A reusable C++20 theming facade for native Win32 applications. It wraps a
pinned copy of [Darkmodelib](https://github.com/ozone10/win32-darkmodelib) and
keeps application code independent from undocumented UxTheme APIs, control
subclassing, menu-bar painting, and Windows-version checks.

## Features

- System, forced-light, forced-dark, and classic modes
- Optional application palette
- Dark title bars and Win32 menu bars
- Common-control theming and subclassing
- Runtime `WM_SETTINGCHANGE` handling
- High Contrast fallback
- Dark-aware message boxes
- Static linking with MSVC, MinGW GCC, or CMake

Applications should carry a Common Controls v6 manifest. Darkmodelib targets
Windows 10 version 1809 and newer for complete dark-mode support and falls back
on older systems.

## Basic use

```cpp
#include <wimukthi/win32_theme.hpp>

using namespace wimukthi::win32_theme;

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    Configuration theme;
    theme.mode = Mode::system;
    initialize(theme);

    // Create the HWND and its children...
    attach(main_window);

    // In the window procedure:
    // case WM_SETTINGCHANGE:
    //     if (handle_setting_change(lparam)) refresh(main_window);
}
```

Owner-drawn applications can opt into only the window shell:

```cpp
AttachOptions options;
options.child_controls = false;
options.control_colours = false;
options.custom_draw_notifications = false;
attach(main_window, options);
```

Use `apply_control`, `apply_combo_box`, `apply_progress_bar`, and
`apply_title_bar` when controls are created incrementally. The progress helper
uses the framework's borderless dark painter and restores native rendering in
light, classic, and High Contrast modes. `apply_control(control, light_theme)`
lets an application choose the light-mode reset class; pass `nullptr` for
controls whose default light rendering must be restored without an explicit
theme class.

## CMake

```cmake
add_subdirectory(path/to/Wimukthi.Win32Theme)
target_link_libraries(MyApp PRIVATE Wimukthi::Win32Theme)
```

To build and exercise the framework itself:

```powershell
cmake -S . -B build -DWIMUKTHI_WIN32_THEME_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release
cmake --install build --config Release --prefix out
```

An installed copy can be consumed with:

```cmake
find_package(WimukthiWin32Theme CONFIG REQUIRED)
target_link_libraries(MyApp PRIVATE Wimukthi::Win32Theme)
```

Visual Studio `.vcxproj` applications can import the supplied property sheet
after `Microsoft.Cpp.props`:

```xml
<Import Project="..\Wimukthi.Win32Theme\Wimukthi.Win32Theme.props" />
```

The property sheet adds the facade and pinned Darkmodelib sources, include
directories, compile definitions, and required Windows libraries.

The library is static and requires C++20. Darkmodelib is pinned to commit
`fa99647299c4edb3cf662bc14f19b5451090723e`; update that dependency deliberately
and test on supported Windows 10 and Windows 11 builds.

## Licensing

The facade is MIT-licensed. Vendored Darkmodelib files retain their MPL-2.0 and
MIT notices. See `THIRD_PARTY_NOTICES.md` and the licenses inside
`third_party/darkmodelib`.
