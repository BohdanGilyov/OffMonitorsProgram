cmake_minimum_required(VERSION 3.20)
project(OffMonitors VERSION 2.0.0 LANGUAGES C)

if(NOT WIN32)
    message(FATAL_ERROR "Select a Windows toolchain, for example MinGW-w64 in CLion.")
endif()

enable_language(RC)
add_executable(OffMonitors WIN32 src/main.c src/screens.c src/screens.h assets/app.rc)
target_include_directories(OffMonitors PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/assets")
set_target_properties(OffMonitors PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
target_compile_definitions(OffMonitors PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN
    WINVER=0x0A00 _WIN32_WINNT=0x0A00)
target_link_libraries(OffMonitors PRIVATE user32 gdi32 shell32)
if(MSVC)
    target_compile_options(OffMonitors PRIVATE /W4)
else()
    target_compile_options(OffMonitors PRIVATE -Wall -Wextra -Wpedantic)
    if(MINGW)
        target_link_options(OffMonitors PRIVATE "$<$<CONFIG:Release>:-s>")
    endif()
endif()
