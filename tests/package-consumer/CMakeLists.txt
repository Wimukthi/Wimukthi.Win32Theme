cmake_minimum_required(VERSION 3.24)
project(WimukthiWin32ThemePackageConsumer LANGUAGES CXX)

find_package(WimukthiWin32Theme CONFIG REQUIRED)

add_executable(package_consumer main.cpp)
target_link_libraries(package_consumer PRIVATE Wimukthi::Win32Theme)
