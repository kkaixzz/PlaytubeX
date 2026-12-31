#include <doctest/doctest.h>

#include <nanovg.h>

#include <string>
#include <vector>

#include "app/shell/cards.hpp"
#include "app/shell/nav_bar.hpp"
#include "app/shell/screens.hpp"
#include "render/nvg_sw.hpp"
#include "render/raster.hpp"
#include "support/shell_harness.hpp"
#include "ui/i18n.hpp"
#include "ui/label.hpp"
#include "ui/nvg_backend.hpp"
#include "ui/theme.hpp"

using namespace playtube;
using namespace playtube::test;

namespace {

void openTabAndSettle(Shell& shell, app::Tab tab) {
    shell.application->replace(app::makeTab(shell.session, tab));
    shell.frames(10);
}

// the names of the sidebar's entries, top to bottom
std::vector<std::string> entries(Shell& shell) {
    std::vector<app::NavTab*> tabs;
    findViews<app::NavTab>(*shell.application->top(), tabs);
    std::vector<std::string> names;
    for (app::NavTab* tab : tabs) {
        std::vector<std::string> all;
        texts(*tab, all);
        names.push_back(all.empty() ? std::string() : all.front());
    }
    return names;
}

app::Tab shownTab(Shell& shell) {
    auto* bar = findView<app::NavBar>(*shell.application->top());
    REQUIRE(bar != nullptr);
    return bar->tab();
}

std::string focusedName(Shell& shell) {
    std::vector<std::string> all;
    texts(*shell.application->focus().focused(), all);
    return all.empty() ? std::string() : all.front();
}

}  // namespace

TEST_CASE("sidebar: every name fits, and the column ends above the button hints, in every language (real fonts)") {
    render::Surface surface{64, 64};
    NVGcontext* vg = render::createSoftwareCanvas(surface);
    REQUIRE(vg != nullptr);
    ui::NanoVgText text(vg);
    for (const bool signedIn : {false, true}) {
        Shell shell;
        if (signedIn) {
            signIn(shell);
        }
        for (const char* language : {"fr", "en", "de", "es", "pt", "cs", "ru", "uk", "tr", "vi", "ja", "ko", "zh-Hans",
                                     "zh-Hant", "ar"}) {
            const std::string shown = language;
            CAPTURE(shown);
            CAPTURE(signedIn);
            REQUIRE(text.useFont(std::string(PLAYTUBE_SOURCE_DIR) + "/resources/fonts", language, ui::theme().font));
            ui::translator().load(std::string(PLAYTUBE_SOURCE_DIR) + "/resources/i18n", language);
            for (const app::Tab tab : {app::Tab::Downloads, app::Tab::Home}) {  // without Reload, then with it
                app::NavBar bar(shell.session, tab);
                bar.place({0, 0, app::kSidebarWidth, 1080}, text);
                REQUIRE_FALSE(bar.children().empty());
                const ui::View& last = *bar.children().back();
                CHECK(last.frame.y + last.frame.height <= 1080 - 80);
                std::vector<app::NavTab*> tabs;
                findViews<app::NavTab>(bar, tabs);
                for (app::NavTab* entry : tabs) {
                    auto* label = findView<ui::Label>(*entry);
                    REQUIRE(label != nullptr);
                    CAPTURE(label->text());
                    CHECK(text.measure(label->text(), label->style) <= label->frame.width + 0.5f);
                }
            }
        }
    }
    ui::translator().load(std::string(PLAYTUBE_SOURCE_DIR) + "/resources/i18n", "en");
    render::destroySoftwareCanvas(vg);
}

