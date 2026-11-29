cmake_minimum_required(VERSION 3.16)
project(iptv360 VERSION 0.1.0 LANGUAGES CXX)

option(IPTV360_BUILD_TESTS "Build portable core tests" ON)

add_library(iptv360_core
    src/m3u.cpp
    src/server_profiles.cpp
    src/playback.cpp
    src/main_menu.cpp
    src/xmltv.cpp
    src/theme.cpp
    src/favorites.cpp
    src/video_quality.cpp
)
target_include_directories(iptv360_core PUBLIC include)
target_compile_features(iptv360_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(iptv360_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(iptv360_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(IPTV360_BUILD_TESTS)
    enable_testing()
    add_executable(iptv360_tests tests/test_m3u.cpp)
    target_link_libraries(iptv360_tests PRIVATE iptv360_core)
    add_test(NAME iptv360_tests COMMAND iptv360_tests)

    add_executable(iptv360_app_tests tests/test_app.cpp)
    target_link_libraries(iptv360_app_tests PRIVATE iptv360_core)
    add_test(NAME iptv360_app_tests COMMAND iptv360_app_tests)

    add_executable(iptv360_xmltv_tests tests/test_xmltv.cpp)
    target_link_libraries(iptv360_xmltv_tests PRIVATE iptv360_core)
    add_test(NAME iptv360_xmltv_tests COMMAND iptv360_xmltv_tests)

    add_executable(iptv360_theme_tests tests/test_theme.cpp)
    target_link_libraries(iptv360_theme_tests PRIVATE iptv360_core)
    add_test(NAME iptv360_theme_tests COMMAND iptv360_theme_tests)

    add_executable(iptv360_favorites_tests tests/test_favorites.cpp)
    target_link_libraries(iptv360_favorites_tests PRIVATE iptv360_core)
    add_test(NAME iptv360_favorites_tests COMMAND iptv360_favorites_tests)
endif()

    add_executable(iptv360_video_quality_tests tests/test_video_quality.cpp)
    target_link_libraries(iptv360_video_quality_tests PRIVATE iptv360_core)
    add_test(NAME iptv360_video_quality_tests COMMAND iptv360_video_quality_tests)
