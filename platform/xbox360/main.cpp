#include "imgui.h"
#include "imgui_impl_xsdk.h"

#include "http_client.hpp"
#include "iptv360/main_menu.hpp"
#include "iptv360/favorites.hpp"
#include "iptv360/m3u.hpp"
#include "iptv360/server_profiles.hpp"
#include "iptv360/theme.hpp"
#include "iptv360/video_quality.hpp"
#include "iptv360/xmltv.hpp"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr uint32_t kBuffers = 2;
constexpr uint32_t kSwapInterval = 1;
constexpr uint32_t kBeginTimeoutMs = 5000;
constexpr uint32_t kClearColor = 0xFF090E1A;
constexpr float kSidebarWidth = 224.0f;
constexpr float kTopbarHeight = 76.0f;

struct Palette {
    ImU32 background = IM_COL32(9, 14, 26, 255);
    ImU32 sidebar = IM_COL32(12, 19, 34, 255);
    ImU32 panel = IM_COL32(20, 29, 48, 255);
    ImU32 line = IM_COL32(54, 67, 91, 150);
    ImU32 text = IM_COL32(242, 246, 255, 255);
    ImU32 muted = IM_COL32(143, 158, 184, 255);
    ImU32 purple = IM_COL32(151, 126, 255, 255);
    ImU32 cyan = IM_COL32(91, 213, 226, 255);
    ImU32 green = IM_COL32(89, 218, 166, 255);
};
Palette g;
iptv360::ThemeSettings g_theme;
float g_custom_accent[3] = {151.0f / 255.0f, 126.0f / 255.0f, 1.0f};
float g_custom_background[3] = {9.0f / 255.0f, 14.0f / 255.0f, 26.0f / 255.0f};
float g_custom_sidebar[3] = {12.0f / 255.0f, 19.0f / 255.0f, 34.0f / 255.0f};
float g_custom_panel[3] = {20.0f / 255.0f, 29.0f / 255.0f, 48.0f / 255.0f};
std::string g_theme_status = "Theme settings are stored on this console.";
const char* kThemeFile = "game:\\iptv360-theme.cfg";

iptv360::VideoQualitySettings g_video_quality;
std::string g_video_quality_status = "Automatic quality will adapt when playback metrics are available.";
const char* kVideoQualityFile = "game:\\iptv360-video.cfg";

void load_video_quality() {
    std::ifstream file(kVideoQualityFile, std::ios::binary);
    if (file) {
        const std::string data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        g_video_quality = iptv360::parse_video_quality(data);
    }
}

bool save_video_quality() {
    const std::string data = iptv360::serialize_video_quality(g_video_quality);
    std::ofstream file(kVideoQualityFile, std::ios::binary | std::ios::trunc);
    if (!file) { g_video_quality_status = "Could not save video quality settings."; return false; }
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
    file.flush();
    if (!file.good()) { g_video_quality_status = "Video quality save failed."; return false; }
    g_video_quality_status = "Video quality settings saved on this console.";
    return true;
}

std::vector<iptv360::ServerProfile> g_profiles;
char g_profile_name[128] = {};
char g_playlist_url[768] = {};
char g_epg_url[768] = {};
int g_selected_profile = -1;
std::string g_profile_status = "Profiles are stored on the console.";
const char* kProfileFile = "game:\\iptv360-profiles.txt";

ImU32 rgb(unsigned r, unsigned green, unsigned b, unsigned a = 255) {
    return IM_COL32(r, green, b, a);
}

void apply_palette() {
    unsigned r = g_theme.accent_r, green = g_theme.accent_g, b = g_theme.accent_b;
    switch (g_theme.preset) {
    case iptv360::ThemePreset::Midnight:
        g.background = rgb(9, 14, 26); g.sidebar = rgb(12, 19, 34);
        g.panel = rgb(20, 29, 48); g.line = rgb(54, 67, 91, 150);
        break;
    case iptv360::ThemePreset::Ocean:
        g.background = rgb(5, 20, 31); g.sidebar = rgb(7, 29, 43);
        g.panel = rgb(12, 43, 59); g.line = rgb(45, 103, 125, 170);
        r = 36; green = 190; b = 210;
        break;
    case iptv360::ThemePreset::AMOLED:
        g.background = rgb(0, 0, 0); g.sidebar = rgb(5, 5, 7);
        g.panel = rgb(15, 15, 18); g.line = rgb(66, 66, 75, 180);
        r = 80; green = 220; b = 150;
        break;
    case iptv360::ThemePreset::Light:
        g.background = rgb(235, 240, 248); g.sidebar = rgb(221, 229, 241);
        g.panel = rgb(250, 252, 255); g.line = rgb(175, 188, 208, 220);
        r = 91; green = 91; b = 210;
        g.text = rgb(25, 35, 52); g.muted = rgb(91, 105, 127);
        break;
    case iptv360::ThemePreset::Sunset:
        g.background = rgb(24, 13, 27); g.sidebar = rgb(35, 17, 35);
        g.panel = rgb(51, 27, 45); g.line = rgb(112, 62, 76, 180);
        r = 255; green = 125; b = 91;
        break;
    case iptv360::ThemePreset::Custom:
        g.background = rgb(g_theme.background_r, g_theme.background_g, g_theme.background_b);
        g.sidebar = rgb(g_theme.sidebar_r, g_theme.sidebar_g, g_theme.sidebar_b);
        g.panel = rgb(g_theme.panel_r, g_theme.panel_g, g_theme.panel_b);
        g.line = rgb(90, 105, 130, 170);
        break;
    }
    if (g_theme.preset != iptv360::ThemePreset::Light) {
        g.text = rgb(242, 246, 255);
        g.muted = rgb(143, 158, 184);
    }
    g.purple = rgb(r, green, b);
    g.cyan = g_theme.preset == iptv360::ThemePreset::Ocean ? rgb(83, 220, 225) :
             g_theme.preset == iptv360::ThemePreset::Sunset ? rgb(255, 183, 104) : rgb(91, 213, 226);
    g.green = rgb(89, 218, 166);
}

void capture_theme_surfaces() {
    const ImVec4 bg = ImGui::ColorConvertU32ToFloat4(g.background);
    const ImVec4 side = ImGui::ColorConvertU32ToFloat4(g.sidebar);
    const ImVec4 panel = ImGui::ColorConvertU32ToFloat4(g.panel);
    g_theme.background_r = static_cast<std::uint8_t>(bg.x * 255.0f + 0.5f);
    g_theme.background_g = static_cast<std::uint8_t>(bg.y * 255.0f + 0.5f);
    g_theme.background_b = static_cast<std::uint8_t>(bg.z * 255.0f + 0.5f);
    g_theme.sidebar_r = static_cast<std::uint8_t>(side.x * 255.0f + 0.5f);
    g_theme.sidebar_g = static_cast<std::uint8_t>(side.y * 255.0f + 0.5f);
    g_theme.sidebar_b = static_cast<std::uint8_t>(side.z * 255.0f + 0.5f);
    g_theme.panel_r = static_cast<std::uint8_t>(panel.x * 255.0f + 0.5f);
    g_theme.panel_g = static_cast<std::uint8_t>(panel.y * 255.0f + 0.5f);
    g_theme.panel_b = static_cast<std::uint8_t>(panel.z * 255.0f + 0.5f);
    g_custom_background[0] = bg.x; g_custom_background[1] = bg.y; g_custom_background[2] = bg.z;
    g_custom_sidebar[0] = side.x; g_custom_sidebar[1] = side.y; g_custom_sidebar[2] = side.z;
    g_custom_panel[0] = panel.x; g_custom_panel[1] = panel.y; g_custom_panel[2] = panel.z;
}

