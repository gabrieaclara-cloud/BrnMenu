cmake_minimum_required(VERSION 3.20)
project(BrnMenu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB IMGUI_SRC
    "imgui/imgui.cpp"
    "imgui/imgui_draw.cpp"
    "imgui/imgui_tables.cpp"
    "imgui/imgui_widgets.cpp"
    "imgui/backends/imgui_impl_win32.cpp"
    "imgui/backends/imgui_impl_dx11.cpp"
)

add_executable(BrnMenu
    src/main.cpp
    ${IMGUI_SRC}
)

target_include_directories(BrnMenu PRIVATE
    imgui
    imgui/backends
    src
)

target_link_libraries(BrnMenu PRIVATE
    d3d11
    dxgi
    d3dcompiler
    user32
    gdi32
    winhttp
    psapi
)

if (MSVC)
    target_compile_options(BrnMenu PRIVATE /W3 /O2)
    target_link_options(BrnMenu PRIVATE /SUBSYSTEM:WINDOWS)
endif()
add_custom_command(TARGET BrnMenu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/offsets.txt"
        "$<TARGET_FILE_DIR:BrnMenu>/offsets.txt"
)
