#pragma once

#include <functional>
#include <string>
#include <vector>

#include "app/shell/session.hpp"
#include "ui/box.hpp"
#include "ui/icon_button.hpp"
#include "ui/label.hpp"

namespace playtube::app {

enum class Tab { Home, Search, Shorts, Music, Subscriptions, Library, Downloads, Settings };

// The sidebar's width: a tab screen's content starts at its right.
constexpr float kSidebarWidth = 320;

// An entry of the sidebar, an icon then the section's name: focused, it fills with the focus colour; the screen
// shown is marked with a bar of the accent.
class NavTab : public ui::Box {
public:
    NavTab(ui::Icon icon, std::string text, bool current, std::function<void()> onPress);
    // a dot of the accent at the right while it answers true (new subscriptions, an update is available)
    std::function<bool()> badge;
    void onFocusChanged(bool focused) override;
    void onThemeChanged() override;
    void draw(NVGcontext* vg) const override;

private:
    void refresh();
    ui::Icon icon_;
    bool current_;
    bool focused_ = false;
    ui::View* iconSpace_;
    ui::Label* label_;
};

// "Reload", on the tabs that keep their first page: ✕ loads the tab again at once.
class ReloadButton : public NavTab {
public:
    explicit ReloadButton(std::function<void()> onPress);
};

class ClockLabel;

// The fixed left sidebar of the tab screens: the logo, the sections (Home, Search, Shorts, Music, Subscriptions,
// Library, Downloads), then at the bottom Reload (on the tabs that keep their pages), Settings, the account and
// the clock. ✕ on an entry replaces the screen stack with that tab's screen. ↑ / ↓ go through the entries,
// → goes back to the content (`content`: the screen's view beside the sidebar).
class NavBar : public ui::Box {
public:
    NavBar(AppSession& session, Tab current, ui::View* content = nullptr);
    Tab tab() const { return tab_; }
    ui::View* currentTab() const { return current_; }
    // coming into the sidebar from the content, the focus lands on the current tab
    ui::View* focusEntry() override { return current_ != nullptr ? current_ : ui::Box::focusEntry(); }
    ui::View* navigate(ui::View* from, ui::Direction direction) override;

private:
    Tab tab_;
    ui::View* current_ = nullptr;
    ui::View* content_;
    std::vector<ui::View*> stops_;  // the focusable entries, top to bottom
};

// The sections the sidebar shows, in order (no Shorts when they are hidden in the settings): L1 / R1 go through them.
std::vector<Tab> shownTabs(const AppSession& session);

// Puts the sidebar on a tab screen, at the left of `content` (a child of the screen, which fills it), and binds
// L1 / R1. The sidebar is returned.
NavBar* addSidebar(ui::View& screen, ui::View& content, AppSession& session, Tab current);

// The header's date and time ("Vendredi 16 · 21:45"); every one shown is set again when the minute changes.
class ClockLabel : public ui::Label {
public:
    explicit ClockLabel(const AppSession& session);
    ~ClockLabel() override;
    void refresh();
    void setShowsDate(bool shows);  // false: the time alone ("21:45")
    // As wide as its text with the widest digits in the time: the bar's room does not change with the minute.
    ui::Size measure(ui::Size available, ui::TextMetrics& metrics) override;
    // once per frame from the app's loop: when the minute changed, every clock shown takes the new time
    static void tick(const AppSession& session);

private:
    const AppSession& session_;
    bool showsDate_ = true;
};

// The tab's screen replaces the whole stack.
void openTab(AppSession& session, Tab tab);

// L1 / R1 on a tab screen: the previous / the next tab, from anywhere on it (no further at the ends). Bound on the
// screen itself, so a view of it that has its own L1 / R1 keeps them.
void bindTabKeys(ui::View& screen, AppSession& session, Tab current);

}  // namespace playtube::app
