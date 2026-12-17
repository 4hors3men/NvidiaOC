cmake_minimum_required(VERSION 3.20)
project(NvidiaOC VERSION 1.3.13 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8 /EHsc /permissive-)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS -DNOMINMAX -DUNICODE -D_UNICODE)
endif()

add_executable(NvidiaOC WIN32
    src/main.cpp
    src/app.rc
)

target_include_directories(NvidiaOC PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_link_libraries(NvidiaOC PRIVATE
    comctl32
    uxtheme
    dwmapi
    shell32
    ole32
    comdlg32
    user32
    gdi32
    advapi32
)

if(MSVC)
    target_link_options(NvidiaOC PRIVATE
        "/MANIFEST:EMBED"
        "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'"
    )
endif()

set_target_properties(NvidiaOC PROPERTIES
    OUTPUT_NAME "NvidiaOC"
)

add_library(vf_curve SHARED
    src/vf_curve_addon.cpp
)

target_include_directories(vf_curve PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(vf_curve PRIVATE
    comctl32
    uxtheme
    dwmapi
    user32
    gdi32
)

set_target_properties(vf_curve PROPERTIES
    OUTPUT_NAME "vf_curve"
    PREFIX ""
)