void load_theme() {
    std::ifstream file(kThemeFile, std::ios::binary);
    if (file) {
        const std::string data((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
        g_theme = iptv360::parse_theme(data);
    }
    g_custom_accent[0] = g_theme.accent_r / 255.0f;
    g_custom_accent[1] = g_theme.accent_g / 255.0f;
    g_custom_accent[2] = g_theme.accent_b / 255.0f;
    g_custom_background[0] = g_theme.background_r / 255.0f;
    g_custom_background[1] = g_theme.background_g / 255.0f;
    g_custom_background[2] = g_theme.background_b / 255.0f;
    g_custom_sidebar[0] = g_theme.sidebar_r / 255.0f;
    g_custom_sidebar[1] = g_theme.sidebar_g / 255.0f;
    g_custom_sidebar[2] = g_theme.sidebar_b / 255.0f;
    g_custom_panel[0] = g_theme.panel_r / 255.0f;
    g_custom_panel[1] = g_theme.panel_g / 255.0f;
    g_custom_panel[2] = g_theme.panel_b / 255.0f;
    apply_palette();
}

bool save_theme() {
    g_theme.accent_r = static_cast<std::uint8_t>(g_custom_accent[0] * 255.0f + 0.5f);
    g_theme.accent_g = static_cast<std::uint8_t>(g_custom_accent[1] * 255.0f + 0.5f);
    g_theme.accent_b = static_cast<std::uint8_t>(g_custom_accent[2] * 255.0f + 0.5f);
    g_theme.background_r = static_cast<std::uint8_t>(g_custom_background[0] * 255.0f + 0.5f);
    g_theme.background_g = static_cast<std::uint8_t>(g_custom_background[1] * 255.0f + 0.5f);
    g_theme.background_b = static_cast<std::uint8_t>(g_custom_background[2] * 255.0f + 0.5f);
    g_theme.sidebar_r = static_cast<std::uint8_t>(g_custom_sidebar[0] * 255.0f + 0.5f);
    g_theme.sidebar_g = static_cast<std::uint8_t>(g_custom_sidebar[1] * 255.0f + 0.5f);
    g_theme.sidebar_b = static_cast<std::uint8_t>(g_custom_sidebar[2] * 255.0f + 0.5f);
    g_theme.panel_r = static_cast<std::uint8_t>(g_custom_panel[0] * 255.0f + 0.5f);
    g_theme.panel_g = static_cast<std::uint8_t>(g_custom_panel[1] * 255.0f + 0.5f);
    g_theme.panel_b = static_cast<std::uint8_t>(g_custom_panel[2] * 255.0f + 0.5f);
    std::ofstream file(kThemeFile, std::ios::binary | std::ios::trunc);
    if (!file) {
        g_theme_status = "Could not save game:\\iptv360-theme.cfg";
        return false;
    }
    const std::string data = iptv360::serialize_theme(g_theme);
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
    file.flush();
    if (!file.good()) {
        g_theme_status = "Theme save failed.";
        return false;
    }
    g_theme_status = "Theme saved on this console.";
    return true;
}

std::string g_active_profile_id;
std::vector<iptv360::Favorite> g_favorites;
const char* kFavoritesFile = "game:\\iptv360-favorites.txt";

void load_favorites() {
    std::ifstream file(kFavoritesFile, std::ios::binary);
    if (file) {
        const std::string data((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
        g_favorites = iptv360::parse_favorites(data);
    }
}

void save_favorites() {
    std::ofstream file(kFavoritesFile, std::ios::binary | std::ios::trunc);
    if (file) file << iptv360::serialize_favorites(g_favorites);
}

bool channel_is_favorite(const iptv360::Channel& channel) {
    for (const auto& favorite : g_favorites)
        if (favorite.profile_id == g_active_profile_id && favorite.channel_url == channel.url)
            return true;
    return false;
}

void toggle_channel_favorite(const iptv360::Channel& channel) {
    for (auto it = g_favorites.begin(); it != g_favorites.end(); ++it) {
        if (it->profile_id == g_active_profile_id && it->channel_url == channel.url) {
            g_favorites.erase(it);
            save_favorites();
            return;
        }
    }
    g_favorites.push_back({g_active_profile_id, channel.url, channel.name});
    save_favorites();
}

std::vector<iptv360::Channel> g_channels;
iptv360::EpgDocument g_epg;
int g_selected_channel = -1;
char g_channel_search[128] = {};
int g_group_filter = 0;
std::string g_channel_status = "Choose a source, then refresh its playlist.";
const char* kActiveProfileFile = "game:\\iptv360-active.txt";

void load_active_profile() {
    std::ifstream file(kActiveProfileFile, std::ios::binary);
    if (file) std::getline(file, g_active_profile_id);
    if (g_active_profile_id.empty() && !g_profiles.empty())
        g_active_profile_id = g_profiles.front().id;
}

void save_active_profile() {
    std::ofstream file(kActiveProfileFile, std::ios::binary | std::ios::trunc);
    if (file) file << g_active_profile_id;
}

int active_profile_index() {
    for (std::size_t i = 0; i < g_profiles.size(); ++i)
        if (g_profiles[i].id == g_active_profile_id) return static_cast<int>(i);
    return g_profiles.empty() ? -1 : 0;
}

void refresh_active_playlist() {
    const int index = active_profile_index();
    if (index < 0) {
        g_channel_status = "Add a playlist in Sources before refreshing.";
        return;
    }
    g_active_profile_id = g_profiles[static_cast<std::size_t>(index)].id;
    const auto profile = g_profiles[static_cast<std::size_t>(index)];
    g_channel_status = "Downloading playlist...";
    const auto response = iptv360::xbox360::http_get(profile.playlist_url, 12u * 1024u * 1024u, 45);
    if (!response.ok) {
        g_channel_status = "Playlist download failed: " + response.error;
        return;
    }
    auto parsed = iptv360::parse_m3u(response.body);
    if (parsed.channels.empty()) {
        g_channel_status = parsed.warnings.empty() ? "No channels found in this playlist." : parsed.warnings.front();
        return;
    }
    g_channels = std::move(parsed.channels);
    g_selected_channel = g_channels.empty() ? -1 : 0;
    save_active_profile();
    g_channel_status = "Loaded " + std::to_string(g_channels.size()) + " channels from " + profile.name + ".";

    g_epg = {};
    if (!profile.epg_url.empty()) {
        const auto epg_response = iptv360::xbox360::http_get(profile.epg_url, 8u * 1024u * 1024u, 45);
        if (epg_response.ok) {
            g_epg = iptv360::parse_xmltv(epg_response.body);
            g_channel_status += " EPG entries: " + std::to_string(g_epg.programmes.size()) + ".";
        } else {
            g_channel_status += " EPG download failed: " + epg_response.error;
        }
    }
}

void load_profiles() {
    std::ifstream file(kProfileFile, std::ios::binary);
    if (file) {
        const std::string data((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
        auto parsed = iptv360::parse_profiles(data);
        g_profiles = std::move(parsed.profiles);
        if (!parsed.warnings.empty())
            g_profile_status = parsed.warnings.front().c_str();
    }
}

bool save_profiles() {
    const std::string data = iptv360::serialize_profiles(g_profiles);
    std::ofstream file(kProfileFile, std::ios::binary | std::ios::trunc);
    if (!file) {
        g_profile_status = "Could not write game:\\iptv360-profiles.txt";
        return false;
    }
    file.write(data.data(), static_cast<std::streamsize>(data.size()));
    file.flush();
    if (!file.good()) {
        g_profile_status = "Profile save failed.";
        return false;
    }
    g_profile_status = "Saved on this console.";
    return true;
}

void copy_to_field(char* destination, std::size_t capacity, const std::string& value) {
    if (capacity == 0) return;
    std::snprintf(destination, capacity, "%s", value.c_str());
}

std::string make_profile_id() {
    unsigned int suffix = static_cast<unsigned int>(g_profiles.size() + 1);
    for (;;) {
        const std::string candidate = "profile-" + std::to_string(suffix++);
        bool exists = false;
        for (const auto& profile : g_profiles)
            if (profile.id == candidate) { exists = true; break; }
        if (!exists) return candidate;
    }
}

const char* page_title(iptv360::MenuAction action) {
    switch (action) {
    case iptv360::MenuAction::LiveTv: return "Live television";
    case iptv360::MenuAction::Guide: return "TV guide";
    case iptv360::MenuAction::Servers: return "Your sources";
    case iptv360::MenuAction::Favorites: return "Favorites";
    case iptv360::MenuAction::Settings: return "Settings";
    case iptv360::MenuAction::Exit: return "Exit";
    }
    return "IPTV-360";
}

const char* page_subtitle(iptv360::MenuAction action) {
    switch (action) {
    case iptv360::MenuAction::LiveTv: return "Browse your channels and start watching.";
    case iptv360::MenuAction::Guide: return "See what's on now and what's coming next.";
    case iptv360::MenuAction::Servers: return "Manage your saved playlist connections.";
    case iptv360::MenuAction::Favorites: return "Your favourite channels, ready when you are.";
    case iptv360::MenuAction::Settings: return "Tune the app to your screen and preferences.";
    case iptv360::MenuAction::Exit: return "Return to the Xbox dashboard.";
    }
    return "";
}

void text_at(float x, float y, const char* text, ImU32 color, float size = 0.0f) {
    ImGui::SetCursorPos(ImVec2(x, y));
    if (size > 0.0f) ImGui::SetWindowFontScale(size / 20.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    if (size > 0.0f) ImGui::SetWindowFontScale(1.0f);
}

void draw_rounded_gradient(ImDrawList* draw, const ImVec2& min, const ImVec2& max,
                           ImU32 base, ImU32 accent) {
    const float width = max.x - min.x;
    const float height = max.y - min.y;
    const float radius = (width < height ? width : height) * 0.40f;
    draw->AddRectFilled(min, max, base, 22.0f);
    draw->AddCircleFilled(ImVec2(max.x - radius * 1.25f, min.y + height * 0.50f),
                          radius, accent, 48);
    draw->AddCircleFilled(ImVec2(min.x + radius * 1.25f, max.y - radius * 1.25f),
                          radius * 0.65f, IM_COL32(65, 193, 218, 30), 36);
    draw->AddRect(min, max, IM_COL32(120, 145, 190, 55), 22.0f, 0, 1.0f);
}

bool action_button(const char* label, const ImVec2& pos, const ImVec2& size,
                   bool selected, ImU32 accent = 0) {
    if (accent == 0) accent = g.purple;
    ImVec4 selected_bg = ImGui::ColorConvertU32ToFloat4(accent); selected_bg.w = selected ? 0.34f : 0.0f;
    ImVec4 hover_bg = ImGui::ColorConvertU32ToFloat4(accent); hover_bg.w = 0.14f;
    ImVec4 active_bg = ImGui::ColorConvertU32ToFloat4(accent); active_bg.w = 0.28f;
    ImGui::SetCursorPos(pos);
    ImGui::PushStyleColor(ImGuiCol_Button, selected_bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover_bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, active_bg);
    ImGui::PushStyleColor(ImGuiCol_Text, selected ? g.text : g.muted);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(15.0f, 13.0f));
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(4);
    if (selected) {
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(pos.x, pos.y + 8.0f), ImVec2(pos.x + 3.0f, pos.y + size.y - 8.0f), accent, 2.0f);
    }
    return pressed;
}

void draw_sidebar(iptv360::MainMenu& menu, iptv360::MenuAction& active, bool& home_page, float height) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(0, 0), ImVec2(kSidebarWidth, height), g.sidebar);
    draw->AddLine(ImVec2(kSidebarWidth - 1, 0), ImVec2(kSidebarWidth - 1, height), g.line);

    draw_rounded_gradient(draw, ImVec2(24, 25), ImVec2(62, 63),
                          IM_COL32(111, 91, 216, 255), IM_COL32(83, 192, 220, 80));
    text_at(75, 31, "IPTV", g.text, 22.0f);
    text_at(125, 31, "-360", g.cyan, 22.0f);
    text_at(27, 96, "YOUR SPACE", g.muted, 10.0f);
    if (action_button("HOME   Overview", ImVec2(22, 119), ImVec2(184, 46), home_page)) {
        home_page = true;
        active = iptv360::MenuAction::LiveTv;
    }
    if (home_page) ImGui::SetItemDefaultFocus();

    const auto& items = menu.items();
    const char* labels[] = {"TV     Live TV", "EPG    TV Guide", "URL    Sources",
                            "FAV    Favorites", "SET    Settings", "OUT    Exit"};
    for (std::size_t i = 0; i < items.size(); ++i) {
        const float y = 173.0f + static_cast<float>(i) * 52.0f;
        const bool selected = items[i].action == active;
        if (action_button(labels[i], ImVec2(22, y), ImVec2(184, 46), selected)) {
            active = items[i].action;
            home_page = false;
        }
        if (i == 0 && !home_page) ImGui::SetItemDefaultFocus();
    }

    const float card_y = height - 83.0f;
    draw->AddRectFilled(ImVec2(17, card_y), ImVec2(kSidebarWidth - 17, height - 18),
                        IM_COL32(255, 255, 255, 8), 13.0f);
    draw->AddCircleFilled(ImVec2(34, card_y + 24), 4.0f, g.green);
    text_at(47, card_y + 14, "MEDIA CENTER", g.text, 11.0f);
    text_at(29, card_y + 37, "Xbox 360 - Ready", g.muted, 10.0f);
}

void draw_topbar(float width) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddLine(ImVec2(kSidebarWidth, kTopbarHeight), ImVec2(width, kTopbarHeight), g.line);
    text_at(kSidebarWidth + 38, 29, "IPTV-360  /  DASHBOARD", g.muted, 10.0f);
    draw->AddCircleFilled(ImVec2(width - 145, 38), 4.0f, g.green);
    text_at(width - 132, 29, "READY", g.muted, 10.0f);
    draw->AddCircleFilled(ImVec2(width - 55, 38), 17.0f, IM_COL32(101, 91, 190, 255));
    draw->AddText(ImVec2(width - 60, 29), g.text, "G");
}

void draw_home(float width, float height, iptv360::MenuAction& active, bool& home_page) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float left = kSidebarWidth + 38.0f;
    const float content_width = width - left - 38.0f;
    const float hero_y = 112.0f;
    const float hero_h = 254.0f;

    draw_rounded_gradient(draw, ImVec2(left, hero_y), ImVec2(width - 38.0f, hero_y + hero_h),
                          IM_COL32(24, 27, 54, 255), IM_COL32(126, 102, 235, 65));
    draw->AddCircleFilled(ImVec2(width - 175, hero_y + 122), 91.0f, IM_COL32(126, 102, 235, 42));
    draw->AddCircle(ImVec2(width - 175, hero_y + 122), 112.0f, IM_COL32(161, 150, 255, 65), 0, 2.0f);
    draw->AddCircleFilled(ImVec2(width - 175, hero_y + 122), 49.0f, IM_COL32(145, 119, 246, 100));
    draw->AddCircleFilled(ImVec2(width - 175, hero_y + 122), 31.0f, IM_COL32(255, 255, 255, 34));
    draw->AddTriangleFilled(ImVec2(width - 183, hero_y + 108), ImVec2(width - 183, hero_y + 136),
                            ImVec2(width - 161, hero_y + 122), IM_COL32(255, 255, 255, 245));

    text_at(left + 30, hero_y + 29, "YOUR ENTERTAINMENT, IN ONE PLACE", g.cyan, 10.0f);
    text_at(left + 30, hero_y + 66, "Make yourself", g.text, 31.0f);
    text_at(left + 30, hero_y + 104, "at home.", g.purple, 36.0f);
    text_at(left + 30, hero_y + 155, "Your channels, your collection, your screen.", g.muted, 13.0f);

    ImGui::SetCursorPos(ImVec2(left + 30, hero_y + 194));
    ImGui::PushStyleColor(ImGuiCol_Button, g.purple);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, g.cyan);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, g.purple);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 10.0f);
    if (ImGui::Button("Explore Live TV  >", ImVec2(166, 39))) { active = iptv360::MenuAction::LiveTv; home_page = false; }
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);

    text_at(left, 397, "QUICK ACCESS", g.muted, 10.0f);
    text_at(left, 418, "Jump right in", g.text, 21.0f);
    const float gap = 15.0f;
    const float card_w = (content_width - gap * 2.0f) / 3.0f;
    const float card_y = 460.0f;
    const char* titles[] = {"Live television", "Favorites", "Your sources"};
    const char* details[] = {"Browse channels and streams", "Your saved favourite channels", "Manage saved playlist links"};
    const iptv360::MenuAction actions[] = {
        iptv360::MenuAction::LiveTv, iptv360::MenuAction::Favorites, iptv360::MenuAction::Servers
    };
    const ImU32 fills[] = {IM_COL32(37, 35, 72, 255), IM_COL32(24, 52, 65, 255), IM_COL32(48, 34, 61, 255)};
    const ImU32 accents[] = {g.purple, g.cyan, IM_COL32(207, 139, 255, 255)};
    const char* symbols[] = {"TV", "MP4", "URL"};
    for (int i = 0; i < 3; ++i) {
        const float x = left + static_cast<float>(i) * (card_w + gap);
        draw->AddRectFilled(ImVec2(x, card_y), ImVec2(x + card_w, card_y + 132), fills[i], 16.0f);
        draw->AddRect(ImVec2(x, card_y), ImVec2(x + card_w, card_y + 132), g.line, 16.0f);
        text_at(x + 18, card_y + 15, symbols[i], accents[i], 17.0f);
        text_at(x + 18, card_y + 55, titles[i], g.text, 14.0f);
        text_at(x + 18, card_y + 82, details[i], g.muted, 10.0f);
        ImGui::SetCursorPos(ImVec2(x, card_y));
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(255, 255, 255, 12));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 16.0f);
        if (ImGui::Button(i == 0 ? "##live" : i == 1 ? "##videos" : "##sources", ImVec2(card_w, 132))) {
            active = actions[i];
            home_page = false;
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
    }

    if (height > 650.0f)
        text_at(left, height - 29.0f, "PERSONAL MEDIA  -  DESIGNED FOR THE BIG SCREEN", g.muted, 9.0f);
}

