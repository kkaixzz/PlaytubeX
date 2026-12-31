#include "app/shell/nav_bar.hpp"

#include <nanovg.h>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "app/shell/chrome.hpp"
#include "app/shell/clock.hpp"
#include "app/shell/screen.hpp"
#include "app/shell/screens.hpp"
#include "core/utf.hpp"
#include "ui/application.hpp"
#include "ui/draw.hpp"
#include "ui/icon_button.hpp"
#include "ui/i18n.hpp"
#include "ui/theme.hpp"

namespace playtube::app {

namespace {

constexpr float kEntryHeight = 58;
constexpr float kEntryIcon = 30;
constexpr float kMarker = 5;              // the bar at the left of the current tab
constexpr float kSidebarBottom = 112;     // above the button hints

}  // namespace

NavTab::NavTab(ui::Icon icon, std::string text, bool current, std::function<void()> onPress)
    : ui::Box(ui::Axis::Row), icon_(icon), current_(current) {
    focusable = true;
    drawsOwnFocus = true;
    width = ui::SizeSpec::fill();
    height = ui::SizeSpec::fixed(kEntryHeight);
    padding = {0, ui::theme().spacingM, 0, ui::theme().spacingS};  // room for the longest names
    gap = ui::theme().spacingM;
    cornerRadius = ui::theme().radius;
    crossAlign = ui::CrossAlign::Center;
    iconSpace_ = add<ui::View>();  // where the icon is drawn
    iconSpace_->width = ui::SizeSpec::fixed(kEntryIcon);
    iconSpace_->height = ui::SizeSpec::fixed(kEntryIcon);
    label_ = add<ui::Label>(std::move(text), ui::FontStyle{ui::theme().fontBody, ui::FontWeight::SemiBold});
    label_->width = ui::SizeSpec::fill();
    label_->maxLines = 1;
    bind(platform::Action::Confirm, ui::tr("ui.select"), [onPress = std::move(onPress)] {
        if (onPress) {
            onPress();
        }
        return true;
    });
    refresh();
}

void NavTab::onFocusChanged(bool focused) {
    focused_ = focused;
    refresh();
}

void NavTab::onThemeChanged() {
    refresh();
    ui::Box::onThemeChanged();
}

void NavTab::refresh() {
    background = focused_   ? ui::theme().controlFocused
                 : current_ ? ui::theme().surfaceFocused
                            : ui::Color{0, 0, 0, 0};
    label_->color = focused_ ? ui::theme().onAccent : current_ ? ui::theme().text : ui::theme().textSecondary;
    label_->markDirty();
}

void NavTab::draw(NVGcontext* vg) const {
    ui::Box::draw(vg);
    const ui::Theme& t = ui::theme();
    nvgSave(vg);
    nvgTranslate(vg, std::roundf(iconSpace_->frame.x), std::roundf(iconSpace_->frame.y));
    ui::drawIconShape(vg, icon_, kEntryIcon, 2.5f, focused_ ? t.onAccent : current_ ? t.text : t.textSecondary,
                      background);
    nvgRestore(vg);
    if (current_ && !focused_) {
        nvgBeginPath(vg);
        nvgRoundedRect(vg, 0, 12, kMarker, frame.height - 24, kMarker / 2);
        nvgFillColor(vg, ui::nvgColor(t.accent));
        nvgFill(vg);
    }
    if (badge && badge()) {
        nvgBeginPath(vg);
        nvgCircle(vg, frame.width - 16, frame.height / 2, 6);
        nvgFillColor(vg, ui::nvgColor(focused_ ? t.onAccent : t.accent));
        nvgFill(vg);
    }
}

ReloadButton::ReloadButton(std::function<void()> onPress)
    : NavTab(ui::Icon::Restart, ui::tr("shell.reload"), false, std::move(onPress)) {
    name = "reload";
}

std::vector<Tab> shownTabs(const AppSession& session) {
    std::vector<Tab> tabs = {Tab::Home, Tab::Search};
    if (session.settings().shorts) {
        tabs.push_back(Tab::Shorts);
    }
    for (const Tab tab : {Tab::Music, Tab::Subscriptions, Tab::Library, Tab::Downloads, Tab::Settings}) {
        tabs.push_back(tab);
    }
    return tabs;
}

namespace {

std::pair<ui::Icon, const char*> entryOf(Tab tab) {
    switch (tab) {
    case Tab::Home:
        return {ui::Icon::Home, "shell.tab.home"};
    case Tab::Search:
        return {ui::Icon::Search, "shell.tab.search"};
    case Tab::Shorts:
        return {ui::Icon::Shorts, "video.short"};
    case Tab::Music:
        return {ui::Icon::Music, "home.topic.music"};
    case Tab::Subscriptions:
        return {ui::Icon::Subscriptions, "shell.tab.subscriptions"};
    case Tab::Library:
        return {ui::Icon::Library, "shell.tab.library"};
    case Tab::Downloads:
        return {ui::Icon::Download, "shell.tab.downloads"};
    case Tab::Settings:
        break;
    }
    return {ui::Icon::Settings, "shell.tab.settings"};
}

bool keepsPages(Tab tab) {
    return tab == Tab::Home || tab == Tab::Shorts || tab == Tab::Music || tab == Tab::Subscriptions ||
           tab == Tab::Library;
}

// the tab's kept pages, so that opening it asks YouTube again (and keeps the new ones 10 minutes)
void dropKeptOf(AppSession& session, Tab tab) {
    if (tab == Tab::Home) {
        session.dropKeptHome();
    } else if (tab == Tab::Shorts) {
        session.dropKept("home/shorts/");
    } else if (tab == Tab::Music) {
        session.dropKept("music/");
    } else if (tab == Tab::Subscriptions) {
        session.dropKeptSubscriptions();  // its videos and its channels' row
    } else {
        session.dropKept("library/");
    }
}

}  // namespace

NavBar::NavBar(AppSession& session, Tab current, ui::View* content)
    : ui::Box(ui::Axis::Column), tab_(current), content_(content) {
    name = "sidebar";
    sideRail = true;
    rememberFocus = true;  // the focus search enters the bar as a whole: focusEntry() gives the current tab
    width = ui::SizeSpec::fixed(kSidebarWidth);
    height = ui::SizeSpec::fill();
    padding = {ui::theme().spacingXl, ui::theme().spacingM, kSidebarBottom, ui::theme().spacingM};
    gap = 6;
    background = ui::theme().surface;
    auto* logo = addChild(makeLogo());
    logo->margin = {0, 0, ui::theme().spacingL, ui::theme().spacingM};
    AppSession* shared = &session;
    const auto entry = [this, shared, current](Tab which) {
        const auto [icon, key] = entryOf(which);
        std::function<void()> press;
        if (which != current) {  // the current tab is already shown
            press = [shared, which] { openTab(*shared, which); };
        }
        auto* view = add<NavTab>(icon, ui::tr(key), which == current, std::move(press));
        if (which == current) {
            current_ = view;
        }
        stops_.push_back(view);
        return view;
    };
    for (const Tab which : shownTabs(session)) {
        if (which == Tab::Settings) {
            continue;  // at the bottom
        }
        auto* view = entry(which);
        if (which == Tab::Subscriptions) {  // a dot while something is new since the last visit
            view->badge = [shared] { return shared->news().subscriptionsHaveNew(); };
        }
    }
    auto* space = add<ui::View>();
    space->height = ui::SizeSpec::fill();
    if (keepsPages(current)) {
        stops_.push_back(add<ReloadButton>([shared, current] {
            dropKeptOf(*shared, current);
            openTab(*shared, current);
        }));
    }
    // Account status or sign-in above the final navigation entry.
    if (session.account().signedIn()) {
        auto* account = add<ui::Box>(ui::Axis::Row);
        account->width = ui::SizeSpec::fill();
        account->gap = ui::theme().spacingM;
        account->padding = {ui::theme().spacingS, 0, 0, ui::theme().spacingS};
        account->crossAlign = ui::CrossAlign::Center;
        const std::string userName = core::withoutEmoji(session.account().name());
        account->addChild(makeAvatar(userName));
        auto* label = account->add<ui::Label>(userName, ui::FontStyle{ui::theme().fontBody, ui::FontWeight::Regular});
        label->width = ui::SizeSpec::fill();
        label->maxLines = 1;
        label->color = ui::theme().textSecondary;
    } else {
        stops_.push_back(add<NavTab>(ui::Icon::Person, ui::tr("shell.signin"), false, [shared, current] {
            openSignIn(*shared, [shared, current] { openTab(*shared, current); });
        }));
    }
    auto* settings = entry(Tab::Settings);
    settings->name = "settings";
    settings->badge = [shared] { return shared->update.has_value(); };
    auto* clock = add<ClockLabel>(session);
    clock->margin = {ui::theme().spacingS, 0, 0, ui::theme().spacingM};
}

ui::View* NavBar::navigate(ui::View* from, ui::Direction direction) {
    if (direction == ui::Direction::Right) {
        return content_ != nullptr ? content_->focusEntry() : nullptr;  // back where it was in the content
    }
    if (direction != ui::Direction::Up && direction != ui::Direction::Down) {
        return nullptr;
    }
    const auto at = std::find(stops_.begin(), stops_.end(), from);
    if (at == stops_.end()) {
        return nullptr;
    }
    if (direction == ui::Direction::Up) {
        return at == stops_.begin() ? from : *(at - 1);  // at an end: the focus stays
    }
    return at + 1 == stops_.end() ? from : *(at + 1);
}

NavBar* addSidebar(ui::View& screen, ui::View& content, AppSession& session, Tab current) {
    content.margin.left = kSidebarWidth;
    content.rememberFocus = true;  // → from the sidebar comes back to what was left
    // after the content: drawn over what scrolls out of it at the left
    auto* bar = screen.add<NavBar>(session, current, &content);
    bindTabKeys(screen, session, current);
    return bar;
}

void openTab(AppSession& session, Tab tab) {
    if (ui::Application* app = ui::Application::current()) {
        app->replace(makeTab(session, tab));
    }
}

ShellScreen::ShellScreen(AppSession& session) : session_(session) {
    bind(
        platform::Action::Touchpad, ui::tr("shell.search_hint"),
        [this] {
            if (!searchAllowed()) {
                return false;
            }
            if (ui::Application* app = ui::Application::current(); app != nullptr && !app->repeating()) {
                searchKeyboard();
            }
            return true;
        },
        [this] { return searchAllowed(); });
}

void ShellScreen::searchKeyboard() {
    AppSession& session = session_;  // this screen goes with openTab
    openTab(session, Tab::Search);
    if (ui::Application* app = ui::Application::current()) {
        if (auto* search = dynamic_cast<ShellScreen*>(app->top())) {
            search->searchKeyboard();
        }
    }
}

void bindTabKeys(ui::View& screen, AppSession& session, Tab current) {
    const std::vector<Tab> order = shownTabs(session);
    int index = 0;
    for (std::size_t i = 0; i < order.size(); ++i) {
        if (order[i] == current) {
            index = static_cast<int>(i);
        }
    }
    AppSession* shared = &session;
    const auto go = [shared, index, order](int step) {
        if (ui::Application* app = ui::Application::current(); app != nullptr && app->repeating()) {
            return true;  // held: one tab per press (L1 / R1 repeat for the player's jumps)
        }
        const int next = index + step;
        if (next < 0 || next >= static_cast<int>(order.size())) {
            return true;  // the first or the last tab: the key is still the tabs'
        }
        openTab(*shared, order[static_cast<std::size_t>(next)]);
        return true;
    };
    // one hint for the pair (the label on R1 only)
    screen.bind(platform::Action::L1, "", [go] { return go(-1); });
    screen.bind(platform::Action::R1, ui::tr("shell.tabs_hint"), [go] { return go(1); });
}

namespace {
std::vector<ClockLabel*>& clocks() {
    static std::vector<ClockLabel*> all;
    return all;
}
std::int64_t gMinute = -1;
}  // namespace

ClockLabel::ClockLabel(const AppSession& session)
    : ui::Label("", ui::FontStyle{ui::theme().fontBody, ui::FontWeight::SemiBold}), session_(session) {
    clocks().push_back(this);
    refresh();
}

ClockLabel::~ClockLabel() {
    auto& all = clocks();
    all.erase(std::remove(all.begin(), all.end(), this), all.end());
}

void ClockLabel::setShowsDate(bool shows) {
    if (showsDate_ != shows) {
        showsDate_ = shows;
        refresh();
    }
}

ui::Size ClockLabel::measure(ui::Size available, ui::TextMetrics& metrics) {
    ui::Size size = ui::Label::measure(available, metrics);
    std::string widest = text();
    if (widest.size() < 5) {
        return size;
    }
    std::string digit = "0";  // the widest digit of the font
    float digitWidth = metrics.measure(digit, style);
    for (char c = '1'; c <= '9'; ++c) {
        const float w = metrics.measure(std::string(1, c), style);
        if (w > digitWidth) {
            digitWidth = w;
            digit = std::string(1, c);
        }
    }
    // the time ends the text ("Vendredi 16 · 21:45", "21:45"): its four digits at their widest
    for (const std::size_t at : {widest.size() - 5, widest.size() - 4, widest.size() - 2, widest.size() - 1}) {
        widest[at] = digit[0];
    }
    size.width = std::max(size.width, metrics.measure(widest, style) + padding.horizontal());
    return size;
}

void ClockLabel::refresh() {
    const std::int64_t now = session_.clockNow();
    const int offset = session_.utcOffsetMinutes(now);
    const std::string text = showsDate_ ? headerClock(now, offset) : clock24(now, offset);
    if (text != this->text()) {
        setText(text);
    }
}

void ClockLabel::tick(const AppSession& session) {
    const std::int64_t minute = session.clockNow() / 60;
    if (minute == gMinute) {
        return;
    }
    gMinute = minute;
    for (ClockLabel* clock : clocks()) {
        clock->refresh();
    }
}

}  // namespace playtube::app
