cmake_minimum_required(VERSION 3.20)
project(menu_base_v2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)
target_link_libraries(imgui PUBLIC d3d11 dxgi d3dcompiler dwmapi)

add_executable(menu_base_v2 WIN32
    src/main.cpp
    src/menu/menu.cpp
    src/menu/widgets.cpp
)
target_include_directories(menu_base_v2 PRIVATE src)
target_link_libraries(menu_base_v2 PRIVATE imgui)

if(MSVC)
    target_compile_definitions(menu_base_v2 PRIVATE UNICODE _UNICODE)
    target_compile_options(menu_base_v2 PRIVATE /W3 /utf-8)
endif()

add_custom_command(TARGET menu_base_v2 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:menu_base_v2>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/fonts/ProggyClean.ttf"
        "$<TARGET_FILE_DIR:menu_base_v2>/fonts/ProggyClean.ttf"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/fonts/ProggyTiny.ttf"
        "$<TARGET_FILE_DIR:menu_base_v2>/fonts/ProggyTiny.ttf"
)
