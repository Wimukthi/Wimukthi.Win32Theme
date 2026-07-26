cmake_minimum_required(VERSION 3.24)

project(WimukthiWin32Theme VERSION 0.1.0 LANGUAGES CXX RC)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
option(WIMUKTHI_WIN32_THEME_BUILD_TESTS "Build the framework smoke test" OFF)

set(DARKMODELIB_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/darkmodelib")
set(DARKMODELIB_SOURCES
    "${DARKMODELIB_SOURCE_DIR}/src/Darkmodelib.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibColor.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibDpi.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibHook.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibIni.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibPaintHelper.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibSubclass.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibSubclassControl.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibSubclassWindow.cpp"
    "${DARKMODELIB_SOURCE_DIR}/src/DmlibWinApi.cpp"
)

add_library(WimukthiWin32Theme STATIC
    src/win32_theme.cpp
    ${DARKMODELIB_SOURCES}
)
add_library(Wimukthi::Win32Theme ALIAS WimukthiWin32Theme)

target_compile_features(WimukthiWin32Theme PUBLIC cxx_std_20)
target_include_directories(WimukthiWin32Theme
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${DARKMODELIB_SOURCE_DIR}/include"
        "${DARKMODELIB_SOURCE_DIR}/src"
)
target_compile_definitions(WimukthiWin32Theme
    PRIVATE
        _DARKMODELIB_NO_INI_CONFIG
        _DARKMODELIB_CUSTOM_MEM=0x002
        STRICT_TYPED_ITEMIDS
        SUPPORT_UTF8
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        VC_EXTRALEAN
        UNICODE
        _UNICODE
)

if(MSVC)
    target_compile_options(WimukthiWin32Theme PRIVATE /utf-8 /W4 /permissive-)
else()
    target_compile_options(WimukthiWin32Theme PRIVATE -Wall -Wextra)
endif()

target_link_libraries(WimukthiWin32Theme
    PUBLIC
        comctl32
        comdlg32
        dwmapi
        gdi32
        shlwapi
        uxtheme
)

set_target_properties(WimukthiWin32Theme PROPERTIES
    EXPORT_NAME "Win32Theme"
    OUTPUT_NAME "wimukthi_win32_theme"
)

if(WIMUKTHI_WIN32_THEME_BUILD_TESTS)
    enable_testing()
    add_executable(WimukthiWin32ThemeSmoke
        tests/smoke.cpp
        tests/smoke.rc
    )
    target_link_libraries(WimukthiWin32ThemeSmoke PRIVATE Wimukthi::Win32Theme)
    if(MSVC)
        # The smoke resource already embeds the Common Controls v6 manifest.
        target_link_options(WimukthiWin32ThemeSmoke PRIVATE /MANIFEST:NO)
    endif()
    add_test(NAME WimukthiWin32Theme.Smoke COMMAND WimukthiWin32ThemeSmoke)
endif()

install(TARGETS WimukthiWin32Theme
    EXPORT WimukthiWin32ThemeTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT WimukthiWin32ThemeTargets
    FILE WimukthiWin32ThemeTargets.cmake
    NAMESPACE Wimukthi::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/WimukthiWin32Theme"
)
configure_package_config_file(
    cmake/WimukthiWin32ThemeConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/WimukthiWin32ThemeConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/WimukthiWin32Theme"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/WimukthiWin32ThemeConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/WimukthiWin32ThemeConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/WimukthiWin32ThemeConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/WimukthiWin32Theme"
)
