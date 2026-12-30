#include <doctest/doctest.h>

#include <nanovg.h>

#include <string>
#include <vector>

#include "app/shell/cards.hpp"
#include "app/shell/chrome.hpp"
#include "app/shell/home_menu.hpp"
#include "app/shell/nav_bar.hpp"
#include "app/shell/screens.hpp"
#include "render/nvg_sw.hpp"
#include "render/raster.hpp"
#include "support/shell_harness.hpp"
#include "ui/i18n.hpp"
#include "ui/nvg_backend.hpp"
#include "ui/theme.hpp"

using namespace playtube;
using namespace playtube::test;

namespace {

void open(Shell& shell, app::Tab tab) {
    shell.application->replace(app::makeTab(shell.session, tab));
    shell.frames(10);
}

std::vector<app::HomeTile*> tiles(Shell& shell) {
    std::vector<app::HomeTile*> found;
    findViews<app::HomeTile>(*shell.application->top(), found);
    return found;
}

const app::Tab kSections[] = {app::Tab::Search, app::Tab::Subscriptions, app::Tab::Library, app::Tab::Downloads,
                              app::Tab::Settings};

}  // namespace

TEST_CASE("home menu: a named tile for every other section, on Home only") {
    Shell shell;
    open(shell, app::Tab::Home);
    const auto found = tiles(shell);
    const char* names[] = {"Search", "Subscriptions", "Library", "Downloads", "Settings"};
    REQUIRE(found.size() == 5);
    for (std::size_t i = 0; i < found.size(); ++i) {
        std::vector<std::string> labels;
        texts(*found[i], labels);
        REQUIRE(labels.size() == 1);
        CHECK(labels.front() == names[i]);
        CHECK(found[i]->target() == kSections[i]);
    }
    open(shell, app::Tab::Library);
    CHECK(tiles(shell).empty());
}

TEST_CASE("home menu: confirm on a tile opens its section") {
    Shell shell;
    for (std::size_t i = 0; i < 5; ++i) {
        CAPTURE(i);
        open(shell, app::Tab::Home);
        const auto found = tiles(shell);
        REQUIRE(found.size() == 5);
        REQUIRE(shell.application->focus().focus(found[i]));
        shell.press(Action::Confirm);
        shell.frames(10);
        CHECK(shell.application->depth() == 1);
        auto* bar = findView<app::NavBar>(*shell.application->top());
        REQUIRE(bar != nullptr);
        CHECK(bar->tab() == kSections[i]);
    }
}

TEST_CASE("home menu: down from the Home tab reaches the menu then the videos; up goes back the same way") {
    Shell shell;
    open(shell, app::Tab::Home);
    auto* bar = findView<app::NavBar>(shell.application->root());
    REQUIRE(bar != nullptr);
    REQUIRE(shell.application->focus().focused() == bar->currentTab());
    shell.press(Action::Down);
    const auto found = tiles(shell);
    REQUIRE(found.size() == 5);
    CHECK(shell.application->focus().focused() == found.front());
    shell.press(Action::Right);
    shell.press(Action::Right);
    shell.press(Action::Right);
    CHECK(shell.application->focus().focused() == found[3]);  // Downloads
    shell.press(Action::Down);
    CHECK(dynamic_cast<app::VideoCard*>(shell.application->focus().focused()) != nullptr);
    shell.press(Action::Up);
    CHECK(shell.application->focus().focused() == found[3]);  // the tile last used
    shell.press(Action::Up);
    CHECK(shell.application->focus().focused() == bar->currentTab());
}

TEST_CASE("home menu: stays on screen while the first row of videos has the focus") {
    Shell shell;
    open(shell, app::Tab::Home);
    ui::View* menu = anyNamed(shell.application->root(), "home menu");
    REQUIRE(menu != nullptr);
    const float top = menu->absoluteFrame().y;
    CHECK(top > 0);
    shell.press(Action::Down);
    shell.press(Action::Down);
    shell.frames(60);
    CHECK(menu->absoluteFrame().y == doctest::Approx(top));
    shell.press(Action::Down);  // the next row: the page scrolls as before
    shell.frames(60);
    CHECK(menu->absoluteFrame().y < top);
}

TEST_CASE("home menu: every section's name fits its tile in every language (real fonts)") {
    Shell shell;
    render::Surface surface{64, 64};
    NVGcontext* vg = render::createSoftwareCanvas(surface);
    REQUIRE(vg != nullptr);
    ui::NanoVgText text(vg);
    for (const char* language : {"fr", "en", "de", "es", "pt", "cs", "ru", "uk", "tr", "vi", "ja", "ko", "zh-Hans",
                                 "zh-Hant", "ar"}) {
        const std::string shown = language;
        CAPTURE(shown);
        REQUIRE(text.useFont(std::string(PLAYTUBE_SOURCE_DIR) + "/resources/fonts", language, ui::theme().font));
        ui::translator().load(std::string(PLAYTUBE_SOURCE_DIR) + "/resources/i18n", language);
        auto menu = app::makeHomeMenu(shell.session);
        const ui::Insets page = app::pagePadding();
        menu->place({page.left, page.top, 1920 - page.left - page.right, 128}, text);
        for (const auto& child : menu->children()) {
            auto* label = findView<ui::Label>(*child);
            REQUIRE(label != nullptr);
            REQUIRE(label->lines().size() == 1);
            CHECK(label->lines().front() == label->text());
        }
    }
    ui::translator().load(std::string(PLAYTUBE_SOURCE_DIR) + "/resources/i18n", "en");
    render::destroySoftwareCanvas(vg);
}
