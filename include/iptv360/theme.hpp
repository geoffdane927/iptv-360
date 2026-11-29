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
    float corner_rounding = 16.0f;
    float interface_scale = 1.0f;
    bool compact_sidebar = false;
};

std::string serialize_theme(const ThemeSettings& settings);
ThemeSettings parse_theme(const std::string& text);

} // namespace iptv360
