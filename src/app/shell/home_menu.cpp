#include "app/shell/home_menu.hpp"

#include <nanovg.h>

#include <cmath>
#include <utility>

#include "ui/draw.hpp"
#include "ui/i18n.hpp"
#include "ui/theme.hpp"

namespace playtube::app {

namespace {

constexpr float kTileHeight = 128;
constexpr float kTileIcon = 44;
constexpr float kTileStroke = 3;

}  // namespace

HomeTile::HomeTile(Tab target, ui::Icon icon, std::string text, std::function<void()> onPress)
    : ui::Box(ui::Axis::Column), target_(target), icon_(icon) {
    name = "home tile";
    focusable = true;
    drawsOwnFocus = true;
    width = ui::SizeSpec::fill();  // the tiles share the line
    height = ui::SizeSpec::fixed(kTileHeight);
    padding = {ui::theme().spacingS, ui::theme().spacingS, ui::theme().spacingS, ui::theme().spacingS};
    cornerRadius = ui::theme().radius;
    align = ui::Align::Center;
    crossAlign = ui::CrossAlign::Center;
    gap = ui::theme().spacingS;
    iconSpace_ = add<ui::View>();  // where the icon is drawn
    iconSpace_->width = ui::SizeSpec::fixed(kTileIcon);
    iconSpace_->height = ui::SizeSpec::fixed(kTileIcon);
    label_ = add<ui::Label>(std::move(text), ui::FontStyle{ui::theme().fontBody, ui::FontWeight::SemiBold});
    label_->width = ui::SizeSpec::fill();
    label_->align = ui::TextAlign::Center;
    refresh();
    bind(platform::Action::Confirm, ui::tr("ui.select"), [onPress = std::move(onPress)] {
        if (onPress) {
            onPress();
        }
        return true;
    });
}

void HomeTile::onFocusChanged(bool focused) {
    focused_ = focused;
    refresh();
}

void HomeTile::onThemeChanged() {
    refresh();
    ui::Box::onThemeChanged();
}

void HomeTile::refresh() {
    background = focused_ ? ui::theme().controlFocused : ui::theme().surfaceRaised;
    label_->color = focused_ ? ui::theme().onAccent : ui::theme().text;
    markDirty();
}

void HomeTile::draw(NVGcontext* vg) const {
    ui::Box::draw(vg);
    nvgSave(vg);
    nvgTranslate(vg, std::roundf(iconSpace_->frame.x), std::roundf(iconSpace_->frame.y));
    // in the accent colour (Settings > Display), so the menu takes the look chosen there
    ui::drawIconShape(vg, icon_, kTileIcon, kTileStroke, focused_ ? ui::theme().onAccent : ui::theme().accent);
    nvgRestore(vg);
    if (badge && badge()) {
        nvgBeginPath(vg);
        nvgCircle(vg, frame.width - 16, 16, 7);
        nvgFillColor(vg, ui::nvgColor(focused_ ? ui::theme().onAccent : ui::theme().accent));
        nvgFill(vg);
    }
}

std::unique_ptr<ui::View> makeHomeMenu(AppSession& session) {
    auto menu = std::make_unique<ui::Box>(ui::Axis::Row);
    menu->name = "home menu";
    menu->width = ui::SizeSpec::fill();
    menu->gap = ui::theme().spacingM;
    menu->rememberFocus = true;  // entered as a whole: the tile last used, else the first
    struct Entry {
        Tab tab;
        ui::Icon icon;
        const char* key;  // the navigation bar's own names, already in every language
    };
    const Entry entries[] = {{Tab::Search, ui::Icon::Search, "shell.tab.search"},
                             {Tab::Subscriptions, ui::Icon::Bell, "shell.tab.subscriptions"},
                             {Tab::Library, ui::Icon::Grid, "shell.tab.library"},
                             {Tab::Downloads, ui::Icon::Download, "shell.tab.downloads"},
                             {Tab::Settings, ui::Icon::Settings, "shell.tab.settings"}};
    AppSession* shared = &session;
    for (const Entry& entry : entries) {
        const Tab tab = entry.tab;
        auto* tile = menu->add<HomeTile>(tab, entry.icon, ui::tr(entry.key), [shared, tab] { openTab(*shared, tab); });
        if (tab == Tab::Subscriptions) {
            tile->badge = [shared] { return shared->news().subscriptionsHaveNew(); };
        } else if (tab == Tab::Settings) {
            tile->badge = [shared] { return shared->update.has_value(); };
        }
    }
    return menu;
}

}  // namespace playtube::app
