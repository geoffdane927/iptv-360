#include "iptv360/theme.hpp"

#include <cstdlib>
#include <iostream>

int main() {
    iptv360::ThemeSettings input;
    input.preset = iptv360::ThemePreset::Ocean;
    input.accent_r = 22;
    input.accent_g = 144;
    input.accent_b = 201;
    input.corner_rounding = 24.0f;
    input.interface_scale = 1.15f;
    input.compact_sidebar = true;
    input.background_r = 31; input.background_g = 42; input.background_b = 53;
    input.sidebar_r = 61; input.sidebar_g = 72; input.sidebar_b = 83;
    input.panel_r = 91; input.panel_g = 102; input.panel_b = 113;
    const auto output = iptv360::parse_theme(iptv360::serialize_theme(input));
    if (output.preset != input.preset || output.accent_r != 22 ||
        output.accent_g != 144 || output.accent_b != 201 ||
        output.corner_rounding != 24.0f || output.interface_scale != 1.15f ||
        !output.compact_sidebar || output.background_r != 31 || output.background_g != 42 ||
        output.background_b != 53 || output.sidebar_r != 61 || output.sidebar_g != 72 ||
        output.sidebar_b != 83 || output.panel_r != 91 || output.panel_g != 102 || output.panel_b != 113) {
        std::cerr << "Theme settings round-trip failed\n";
        return 1;
    }
    const auto fallback = iptv360::parse_theme("invalid");
    if (fallback.preset != iptv360::ThemePreset::Midnight) return 1;
    std::cout << "All theme tests passed.\n";
    return 0;
}
