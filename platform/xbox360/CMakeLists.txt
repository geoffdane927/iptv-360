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

# HTTP/HTTPS transport for playlist and XMLTV downloads. The XenosWorks
# curl fork supplies an xsdk-specific Mbed TLS configuration.
FetchContent_Declare(mbedtls_xenon
    GIT_REPOSITORY https://github.com/xenosworks/mbedtls-xenon.git
    GIT_TAG xenon
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(mbedtls_xenon)
if(NOT mbedtls_xenon_POPULATED)
    FetchContent_Populate(mbedtls_xenon)
endif()
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(GEN_FILES OFF CACHE BOOL "" FORCE)
set(DISABLE_PACKAGE_CONFIG_AND_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${mbedtls_xenon_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/mbedtls" EXCLUDE_FROM_ALL)

FetchContent_Declare(curl_xenon
    GIT_REPOSITORY https://github.com/xenosworks/curl-xenon.git
    GIT_TAG xenon
    GIT_SHALLOW FALSE
)
FetchContent_GetProperties(curl_xenon)
if(NOT curl_xenon_POPULATED)
    FetchContent_Populate(curl_xenon)
endif()
set(CURL_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CURL_USE_MBEDTLS ON CACHE BOOL "" FORCE)
set(CURL_USE_CMAKECONFIG ON CACHE BOOL "" FORCE)
set(MBEDTLS_INCLUDE_DIR "${mbedtls_xenon_SOURCE_DIR}/include" CACHE PATH "" FORCE)
set(MBEDTLS_LIBRARY mbedtls CACHE STRING "" FORCE)
set(MBEDX509_LIBRARY mbedx509 CACHE STRING "" FORCE)
set(MBEDCRYPTO_LIBRARY mbedcrypto CACHE STRING "" FORCE)
add_subdirectory("${curl_xenon_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/curl" EXCLUDE_FROM_ALL)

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

add_executable(iptv360_xbox360 main.cpp http_client.cpp)
target_include_directories(iptv360_xbox360 PRIVATE "${XSDK_ROOT}/include")
target_link_libraries(iptv360_xbox360 PRIVATE iptv360_core iptv360_imgui CURL::libcurl mbedtls)
target_compile_features(iptv360_xbox360 PRIVATE cxx_std_17)
target_compile_options(iptv360_xbox360 PRIVATE -Wall -Wextra)
xsdk_add_xex(iptv360_xbox360 TITLE_ID 0x49503630 NAME "IPTV-360")
# ImGui's compiled-in default font keeps the XEX self-contained.
configure_file("${mbedtls_xenon_SOURCE_DIR}/programs/xsdk/cacert.pem" "${CMAKE_CURRENT_BINARY_DIR}/cacert.pem" COPYONLY)
add_custom_command(TARGET iptv360_xbox360 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_BINARY_DIR}/cacert.pem"
        "$<TARGET_FILE_DIR:iptv360_xbox360>/cacert.pem"
    VERBATIM
)