void draw_live_tv(float width, float height) {
    const float left = kSidebarWidth + 38.0f;
    text_at(left, 108, "Live television", g.text, 29.0f);
    text_at(left, 147, "Refresh a saved playlist to load its channels.", g.muted, 12.0f);

    ImGui::SetCursorPos(ImVec2(left, 180.0f));
    std::vector<const char*> names;
    names.reserve(g_profiles.size());
    for (const auto& profile : g_profiles) names.push_back(profile.name.c_str());
    int selected_profile = active_profile_index();
    if (selected_profile >= 0) {
        ImGui::SetNextItemWidth(310.0f);
        if (ImGui::Combo("##active_profile", &selected_profile, names.data(),
                         static_cast<int>(names.size()))) {
            g_active_profile_id = g_profiles[static_cast<std::size_t>(selected_profile)].id;
            save_active_profile();
            g_channels.clear();
            g_epg = {};
            g_channel_status = "Source changed. Press Refresh playlist.";
        }
    } else {
        ImGui::TextColored(ImVec4(1.0f, 0.70f, 0.42f, 1.0f), "No sources saved. Open Sources first.");
    }
    ImGui::SameLine();
    if (ImGui::Button("Refresh playlist", ImVec2(170, 38))) refresh_active_playlist();

    ImGui::SetCursorPos(ImVec2(left, 231.0f));
    ImGui::SetNextItemWidth(360.0f);
    ImGui::InputTextWithHint("##channel_search", "Search channels...", g_channel_search, sizeof(g_channel_search));
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "%d channels", static_cast<int>(g_channels.size()));
    std::vector<std::string> groups(1, "All groups");
    for (const auto& channel : g_channels) {
        if (channel.group_title.empty()) continue;
        bool found = false;
        for (std::size_t i = 1; i < groups.size(); ++i)
            if (groups[i] == channel.group_title) { found = true; break; }
        if (!found) groups.push_back(channel.group_title);
    }
    if (g_group_filter >= static_cast<int>(groups.size())) g_group_filter = 0;
    std::vector<const char*> group_labels;
    for (const auto& group : groups) group_labels.push_back(group.c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(210.0f);
    ImGui::Combo("##group_filter", &g_group_filter, group_labels.data(), static_cast<int>(group_labels.size()));

    const float list_top = 273.0f;
    const float list_bottom = height - 82.0f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(left, list_top), ImVec2(left + 485.0f, list_bottom), g.panel, g_theme.corner_rounding);
    draw->AddRect(ImVec2(left, list_top), ImVec2(left + 485.0f, list_bottom), g.line, g_theme.corner_rounding);
    draw->AddRectFilled(ImVec2(left + 505.0f, list_top), ImVec2(width - 35.0f, list_bottom), g.panel, g_theme.corner_rounding);
    draw->AddRect(ImVec2(left + 505.0f, list_top), ImVec2(width - 35.0f, list_bottom), g.line, g_theme.corner_rounding);

    ImGui::SetCursorPos(ImVec2(left + 14.0f, list_top + 12.0f));
    ImGui::BeginChild("##channel_list", ImVec2(457.0f, list_bottom - list_top - 22.0f), false);
    int visible = 0;
    for (std::size_t i = 0; i < g_channels.size(); ++i) {
        const auto& channel = g_channels[i];
        if (g_channel_search[0] && channel.name.find(g_channel_search) == std::string::npos) continue;
        if (g_group_filter > 0 && channel.group_title != groups[static_cast<std::size_t>(g_group_filter)]) continue;
        const std::string label = channel.name + (channel.group_title.empty() ? "" : "  [" + channel.group_title + "]");
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Selectable(label.c_str(), g_selected_channel == static_cast<int>(i),
                              ImGuiSelectableFlags_AllowDoubleClick, ImVec2(0, 38))) {
            g_selected_channel = static_cast<int>(i);
        }
        ImGui::PopID();
        ++visible;
    }
    if (visible == 0) ImGui::TextWrapped(g_channels.empty() ? "No playlist loaded yet." : "No matching channels.");
    ImGui::EndChild();

    ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 24.0f));
    if (g_selected_channel >= 0 && static_cast<std::size_t>(g_selected_channel) < g_channels.size()) {
        const auto& channel = g_channels[static_cast<std::size_t>(g_selected_channel)];
        ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "SELECTED CHANNEL");
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 55.0f));
        ImGui::PushTextWrapPos(width - 65.0f);
        ImGui::Text("%s", channel.name.c_str());
        ImGui::PopTextWrapPos();
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 112.0f));
        ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "GROUP");
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 137.0f));
        ImGui::TextWrapped("%s", channel.group_title.empty() ? "Uncategorized" : channel.group_title.c_str());
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 190.0f));
        ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "NOW / NEXT");
        const auto now_next = iptv360::find_now_next(g_epg, channel.tvg_id,
                                                     static_cast<std::int64_t>(std::time(nullptr)));
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 220.0f));
        ImGui::TextWrapped("NOW: %s", now_next.now ? now_next.now->title.c_str() : "No current programme data");
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_top + 275.0f));
        ImGui::TextWrapped("NEXT: %s", now_next.next ? now_next.next->title.c_str() : "No upcoming programme data");
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_bottom - 88.0f));
        if (ImGui::Button(channel_is_favorite(channel) ? "Remove favorite" : "Add favorite", ImVec2(170, 38)))
            toggle_channel_favorite(channel);
        ImGui::SetCursorPos(ImVec2(left + 530.0f, list_bottom - 42.0f));
        ImGui::TextColored(ImVec4(1.0f, 0.76f, 0.43f, 1.0f), "Playback is not connected yet.");
    } else {
        ImGui::TextWrapped("Select a channel to see its details and XMLTV programme information.");
    }

    ImGui::SetCursorPos(ImVec2(left, height - 55.0f));
    ImGui::TextColored(ImVec4(0.38f, 0.85f, 0.70f, 1.0f), "%s", g_channel_status.c_str());
}