TEST_CASE("sidebar: the sections in order, and L1/R1 go through them") {
    Shell shell;
    signIn(shell);  // signed out, "Sign in" is an entry too
    openTabAndSettle(shell, app::Tab::Home);
    CHECK(entries(shell) == std::vector<std::string>{"Home", "Search", "Shorts", "Music", "Subscriptions", "Library",
                                                     "Downloads", "Reload", "Settings"});
    for (const app::Tab next : {app::Tab::Search, app::Tab::Shorts, app::Tab::Music, app::Tab::Subscriptions,
                                app::Tab::Library, app::Tab::Downloads, app::Tab::Settings}) {
        CAPTURE(static_cast<int>(next));
        shell.press(Action::R1);
        shell.frames(10);
        CHECK(shownTab(shell) == next);
    }
    for (const app::Tab previous : {app::Tab::Downloads, app::Tab::Library, app::Tab::Subscriptions, app::Tab::Music,
                                    app::Tab::Shorts, app::Tab::Search, app::Tab::Home}) {
        CAPTURE(static_cast<int>(previous));
        shell.press(Action::L1);
        shell.frames(10);
        CHECK(shownTab(shell) == previous);
    }
}

TEST_CASE("sidebar: Shorts hidden in the settings leaves no entry, and L1/R1 skip it") {
    Shell shell;
    shell.session.settings().shorts = false;
    openTabAndSettle(shell, app::Tab::Search);
    CHECK(entries(shell) == std::vector<std::string>{"Home", "Search", "Music", "Subscriptions", "Library",
                                                     "Downloads", "Sign in", "Settings"});
    shell.press(Action::R1);
    shell.frames(10);
    CHECK(shownTab(shell) == app::Tab::Music);
}

TEST_CASE("sidebar: ← from the content reaches the current entry, ↑ / ↓ go through them, → comes back") {
    Shell shell;
    openTabAndSettle(shell, app::Tab::Home);
    CHECK(focusedName(shell) == "Home");  // the rows came at once: the focus is still on the sidebar
    shell.press(Action::Right);
    ui::View* card = shell.application->focus().focused();
    REQUIRE(dynamic_cast<app::VideoCard*>(card) != nullptr);
    shell.press(Action::Left);
    CHECK(focusedName(shell) == "Home");
    shell.press(Action::Up);
    CHECK(focusedName(shell) == "Home");  // the first one: the focus stays
    shell.press(Action::Down);
    CHECK(focusedName(shell) == "Search");
    shell.press(Action::Down);
    CHECK(focusedName(shell) == "Shorts");
    shell.press(Action::Right);
    CHECK(shell.application->focus().focused() == card);
    CHECK(shownTab(shell) == app::Tab::Home);  // moving through the entries opens nothing
}

TEST_CASE("sidebar: the reload entry shows on the tabs that keep their pages") {
    Shell shell;
    signIn(shell);
    const std::pair<app::Tab, int> tabs[] = {
        {app::Tab::Home, 1},          {app::Tab::Search, 0},  {app::Tab::Shorts, 1},
        {app::Tab::Music, 1},         {app::Tab::Subscriptions, 1}, {app::Tab::Library, 1},
        {app::Tab::Downloads, 0},     {app::Tab::Settings, 0}};
    for (const auto& tab : tabs) {
        CAPTURE(static_cast<int>(tab.first));
        openTabAndSettle(shell, tab.first);
        std::vector<app::ReloadButton*> buttons;
        findViews<app::ReloadButton>(shell.application->root(), buttons);
        CHECK(static_cast<int>(buttons.size()) == tab.second);
    }
}

TEST_CASE("sidebar: ✕ on reload asks the tab again at once, within the 10 minutes") {
    Shell shell;
    openTabAndSettle(shell, app::Tab::Home);
    const std::size_t first = shell.youtube.requestsTo("/youtubei/v1/search").size();
    REQUIRE(first > 0);
    openTabAndSettle(shell, app::Tab::Home);  // within the 10 minutes: the kept page, nothing asked
    CHECK(shell.youtube.requestsTo("/youtubei/v1/search").size() == first);
    auto* before = findView<app::NavBar>(shell.application->root());
    auto* button = findView<app::ReloadButton>(shell.application->root());
    REQUIRE(button != nullptr);
    REQUIRE(shell.application->focus().focus(button));
    shell.press(Action::Confirm);
    shell.frames(10);
    auto* after = findView<app::NavBar>(shell.application->root());
    CHECK(after != before);  // a new Home
    CHECK(shell.youtube.requestsTo("/youtubei/v1/search").size() > first);
}
