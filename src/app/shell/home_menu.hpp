#pragma once

#include <functional>
#include <memory>
#include <string>

#include "app/shell/nav_bar.hpp"
#include "app/shell/session.hpp"
#include "ui/box.hpp"
#include "ui/icon_button.hpp"
#include "ui/label.hpp"

namespace playtube::app {

// Playtube X: one tile of the menu at the top of Home, an icon over the section's name. ✕ opens the section.
class HomeTile : public ui::Box {
public:
    HomeTile(Tab target, ui::Icon icon, std::string text, std::function<void()> onPress);
    Tab target() const { return target_; }
    // a dot of the accent at the top right while it answers true (new subscriptions, an update is available)
    std::function<bool()> badge;
    void onFocusChanged(bool focused) override;
    void onThemeChanged() override;
    void draw(NVGcontext* vg) const override;

private:
    void refresh();
    Tab target_;
    ui::Icon icon_;
    bool focused_ = false;
    ui::View* iconSpace_;
    ui::Label* label_;
};

// The labelled menu at the top of Home: every other section of the navigation bar, Settings (a gear there) included.
std::unique_ptr<ui::View> makeHomeMenu(AppSession& session);

}  // namespace playtube::app