void draw_guide(float width, float height) {
    const float left = kSidebarWidth + 38.0f;
    text_at(left, 113, "TV Guide", g.text, 29.0f);
    text_at(left, 153, "Current and upcoming programmes from your source's XMLTV feed.", g.muted, 12.0f);
    const float top = 198.0f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(left, top), ImVec2(width - 34.0f, height - 30.0f), g.panel, g_theme.corner_rounding);
    draw->AddRect(ImVec2(left, top), ImVec2(width - 34.0f, height - 30.0f), g.line, g_theme.corner_rounding);
    ImGui::SetCursorPos(ImVec2(left + 24.0f, top + 20.0f));
    if (g_epg.programmes.empty()) {
        ImGui::TextWrapped("No guide data loaded. Add an XMLTV URL in Sources, then refresh the playlist in Live TV.");
        return;
    }
    const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
    ImGui::BeginChild("##guide_rows", ImVec2(width - left - 90.0f, height - top - 75.0f), false);
    int rows = 0;
    for (const auto& channel : g_channels) {
        if (channel.tvg_id.empty()) continue;
        const auto pair = iptv360::find_now_next(g_epg, channel.tvg_id, now);
        if (!pair.now && !pair.next) continue;
        ImGui::PushID(rows);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(g.cyan), "%s", channel.name.c_str());
        ImGui::SameLine(320.0f);
        ImGui::Text("NOW  %s", pair.now ? pair.now->title.c_str() : "-");
        ImGui::SameLine(700.0f);
        ImGui::Text("NEXT  %s", pair.next ? pair.next->title.c_str() : "—");
        ImGui::Separator();
        ImGui::PopID();
        if (++rows >= 12) break;
    }
    if (rows == 0) ImGui::TextWrapped("No programme IDs matched the channels in this playlist. Check that the playlist tvg-id values match XMLTV channel IDs.");
    ImGui::EndChild();
}

