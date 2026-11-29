#include "iptv360/theme.hpp"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace iptv360 {

std::string serialize_theme(const ThemeSettings& s) {
    std::ostringstream out;
    out << "IPTV360-THEME 1\n"
        << static_cast<unsigned>(s.preset) << ' '
        << static_cast<unsigned>(s.accent_r) << ' '
        << static_cast<unsigned>(s.accent_g) << ' '
        << static_cast<unsigned>(s.accent_b) << ' '
        << s.corner_rounding << ' '
        << s.interface_scale << ' '
        << (s.compact_sidebar ? 1 : 0) << '\n';
    return out.str();
}

ThemeSettings parse_theme(const std::string& text) {
    ThemeSettings result;
    std::istringstream in(text);
    std::string header;
    if (!std::getline(in, header) || header != "IPTV360-THEME 1") return result;
    unsigned preset = 0, r = 151, g = 126, b = 255, compact = 0;
    float rounding = 16.0f, scale = 1.0f;
    if (!(in >> preset >> r >> g >> b >> rounding >> scale >> compact)) return result;
    if (preset > static_cast<unsigned>(ThemePreset::Custom)) return result;
    result.preset = static_cast<ThemePreset>(preset);
    result.accent_r = static_cast<std::uint8_t>(std::min(r, 255u));
    result.accent_g = static_cast<std::uint8_t>(std::min(g, 255u));
    result.accent_b = static_cast<std::uint8_t>(std::min(b, 255u));
    result.corner_rounding = std::max(0.0f, std::min(rounding, 30.0f));
    result.interface_scale = std::max(0.75f, std::min(scale, 1.25f));
    result.compact_sidebar = compact != 0;
    return result;
}

} // namespace iptv360
