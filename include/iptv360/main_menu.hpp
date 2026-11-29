#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace iptv360 {

enum class MenuAction {
    LiveTv,
    Guide,
    Servers,
    Favorites,
    Settings,
    Exit
};

struct MenuItem {
    MenuAction action;
    std::string label;
    std::string description;
};

enum class MenuInput {
    Up,
    Down,
    Confirm,
    Back
};

class MainMenu {
public:
    MainMenu();
    void handle(MenuInput input);
    std::size_t selected_index() const { return selected_; }
    const MenuItem& selected_item() const { return items_[selected_]; }
    MenuAction activate() const { return selected_item().action; }
    const std::vector<MenuItem>& items() const { return items_; }

private:
    std::vector<MenuItem> items_;
    std::size_t selected_ = 0;
};

} // namespace iptv360
