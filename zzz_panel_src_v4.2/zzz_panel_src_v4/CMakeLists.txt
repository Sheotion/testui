cmake_minimum_required(VERSION 3.20)
project(zzz_panel LANGUAGES CXX C)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

# Self-contained DLL: ImGui 1.93 + MinHook 1.3.3 compile in directly from
# needing/ (static CRT /MT). No external clone needed.
add_library(zzz_panel SHARED
    dllmain.cpp
    menu.cpp
    hooks.cpp
    dex_explorer.cpp
    needing/imgui.cpp
    needing/imgui_draw.cpp
    needing/imgui_tables.cpp
    needing/imgui_widgets.cpp
    needing/imgui_impl_win32.cpp
    needing/imgui_impl_dx11.cpp
    needing/minhook_src/src/hook.c
    needing/minhook_src/src/buffer.c
    needing/minhook_src/src/trampoline.c
    needing/minhook_src/src/hde/hde64.c
)

target_include_directories(zzz_panel PRIVATE
    .
    needing
    needing/minhook_src/include
    needing/minhook_src/src
)

target_link_libraries(zzz_panel PRIVATE
    d3d11
    windowscodecs
    dxgi
    gdi32
    user32
    winmm
    imm32
    ole32
    oleaut32
    shell32
    advapi32
)

# Optional: strip the .exp/.lib byproducts noise for a DLL
set_target_properties(zzz_panel PROPERTIES PREFIX "")
