#pragma once

#include <cstdint>
#include <string>

namespace iptv360 {

enum class ThemePreset : std::uint8_t {
    Midnight = 0,
    Ocean = 1,
    AMOLED = 2,
    Light = 3,
    Sunset = 4,
    Custom = 5
};

struct ThemeSettings {
    ThemePreset preset = ThemePreset::Midnight;
    std::uint8_t accent_r = 151;
    std::uint8_t accent_g = 126;
    std::uint8_t accent_b = 255;
    std::uint8_t background_r = 9, background_g = 14, background_b = 26;
    std::uint8_t sidebar_r = 12, sidebar_g = 19, sidebar_b = 34;
    std::uint8_t panel_r = 20, panel_g = 29, panel_b = 48;
    float corner_rounding = 16.0f;
    float interface_scale = 1.0f;
    bool compact_sidebar = false;
};

std::string serialize_theme(const ThemeSettings& settings);
ThemeSettings parse_theme(const std::string& text);

} // namespace iptv360