void draw_favorites(float width, float height, iptv360::MenuAction& active, bool& home_page) {
    const float left = kSidebarWidth + 38.0f;
    text_at(left, 113, "Your favorites", g.text, 29.0f);
    text_at(left, 153, "Saved channels across all your playlist sources.", g.muted, 12.0f);
    const float top = 198.0f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(left, top), ImVec2(width - 34.0f, height - 34.0f), g.panel, g_theme.corner_rounding);
    draw->AddRect(ImVec2(left, top), ImVec2(width - 34.0f, height - 34.0f), g.line, g_theme.corner_rounding);
    ImGui::SetCursorPos(ImVec2(left + 22.0f, top + 20.0f));
    if (g_favorites.empty()) {
        ImGui::TextWrapped("No favorites yet. Open Live TV, select a channel and choose Add favorite.");
        return;
    }
    ImGui::BeginChild("##favorite_list", ImVec2(width - left - 90.0f, height - top - 90.0f), false);
    for (std::size_t i = 0; i < g_favorites.size(); ++i) {
        const auto& favorite = g_favorites[i];
        std::string source_name = "Unknown source";
        for (const auto& profile : g_profiles)
            if (profile.id == favorite.profile_id) { source_name = profile.name; break; }
        ImGui::PushID(static_cast<int>(i));
        const std::string label = favorite.channel_name + "   -   " + source_name;
        if (ImGui::Selectable(label.c_str(), false, 0, ImVec2(0, 44))) {
            g_active_profile_id = favorite.profile_id;
            save_active_profile();
            refresh_active_playlist();
            g_selected_channel = -1;
            for (std::size_t c = 0; c < g_channels.size(); ++c)
                if (g_channels[c].url == favorite.channel_url) {
                    g_selected_channel = static_cast<int>(c);
                    break;
                }
            active = iptv360::MenuAction::LiveTv;
            home_page = false;
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void draw_placeholder(float width, float height, iptv360::MenuAction action) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float left = kSidebarWidth + 38.0f;
    text_at(left, 125, page_title(action), g.text, 30.0f);
    text_at(left, 171, page_subtitle(action), g.muted, 13.0f);
    const float top = 225.0f;
    draw->AddRectFilled(ImVec2(left, top), ImVec2(width - 38.0f, height - 42.0f), g.panel, 18.0f);
    draw->AddRect(ImVec2(left, top), ImVec2(width - 38.0f, height - 42.0f), g.line, 18.0f);
    draw->AddCircleFilled(ImVec2(left + 62, top + 68), 27, IM_COL32(151, 126, 255, 38));
    draw->AddCircle(ImVec2(left + 62, top + 68), 27, IM_COL32(151, 126, 255, 110));
    text_at(left + 105, top + 49, "This section is ready for its next integration step.", g.text, 16.0f);
    text_at(left + 105, top + 82, "The native dashboard renderer is running on the Xbox 360 graphics path.", g.muted, 11.0f);
    text_at(left + 35, top + 145, "Navigation and layout are native. Channel data, guide data and device storage are connected in later milestones.", g.muted, 11.0f);
}

void draw_sources(float width, float height) {
    const float left = kSidebarWidth + 38.0f;
    text_at(left, 113, "Your sources", g.text, 29.0f);
    text_at(left, 153, "Save more than one playlist connection on this console.", g.muted, 12.0f);

    const float panel_top = 198.0f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(left, panel_top), ImVec2(width - 34.0f, height - 30.0f), g.panel, 17.0f);
    draw->AddRect(ImVec2(left, panel_top), ImVec2(width - 34.0f, height - 30.0f), g.line, 17.0f);

    ImGui::SetCursorPos(ImVec2(left + 24.0f, panel_top + 22.0f));
    ImGui::PushItemWidth(570.0f);
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "PROFILE NAME");
    ImGui::SetNextItemWidth(570.0f);
    ImGui::InputText("##profile_name", g_profile_name, sizeof(g_profile_name));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "M3U / M3U8 PLAYLIST URL");
    ImGui::SetNextItemWidth(570.0f);
    ImGui::InputText("##playlist_url", g_playlist_url, sizeof(g_playlist_url));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "XMLTV EPG URL (OPTIONAL)");
    ImGui::SetNextItemWidth(570.0f);
    ImGui::InputText("##epg_url", g_epg_url, sizeof(g_epg_url));

    if (ImGui::Button(g_selected_profile >= 0 ? "Save changes" : "Add source", ImVec2(150, 40))) {
        const std::string name(g_profile_name);
        const std::string url(g_playlist_url);
        if (name.empty() || url.empty()) {
            g_profile_status = "Enter a profile name and playlist URL.";
        } else if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0) {
            g_profile_status = "Playlist URL must start with http:// or https://.";
        } else if (g_selected_profile >= 0 && static_cast<std::size_t>(g_selected_profile) < g_profiles.size()) {
            auto& profile = g_profiles[static_cast<std::size_t>(g_selected_profile)];
            profile.name = name;
            profile.playlist_url = url;
            profile.epg_url = g_epg_url;
            save_profiles();
        } else {
            g_profiles.push_back({make_profile_id(), name, url, g_epg_url});
            g_selected_profile = static_cast<int>(g_profiles.size() - 1);
            save_profiles();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("New / clear", ImVec2(120, 40))) {
        g_selected_profile = -1;
        g_profile_name[0] = 0;
        g_playlist_url[0] = 0;
        g_epg_url[0] = 0;
        g_profile_status = "Enter details for a new source.";
    }
    ImGui::SameLine();
    if (g_selected_profile >= 0 && ImGui::Button("Delete source", ImVec2(130, 40))) {
        const std::string removed_id = g_profiles[static_cast<std::size_t>(g_selected_profile)].id;
        g_profiles.erase(g_profiles.begin() + g_selected_profile);
        g_favorites.erase(std::remove_if(g_favorites.begin(), g_favorites.end(),
            [&removed_id](const iptv360::Favorite& favorite) { return favorite.profile_id == removed_id; }),
            g_favorites.end());
        if (g_active_profile_id == removed_id) {
            g_active_profile_id = g_profiles.empty() ? std::string{} : g_profiles.front().id;
            g_channels.clear();
            g_epg = {};
            save_active_profile();
        }
        save_favorites();
        g_selected_profile = -1;
        g_profile_name[0] = 0;
        g_playlist_url[0] = 0;
        g_epg_url[0] = 0;
        save_profiles();
    }
    ImGui::PopItemWidth();

    ImGui::SetCursorPos(ImVec2(left + 24.0f, panel_top + 250.0f));
    ImGui::TextColored(ImVec4(0.36f, 0.84f, 0.70f, 1.0f), "%s", g_profile_status.c_str());
    ImGui::SetCursorPos(ImVec2(left + 625.0f, panel_top + 22.0f));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "SAVED SOURCES");
    ImGui::SetCursorPos(ImVec2(left + 625.0f, panel_top + 50.0f));
    ImGui::BeginChild("##saved_sources", ImVec2(width - left - 690.0f, height - panel_top - 105.0f), true);
    if (g_profiles.empty()) {
        ImGui::TextWrapped("No saved sources yet. Add a playlist URL on the left.");
    } else {
        for (std::size_t i = 0; i < g_profiles.size(); ++i) {
            const auto& profile = g_profiles[i];
            ImGui::PushID(static_cast<int>(i));
            if (ImGui::Selectable(profile.name.c_str(), g_selected_profile == static_cast<int>(i),
                                  ImGuiSelectableFlags_AllowDoubleClick, ImVec2(0, 42))) {
                g_selected_profile = static_cast<int>(i);
                copy_to_field(g_profile_name, sizeof(g_profile_name), profile.name);
                copy_to_field(g_playlist_url, sizeof(g_playlist_url), profile.playlist_url);
                copy_to_field(g_epg_url, sizeof(g_epg_url), profile.epg_url);
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::SetCursorPos(ImVec2(left + 625.0f, height - 66.0f));
    ImGui::TextWrapped("Profiles save locally. Playlist downloading and playback are not connected in this build yet.");
}

void apply_widget_colors() {
    ImGuiStyle& style = ImGui::GetStyle();
    const ImVec4 bg = ImGui::ColorConvertU32ToFloat4(g.background);
    const ImVec4 side = ImGui::ColorConvertU32ToFloat4(g.sidebar);
    const ImVec4 panel = ImGui::ColorConvertU32ToFloat4(g.panel);
    const ImVec4 line = ImGui::ColorConvertU32ToFloat4(g.line);
    ImVec4 accent = ImGui::ColorConvertU32ToFloat4(g.purple);
    ImVec4 accent_soft = accent;
    accent_soft.w = 0.30f;
    ImVec4 accent_active = accent;
    accent_active.w = 0.58f;
    ImVec4 hover = ImGui::ColorConvertU32ToFloat4(g.cyan);
    hover.w = 0.28f;

    style.Colors[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(g.text);
    style.Colors[ImGuiCol_TextDisabled] = ImGui::ColorConvertU32ToFloat4(g.muted);
    style.Colors[ImGuiCol_WindowBg] = bg;
    style.Colors[ImGuiCol_ChildBg] = panel;
    style.Colors[ImGuiCol_PopupBg] = panel;
    style.Colors[ImGuiCol_Border] = line;
    style.Colors[ImGuiCol_FrameBg] = side;
    style.Colors[ImGuiCol_FrameBgHovered] = accent_soft;
    style.Colors[ImGuiCol_FrameBgActive] = accent_active;
    style.Colors[ImGuiCol_TitleBg] = side;
    style.Colors[ImGuiCol_TitleBgActive] = side;
    style.Colors[ImGuiCol_MenuBarBg] = side;
    style.Colors[ImGuiCol_ScrollbarBg] = side;
    style.Colors[ImGuiCol_ScrollbarGrab] = line;
    style.Colors[ImGuiCol_ScrollbarGrabHovered] = accent_soft;
    style.Colors[ImGuiCol_ScrollbarGrabActive] = accent_active;
    style.Colors[ImGuiCol_CheckMark] = accent;
    style.Colors[ImGuiCol_SliderGrab] = accent;
    style.Colors[ImGuiCol_SliderGrabActive] = hover;
    style.Colors[ImGuiCol_Button] = panel;
    style.Colors[ImGuiCol_ButtonHovered] = accent_soft;
    style.Colors[ImGuiCol_ButtonActive] = accent_active;
    style.Colors[ImGuiCol_Header] = accent_soft;
    style.Colors[ImGuiCol_HeaderHovered] = accent_active;
    style.Colors[ImGuiCol_HeaderActive] = accent_active;
    style.Colors[ImGuiCol_Separator] = line;
    style.Colors[ImGuiCol_SeparatorHovered] = accent;
    style.Colors[ImGuiCol_SeparatorActive] = hover;
    style.Colors[ImGuiCol_ResizeGrip] = accent_soft;
    style.Colors[ImGuiCol_ResizeGripHovered] = accent;
    style.Colors[ImGuiCol_ResizeGripActive] = accent_active;
    style.Colors[ImGuiCol_Tab] = side;
    style.Colors[ImGuiCol_TabHovered] = accent_soft;
    style.Colors[ImGuiCol_TabSelected] = panel;
    style.Colors[ImGuiCol_TextSelectedBg] = accent_soft;
    style.Colors[ImGuiCol_NavHighlight] = accent;
    style.Colors[ImGuiCol_NavWindowingHighlight] = hover;
}

void draw_settings(float width, float height) {
    const float left = kSidebarWidth + 38.0f;
    text_at(left, 113, "Personalize IPTV-360", g.text, 29.0f);
    text_at(left, 153, "Change the look and feel. Your choices are saved locally.", g.muted, 12.0f);
    const float top = 198.0f;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(left, top), ImVec2(width - 34.0f, height - 30.0f), g.panel, g_theme.corner_rounding);
    draw->AddRect(ImVec2(left, top), ImVec2(width - 34.0f, height - 30.0f), g.line, g_theme.corner_rounding);

    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 25.0f));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "COLOR SCHEME");
    const char* presets[] = {"Midnight", "Ocean", "AMOLED black", "Light", "Sunset", "Custom"};
    int selected = static_cast<int>(g_theme.preset);
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::Combo("##theme_preset", &selected, presets, IM_ARRAYSIZE(presets))) {
        g_theme.preset = static_cast<iptv360::ThemePreset>(selected);
        apply_palette();
        const ImVec4 accent = ImGui::ColorConvertU32ToFloat4(g.purple);
        g_custom_accent[0] = accent.x;
        g_custom_accent[1] = accent.y;
        g_custom_accent[2] = accent.z;
        g_theme.accent_r = static_cast<std::uint8_t>(accent.x * 255.0f);
        g_theme.accent_g = static_cast<std::uint8_t>(accent.y * 255.0f);
        g_theme.accent_b = static_cast<std::uint8_t>(accent.z * 255.0f);
    }
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.60f, 0.66f, 0.76f, 1.0f), "Choose a complete preset");
    // Snapshot the selected preset's surfaces before the custom color widgets
    // modify their arrays, so switching from Ocean/Light/etc. preserves them.
    capture_theme_surfaces();

    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 112.0f));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "CUSTOM ACCENT COLOR");
    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 139.0f));
    if (ImGui::ColorEdit3("Accent", g_custom_accent,
                          ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_PickerHueWheel)) {
        g_theme.preset = iptv360::ThemePreset::Custom;
        g_theme.accent_r = static_cast<std::uint8_t>(g_custom_accent[0] * 255.0f);
        g_theme.accent_g = static_cast<std::uint8_t>(g_custom_accent[1] * 255.0f);
        g_theme.accent_b = static_cast<std::uint8_t>(g_custom_accent[2] * 255.0f);
        apply_palette();
        g.purple = rgb(static_cast<unsigned>(g_custom_accent[0] * 255.0f),
                       static_cast<unsigned>(g_custom_accent[1] * 255.0f),
                       static_cast<unsigned>(g_custom_accent[2] * 255.0f));
    }

    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 180.0f));
    if (ImGui::ColorEdit3("Background", g_custom_background, ImGuiColorEditFlags_NoInputs)) {
        g_theme.preset = iptv360::ThemePreset::Custom;
        g_theme.background_r = static_cast<std::uint8_t>(g_custom_background[0] * 255.0f);
        g_theme.background_g = static_cast<std::uint8_t>(g_custom_background[1] * 255.0f);
        g_theme.background_b = static_cast<std::uint8_t>(g_custom_background[2] * 255.0f);
        apply_palette();
    }
    ImGui::SameLine(270.0f);
    if (ImGui::ColorEdit3("Sidebar", g_custom_sidebar, ImGuiColorEditFlags_NoInputs)) {
        g_theme.preset = iptv360::ThemePreset::Custom;
        g_theme.sidebar_r = static_cast<std::uint8_t>(g_custom_sidebar[0] * 255.0f);
        g_theme.sidebar_g = static_cast<std::uint8_t>(g_custom_sidebar[1] * 255.0f);
        g_theme.sidebar_b = static_cast<std::uint8_t>(g_custom_sidebar[2] * 255.0f);
        apply_palette();
    }
    ImGui::SameLine(500.0f);
    if (ImGui::ColorEdit3("Panels", g_custom_panel, ImGuiColorEditFlags_NoInputs)) {
        g_theme.preset = iptv360::ThemePreset::Custom;
        g_theme.panel_r = static_cast<std::uint8_t>(g_custom_panel[0] * 255.0f);
        g_theme.panel_g = static_cast<std::uint8_t>(g_custom_panel[1] * 255.0f);
        g_theme.panel_b = static_cast<std::uint8_t>(g_custom_panel[2] * 255.0f);
        apply_palette();
    }

    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 238.0f));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "INTERFACE STYLE");
    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 266.0f));
    ImGui::SetNextItemWidth(330.0f);
    ImGui::SliderFloat("Corner rounding", &g_theme.corner_rounding, 0.0f, 30.0f, "%.0f px");
    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 310.0f));
    ImGui::SetNextItemWidth(330.0f);
    ImGui::SliderFloat("Interface scale", &g_theme.interface_scale, 0.75f, 1.25f, "%.2fx");
    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 354.0f));
    ImGui::Checkbox("Compact spacing", &g_theme.compact_sidebar);

    // Stream quality controls. Automatic mode is persisted now; the adaptive
    // controller consumes measured throughput/decode/buffer metrics once a
    // real media backend is connected.
    ImGui::SetCursorPos(ImVec2(left + 470.0f, top + 238.0f));
    ImGui::TextColored(ImVec4(0.58f, 0.66f, 0.82f, 1.0f), "VIDEO QUALITY");
    ImGui::SetCursorPos(ImVec2(left + 470.0f, top + 270.0f));
    const char* quality_modes[] = {"Automatic", "Manual"};
    int quality_mode = static_cast<int>(g_video_quality.mode);
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::Combo("Mode", &quality_mode, quality_modes, IM_ARRAYSIZE(quality_modes)))
        g_video_quality.mode = static_cast<iptv360::VideoQualityMode>(quality_mode);

    ImGui::SetCursorPos(ImVec2(left + 470.0f, top + 315.0f));
    const char* resolutions[] = {"240p", "360p", "480p", "576p", "720p", "1080p"};
    const iptv360::VideoResolution resolution_values[] = {
        iptv360::VideoResolution::R240, iptv360::VideoResolution::R360,
        iptv360::VideoResolution::R480, iptv360::VideoResolution::R576,
        iptv360::VideoResolution::R720, iptv360::VideoResolution::R1080
    };
    int resolution_index = 4;
    for (int i = 0; i < IM_ARRAYSIZE(resolution_values); ++i)
        if (resolution_values[i] == g_video_quality.manual_resolution) resolution_index = i;
    ImGui::BeginDisabled(g_video_quality.mode == iptv360::VideoQualityMode::Automatic);
    ImGui::SetNextItemWidth(220.0f);
    if (ImGui::Combo("Maximum resolution", &resolution_index, resolutions, IM_ARRAYSIZE(resolutions)))
        g_video_quality.manual_resolution = resolution_values[resolution_index];
    ImGui::EndDisabled();
    ImGui::SetCursorPos(ImVec2(left + 470.0f, top + 360.0f));
    ImGui::PushTextWrapPos(width - 55.0f);
    ImGui::TextWrapped(g_video_quality.mode == iptv360::VideoQualityMode::Automatic
        ? "Automatic: planned to lower quality when bandwidth, buffering or decoding struggles, and raise it after sustained headroom."
        : "Manual: request a fixed maximum stream resolution.");
    ImGui::PopTextWrapPos();
    ImGui::SetCursorPos(ImVec2(left + 470.0f, top + 405.0f));
    if (ImGui::Button("Save video quality", ImVec2(190, 42))) save_video_quality();
    ImGui::SetCursorPos(ImVec2(left + 470.0f, top + 452.0f));
    ImGui::TextColored(ImVec4(0.38f, 0.85f, 0.70f, 1.0f), "%s", g_video_quality_status.c_str());

    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 405.0f));
    if (ImGui::Button("Save appearance", ImVec2(180, 42))) save_theme();
    ImGui::SameLine();
    if (ImGui::Button("Reset appearance", ImVec2(170, 42))) {
        g_theme = iptv360::ThemeSettings{};
        g_custom_accent[0] = 151.0f / 255.0f;
        g_custom_accent[1] = 126.0f / 255.0f;
        g_custom_accent[2] = 1.0f;
        g_custom_background[0] = 9.0f / 255.0f; g_custom_background[1] = 14.0f / 255.0f; g_custom_background[2] = 26.0f / 255.0f;
        g_custom_sidebar[0] = 12.0f / 255.0f; g_custom_sidebar[1] = 19.0f / 255.0f; g_custom_sidebar[2] = 34.0f / 255.0f;
        g_custom_panel[0] = 20.0f / 255.0f; g_custom_panel[1] = 29.0f / 255.0f; g_custom_panel[2] = 48.0f / 255.0f;
        apply_palette();
        g_theme_status = "Defaults restored. Press Save appearance to keep them.";
    }
    ImGui::SetCursorPos(ImVec2(left + 28.0f, top + 452.0f));
    ImGui::TextColored(ImVec4(0.38f, 0.85f, 0.70f, 1.0f), "%s", g_theme_status.c_str());

    // Refresh style values live as the user changes appearance controls.
    ImGui::GetIO().FontGlobalScale = g_theme.interface_scale;
    ImGuiStyle& style = ImGui::GetStyle();
    style.FrameRounding = g_theme.corner_rounding;
    style.ChildRounding = g_theme.corner_rounding;
    style.PopupRounding = g_theme.corner_rounding;
    style.ScrollbarRounding = g_theme.corner_rounding;
    style.GrabRounding = g_theme.corner_rounding;
    style.FramePadding = ImVec2(14, g_theme.compact_sidebar ? 7.0f : 10.0f);
    style.ItemSpacing = ImVec2(8, g_theme.compact_sidebar ? 5.0f : 8.0f);
    apply_widget_colors();
}

