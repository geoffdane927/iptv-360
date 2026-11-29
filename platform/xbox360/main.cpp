#include "imgui.h"
#include "imgui_impl_xsdk.h"

#include "iptv360/main_menu.hpp"
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"

#include <cstdint>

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
                   bool selected, ImU32 accent = IM_COL32(151, 126, 255, 255)) {
    ImGui::SetCursorPos(pos);
    ImGui::PushStyleColor(ImGuiCol_Button, selected ? IM_COL32(105, 87, 205, 105) : IM_COL32(255, 255, 255, 0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(255, 255, 255, 18));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(151, 126, 255, 45));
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
    text_at(left + 30, hero_y + 104, "at home.", IM_COL32(178, 163, 255, 255), 36.0f);
    text_at(left + 30, hero_y + 155, "Your channels, your collection, your screen.", g.muted, 13.0f);

    ImGui::SetCursorPos(ImVec2(left + 30, hero_y + 194));
    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(127, 105, 231, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(148, 128, 248, 255));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(101, 85, 207, 255));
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

void apply_style() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.FontSizeBase = 20.0f;
    style.WindowPadding = ImVec2(0, 0);
    style.FramePadding = ImVec2(14, 10);
    style.ItemSpacing = ImVec2(8, 8);
    style.WindowRounding = 0.0f;
    style.FrameRounding = 11.0f;
    style.ChildRounding = 15.0f;
    style.PopupRounding = 12.0f;
    style.ScrollbarRounding = 10.0f;
    style.GrabRounding = 10.0f;
    style.WindowBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;
    style.Colors[ImGuiCol_Text] = g.text;
    style.Colors[ImGuiCol_WindowBg] = g.background;
    style.Colors[ImGuiCol_Border] = g.line;
    style.Colors[ImGuiCol_NavHighlight] = g.purple;
    style.Colors[ImGuiCol_NavWindowingHighlight] = g.cyan;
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
    // A real TrueType face is shipped beside the XEX; ImGui rasterizes it into
    // an anti-aliased atlas. Fall back to its built-in face if the asset is absent.
    ImFont* dashboard_font = io.Fonts->AddFontFromFileTTF("game:\\Roboto-Medium.ttf", 21.0f);
    if (dashboard_font != nullptr) {
        io.FontDefault = dashboard_font;
        xsdk_log_write("IPTV-360: loaded Roboto UI font");
    } else {
        xsdk_log_write("IPTV-360: Roboto font missing; using ImGui fallback font");
    }
    apply_style();

    if (!ImGui_ImplXsdk_Init()) {
        xsdk_log_write("IPTV-360: ImGui_ImplXsdk_Init failed");
        ImGui::DestroyContext();
        xsdk_present_close();
        xsdk_gpu_close();
        return 1;
    }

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
        if (home_page)
            draw_home(static_cast<float>(width), static_cast<float>(height), active, home_page);
        else
            draw_placeholder(static_cast<float>(width), static_cast<float>(height), active);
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
