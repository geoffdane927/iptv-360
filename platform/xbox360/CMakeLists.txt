cmake_minimum_required(VERSION 3.25)
project(iptv360_xbox360 LANGUAGES C CXX)

include(FetchContent)
set(IPTV360_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(XSDK_ROOT "" CACHE PATH "Path to the xenosworks/xsdk checkout")
if(NOT XSDK_ROOT)
    get_filename_component(_toolchain_dir "${CMAKE_TOOLCHAIN_FILE}" DIRECTORY)
    get_filename_component(XSDK_ROOT "${_toolchain_dir}/.." ABSOLUTE)
endif()
if(NOT EXISTS "${XSDK_ROOT}/include/xsdk/gpu.h")
    message(FATAL_ERROR "XSDK_ROOT must point to a xenosworks/xsdk checkout")
endif()
if(NOT COMMAND xsdk_add_xex)
    message(FATAL_ERROR "Use xsdk's cmake/xsdk.cmake as CMAKE_TOOLCHAIN_FILE")
endif()
if(NOT EXISTS "${XSDK_ROOT}/build/libxsdk.a")
    message(FATAL_ERROR "Build xsdk first: cd XSDK_ROOT && make")
endif()

FetchContent_Declare(imgui_xenon
    GIT_REPOSITORY https://github.com/xenosworks/imgui-xenon.git
    GIT_TAG 66f7e0330c9ad5bf252592f0b2c7c462becd1690
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(imgui_xenon)
if(NOT imgui_xenon_POPULATED)
    FetchContent_Populate(imgui_xenon)
endif()
set(IMGUI_DIR "${imgui_xenon_SOURCE_DIR}")

add_library(iptv360_imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_xsdk.cpp"
)
target_include_directories(iptv360_imgui PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/backends" "${XSDK_ROOT}/include")
target_compile_definitions(iptv360_imgui PUBLIC IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
target_compile_options(iptv360_imgui PRIVATE -Wall -Wextra)

set(IPTV360_BUILD_TESTS OFF CACHE BOOL "Do not build desktop tests in the console target" FORCE)
add_subdirectory("${IPTV360_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/portable-core" EXCLUDE_FROM_ALL)

add_executable(iptv360_xbox360 main.cpp)
target_include_directories(iptv360_xbox360 PRIVATE "${XSDK_ROOT}/include")
target_link_libraries(iptv360_xbox360 PRIVATE iptv360_core iptv360_imgui)
target_compile_features(iptv360_xbox360 PRIVATE cxx_std_17)
target_compile_options(iptv360_xbox360 PRIVATE -Wall -Wextra)
xsdk_add_xex(iptv360_xbox360 TITLE_ID 0x49503630 NAME "IPTV-360")
# Roboto is bundled by the pinned ImGui source. Keep it beside the XEX: the
# console loads it through game:\\Roboto-Medium.ttf for smooth scalable text.
add_custom_command(TARGET iptv360_xbox360 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${IMGUI_DIR}/misc/fonts/Roboto-Medium.ttf"
        "$<TARGET_FILE_DIR:iptv360_xbox360>/Roboto-Medium.ttf"
    VERBATIM
)