void apply_style() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = 20.0f;
    style.WindowPadding = ImVec2(0, 0);
    style.FramePadding = ImVec2(14, g_theme.compact_sidebar ? 7.0f : 10.0f);
    style.ItemSpacing = ImVec2(8, g_theme.compact_sidebar ? 5.0f : 8.0f);
    style.WindowRounding = 0.0f;
    style.FrameRounding = g_theme.corner_rounding;
    style.ChildRounding = g_theme.corner_rounding;
    style.PopupRounding = g_theme.corner_rounding;
    style.ScrollbarRounding = g_theme.corner_rounding;
    style.GrabRounding = g_theme.corner_rounding;
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;
    style.ScaleAllSizes(g_theme.interface_scale);
    apply_widget_colors();
    style.Colors[ImGuiCol_NavWindowingDimBg] = IM_COL32(0, 0, 0, 100);
}
} // namespace

int main() {
    xsdk_log_write("IPTV-360: starting native dashboard");
    const NTSTATUS splash = xsdk_splash_show(1200);
    if (!NT_SUCCESS(splash))
        xsdk_log_write("IPTV-360: splash failed: 0x%08X", static_cast<unsigned>(splash));

    NTSTATUS status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("IPTV-360: xsdk_gpu_open failed: 0x%08X", static_cast<unsigned>(status));
        return 1;
    }

    uint32_t width = 0;
    uint32_t height = 0;
    status = xsdk_present_open(XSDK_DISPLAY_720P, kBuffers, kSwapInterval, &width, &height);
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("IPTV-360: xsdk_present_open failed: 0x%08X", static_cast<unsigned>(status));
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;
    // Use ImGui's compiled-in default font. The XEX is self-contained:
    // no TTF, font folder, or companion asset needs to be copied to the console.
    xsdk_log_write("IPTV-360: using embedded ImGui default font");
    load_theme();
    load_video_quality();
    io.FontGlobalScale = g_theme.interface_scale;
    apply_style();

    if (!ImGui_ImplXsdk_Init()) {
        xsdk_log_write("IPTV-360: ImGui_ImplXsdk_Init failed");
        ImGui::DestroyContext();
        xsdk_present_close();
        xsdk_gpu_close();
        return 1;
    }

    load_profiles();
    load_active_profile();
    load_favorites();
    iptv360::MainMenu menu;
    iptv360::MenuAction active = iptv360::MenuAction::LiveTv;
    bool home_page = true;
    bool running = true;
    while (running) {
        INPUT_STATE input = {};
        if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS) {
            if (input.gamepad.buttons & INPUT_GAMEPAD_BACK) {
                running = false;
            } else {
                ImGui_ImplXsdk_ProcessGamepad(&input.gamepad);
                if (input.gamepad.buttons & INPUT_GAMEPAD_B) {
                    active = iptv360::MenuAction::LiveTv;
                    home_page = true;
                }
            }
        }

        ImGui_ImplXsdk_NewFrame(width, height);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(static_cast<float>(width), static_cast<float>(height)));
        ImGui::Begin("IPTV-360 Dashboard", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(static_cast<float>(width), static_cast<float>(height)),
                                      g.background, IM_COL32(13, 22, 39, 255),
                                      IM_COL32(10, 20, 34, 255), g.background);
        draw_sidebar(menu, active, home_page, static_cast<float>(height));
        draw_topbar(static_cast<float>(width));
        if (home_page) {
            draw_home(static_cast<float>(width), static_cast<float>(height), active, home_page);
        } else if (active == iptv360::MenuAction::Servers) {
            draw_sources(static_cast<float>(width), static_cast<float>(height));
        } else if (active == iptv360::MenuAction::LiveTv) {
            draw_live_tv(static_cast<float>(width), static_cast<float>(height));
        } else if (active == iptv360::MenuAction::Guide) {
            draw_guide(static_cast<float>(width), static_cast<float>(height));
        } else if (active == iptv360::MenuAction::Favorites) {
            draw_favorites(static_cast<float>(width), static_cast<float>(height), active, home_page);
        } else if (active == iptv360::MenuAction::Settings) {
            draw_settings(static_cast<float>(width), static_cast<float>(height));
        } else {
            draw_placeholder(static_cast<float>(width), static_cast<float>(height), active);
        }
        ImGui::End();
        ImGui::Render();
        if (active == iptv360::MenuAction::Exit) running = false;

        uint32_t address = 0;
        status = xsdk_present_begin(&address, kBeginTimeoutMs);
        if (!NT_SUCCESS(status)) {
            xsdk_log_write("IPTV-360: xsdk_present_begin failed: 0x%08X", static_cast<unsigned>(status));
            break;
        }
        xsdk_gpu_set_target(width, height);
        ImGui_ImplXsdk_RenderDrawData(ImGui::GetDrawData());
        xsdk_gpu_resolve(address, width, height, kClearColor);
        xsdk_present_end();
    }

    ImGui_ImplXsdk_Shutdown();
    ImGui::DestroyContext();
    xsdk_present_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status))
        xsdk_log_write("IPTV-360: xsdk_gpu_close failed: 0x%08X", static_cast<unsigned>(status));
    xsdk_log_write("IPTV-360: dashboard closed");
    return 0;
}
