#include "iptv360/main_menu.hpp"

namespace iptv360 {

MainMenu::MainMenu()
    : items_{
        {MenuAction::LiveTv, "Live TV", "Browse channels and start watching."},
        {MenuAction::Guide, "TV Guide", "See what is on now and what is coming next."},
        {MenuAction::Servers, "Server Manager", "Add, edit, refresh, and switch IPTV servers."},
        {MenuAction::Favorites, "Favorites", "Quickly open your favorite channels."},
        {MenuAction::Settings, "Settings", "Playback, display, and application settings."},
        {MenuAction::Exit, "Exit", "Close IPTV-360."}
    } {}

void MainMenu::handle(MenuInput input) {
    if (items_.empty()) return;
    if (input == MenuInput::Up) {
        selected_ = selected_ == 0 ? items_.size() - 1 : selected_ - 1;
    } else if (input == MenuInput::Down) {
        selected_ = (selected_ + 1) % items_.size();
    } else if (input == MenuInput::Back) {
        selected_ = 0;
    }
}

} // namespace iptv360
