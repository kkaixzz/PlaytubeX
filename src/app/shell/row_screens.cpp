#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "app/shell/cards.hpp"
#include "app/shell/chrome.hpp"
#include "app/shell/nav_bar.hpp"
#include "app/shell/screen.hpp"
#include "app/shell/screens.hpp"
#include "app/shell/states.hpp"
#include "youtube/search_filters.hpp"
#include "app/shell/video_pages.hpp"
#include "core/log.hpp"
#include "ui/i18n.hpp"
#include "ui/reveal.hpp"
#include "ui/scroll.hpp"

namespace playtube::app {

namespace {

using Fetch = VideoPages::Fetch;

// A tab of titled rows of videos, each fetched on its own and shown when it arrives; the reason and "Réessayer"
// when none came.
class RowsScreen : public ShellScreen {
public:
    RowsScreen(AppSession& session, Tab tab) : ShellScreen(session), tab_(tab) {
        scroll_ = add<ui::VScroll>();
        scroll_->leadingInset = ui::theme().spacingXxl;
        auto content = std::make_unique<ui::Box>(ui::Axis::Column);
        content->padding = tabPadding();
        content->gap = ui::theme().rowGap;
        column_ = content.get();
        rows_ = column_->add<ui::Box>(ui::Axis::Column);
        rows_->width = ui::SizeSpec::fill();
        rows_->gap = ui::theme().rowGap;
        messages_ = column_->add<ui::Box>(ui::Axis::Column);
        scroll_->setContent(std::move(content));
        setStart(addSidebar(*this, *scroll_, session_, tab)->currentTab());
    }

protected:
    virtual void addRows() = 0;
    std::size_t rowCount() const { return rowsData_.size(); }  // the rows added so far
    void addRow(const std::string& title, First first, Fetch more) {
        auto* list = addVideoRow(*rows_, title);
        Row row;
        row.section = list->parent();
        row.section->visible = false;  // shown when its videos arrive
        row.pages = std::make_unique<VideoPages>(*this, *list, std::move(more), playAction(session_),
                                                 channelAction(*this));
        row.pages->hideShorts = !session_.settings().shorts;
        rowsData_.push_back(std::move(row));
        firsts_.push_back(std::move(first));
    }

    // A row whose first page is kept under `key`; onShow() loads again once such a page is no longer fresh.
    void addKeptRow(const std::string& title, const std::string& key, First first, Fetch more) {
        addRow(title, kept(session_, key, std::move(first)), std::move(more));
        rowsData_.back().key = key;
    }

    // A row of videos found by a search for `query` (a topic also answers channels and playlists: videos only).
    void addSearchRow(const std::string& title, const std::string& query, const std::string& key) {
        AppSession* session = &session_;
        const auto videos = [](core::Result<youtube::VideoPage> page) {
            if (page.ok()) {
                keepVideos(page.value().items);
            }
            return page;
        };
        First first = [session, query, videos](const core::CancelToken& cancel) {
            return videos(session->youtube().search(query, cancel));
        };
        addKeptRow(title, key, std::move(first),
                   [session, videos](const std::string& token, const core::CancelToken& cancel) {
                       return videos(session->youtube().searchMore(token, cancel));
                   });
    }

    // A row of Shorts about `topic`.
    void addShortsRow(const std::string& title, const std::string& topic) {
        AppSession* session = &session_;
        youtube::SearchFilters shorts;
        shorts.type = youtube::SearchFilters::Type::Short;
        const std::string params = youtube::searchParams(shorts);
        // only the Shorts: a search for a creator's name also answers their channel
        const auto onlyShorts = [](core::Result<youtube::VideoPage> page) {
            if (page.ok()) {
                auto& items = page.value().items;
                items.erase(std::remove_if(items.begin(), items.end(),
                                           [](const youtube::Video& video) { return !video.isShort; }),
                            items.end());
            }
            return page;
        };
        First first = [session, topic, params, onlyShorts](const core::CancelToken& cancel) {
            return onlyShorts(session->youtube().search(topic, cancel, params));
        };
        addKeptRow(title, "home/shorts/" + topic, std::move(first),
                   [session, onlyShorts](const std::string& token, const core::CancelToken& cancel) {
                       return onlyShorts(session->youtube().searchMore(token, cancel));
                   });
    }

    // A row with no page of its own: it shows what row `source` holds past `keep` videos, and its next pages.
    void addRestRow(const std::string& title, std::size_t source, std::size_t keep, Fetch more) {
        rowsData_[source].rest = rowsData_.size();
        rowsData_[source].keep = keep;
        addRow(title, First{}, std::move(more));
    }

    // The History row: the account's when signed in; else what was watched on the console (none when empty).
    void addHistoryRow(const std::string& key) {
        if (session_.account().signedIn()) {
            addKeptRow(ui::tr("library.history"), key, signedInFeed(session_, "FEhistory"),
                       signedInFeedMore(session_));
            return;
        }
        if (session_.library().watched().empty()) {
            return;
        }
        youtube::VideoPage page;
        for (const LocalWatch& watch : session_.library().watched()) {
            page.items.push_back(watch.video);
        }
        addRow(ui::tr("library.history"),
               [page](const core::CancelToken&) { return core::Result<youtube::VideoPage>(page); },
               [](const std::string&, const core::CancelToken&) {
                   return core::Result<youtube::VideoPage>(youtube::VideoPage{});
               });
    }

    void load() {
        loadedAt_ = session_.clockNow();
        ++generation_;
        moveFocusOff(rows_);
        clearMessages(*this, *messages_);
        rowsData_.clear();
        firsts_.clear();
        rows_->clearChildren();
        addRows();
        for (std::size_t i = 0; i < rowsData_.size(); ++i) {
            if (firsts_[i]) {  // else filled by the row it takes the rest of
                fetchRow(i);
            }
        }
    }

    ui::Box* messages_;
    Tab tab_;

    // back from a video or a screen over it: what the tab loaded is shown again, unless it is old
    // The content's age counts, not the screen's: a page kept for 10 minutes is no longer fresh, whenever this
    // screen was built from it.
    void onShow() override {
        ShellScreen::onShow();
        if (stale()) {
            load();
        }
    }

private:
    static constexpr std::int64_t kNotLoaded = -1;
    struct Row {
        ui::View* section = nullptr;
        std::unique_ptr<VideoPages> pages;
        std::string key;  // where its first page is kept (none: not kept)
        std::size_t rest = 0;  // the row that shows what this one holds past `keep` videos (0: none)
        std::size_t keep = 0;
        bool shown = false;  // its page came
        bool done = false;
        bool failed = false;
        core::Error error;
    };

    // a row shown from a kept page that is no longer fresh; with none kept, the load itself 10 minutes ago
    bool stale() const {
        if (loadedAt_ == kNotLoaded) {
            return false;
        }
        bool anyKept = false;
        for (const Row& row : rowsData_) {
            if (row.shown && !row.key.empty()) {
                anyKept = true;
                if (!session_.isKept(row.key)) {
                    return true;
                }
            }
        }
        const std::int64_t age = session_.clockNow() - loadedAt_;
        return !anyKept && (age >= AppSession::kKeptSeconds || age < 0);
    }

    void fetchRow(std::size_t index) {
        auto first = firsts_[index];
        const core::CancelToken cancel = token_;
        const unsigned generation = generation_;
        run<core::Result<youtube::VideoPage>>(
            [first, cancel] { return first(cancel); },
            [this, index, generation](core::Result<youtube::VideoPage> page) {
                if (generation == generation_) {
                    showRow(index, std::move(page));
                }
            });
    }

    void showRow(std::size_t index, core::Result<youtube::VideoPage> page) {
        Row& row = rowsData_[index];
        row.done = true;
        if (row.rest != 0) {
            rowsData_[row.rest].done = true;  // it has nothing more to wait for
        }
        if (!page.ok()) {
            PF_LOG_WARN("row: %s", page.error().message.c_str());
            if (page.error().kind == core::ErrorKind::Unauthorized && !session_.account().signedIn()) {
                // the sign-in was revoked: the tab again, signed out
                AppSession* session = &session_;
                const Tab tab = tab_;
                later([session, tab] { openTab(*session, tab); });
                return;
            }
            row.failed = true;
            row.error = page.error();
        } else if (row.pages->hideShorts && (dropShorts(page.value()), page.value().items.empty())) {
            // only Shorts: the row stays hidden
        } else if (!page.value().items.empty()) {
            if (row.rest != 0) {
                fillRow(rowsData_[row.rest], splitPage(page.value(), row.keep));
            }
            fillRow(row, std::move(page.value()));
        }
        focusTopRow();
        checkAllFailed();
    }

    static void fillRow(Row& row, youtube::VideoPage page) {
        if (page.items.empty()) {
            return;
        }
        row.shown = true;
        row.pages->show(std::move(page));
        row.section->visible = true;
        ui::revealChildren(*row.section, 0);
    }

    // rows answer in any order: the focus goes to the top row shown, once every row above it answered
    void focusTopRow() {
        for (const Row& row : rowsData_) {
            if (!row.done) {
                return;
            }
            if (row.section->visible) {
                focusContent(row.section);
                return;
            }
        }
    }

    // nothing to show once every row answered: the reason and "Réessayer"
    void checkAllFailed() {
        const core::Error* error = nullptr;
        for (const Row& row : rowsData_) {
            if (!row.done || row.section->visible) {
                return;
            }
            if (row.failed && error == nullptr) {
                error = &row.error;
            }
        }
        if (error != nullptr) {
            showFailure(*this, *messages_, *error, [this] { load(); });
        } else {
            showText(*this, *messages_, ui::tr("home.empty"));
        }
    }

    ui::VScroll* scroll_;
    ui::Box* column_;
    ui::Box* rows_;
    std::vector<Row> rowsData_;
    std::vector<First> firsts_;
    unsigned generation_ = 0;
    std::int64_t loadedAt_ = kNotLoaded;  // when load() last ran (seconds)
};

class HomeScreen : public RowsScreen {
public:
    explicit HomeScreen(AppSession& session) : RowsScreen(session, Tab::Home) { load(); }

private:
    // how many of the account's recommendations come before the Shorts; the rest come after them
    static constexpr std::size_t kRecommended = 9;

    void addRows() override {
        const bool signedIn = session_.account().signedIn();
        const std::vector<HomeRow> rows = homeRows(session_);
        std::string shortsTopic;  // the Shorts are about the first topic
        bool recommends = false;
        for (const HomeRow& row : rows) {
            if (row.kind == HomeRowKind::Topic && shortsTopic.empty()) {
                shortsTopic = row.topic;
            }
            recommends = recommends || (row.kind == HomeRowKind::ForYou && signedIn && row.on);
        }
        const bool shorts = session_.settings().shorts && !shortsTopic.empty();
        bool shortsAdded = false;
        for (const HomeRow& row : rows) {
            switch (row.kind) {
            case HomeRowKind::ForYou:
                if (signedIn && row.on) {
                    addKeptRow(ui::tr("home.recommended"), "home/forYou", signedInFeed(session_, "FEwhat_to_watch"),
                               signedInFeedMore(session_));
                    const std::size_t recommended = rowCount() - 1;
                    if (shorts) {
                        addShortsRow(ui::tr("video.short"), shortsTopic);
                        shortsAdded = true;
                    }
                    addRestRow(ui::tr("home.more"), recommended, kRecommended, signedInFeedMore(session_));
                }
                break;
            case HomeRowKind::History:
                if (row.on) {
                    addHistoryRow("home/history");
                }
                break;
            case HomeRowKind::Subscriptions:
                if (signedIn && row.on) {
                    addKeptRow(ui::tr("shell.tab.subscriptions"), AppSession::kSubscriptionsKey,
                               subscriptionsFeed(session_), signedInFeedMore(session_));
                }
                break;
            case HomeRowKind::Topic:
                addSearchRow(row.topic, row.topic, "home/topic/" + row.topic);
                if (shorts && !recommends && !shortsAdded) {  // no recommendations: after the first topic
                    addShortsRow(ui::tr("video.short"), shortsTopic);
                    shortsAdded = true;
                }
                break;
            }
        }
    }
};

// Shorts: a row per home topic. ✕ on one opens the upright player on that row's Shorts.
class ShortsScreen : public RowsScreen {
public:
    explicit ShortsScreen(AppSession& session) : RowsScreen(session, Tab::Shorts) { load(); }

private:
    void addRows() override {
        std::vector<std::string> topics = homeTopics(session_);
        if (topics.empty()) {
            topics = defaultTopics();
        }
        for (const std::string& topic : topics) {
            addShortsRow(topic, topic);
        }
    }
};

// Music: rows of music videos, found by search, signed in or not.
class MusicScreen : public RowsScreen {
public:
    explicit MusicScreen(AppSession& session) : RowsScreen(session, Tab::Music) { load(); }

private:
    void addRows() override {
        for (const char* title : {"home.topic.music", "music.new", "music.live", "music.mixes", "music.chill"}) {
            addSearchRow(ui::tr(title), ui::tr(title), std::string("music/") + title);
        }
    }
};

// Bibliothèque: "watch later", the liked videos, the history and the playlists; an invitation to sign in when signed
// out with nothing watched.
class LibraryScreen : public RowsScreen {
public:
    explicit LibraryScreen(AppSession& session) : RowsScreen(session, Tab::Library) {
        if (!session_.account().signedIn() && session_.library().watched().empty()) {
            addSignInInvitation(*this, *messages_, ui::tr("library.local_empty"), Tab::Library);
            return;
        }
        load();
    }

private:
    void addRows() override {
        const bool signedIn = session_.account().signedIn();
        if (signedIn) {
            addKeptRow(ui::tr("library.watch_later"), "library/VLWL", signedInFeed(session_, "VLWL"),
                       signedInFeedMore(session_));
            addKeptRow(ui::tr("library.liked"), "library/VLLL", signedInFeed(session_, "VLLL"),
                       signedInFeedMore(session_));
        }
        addHistoryRow("library/FEhistory");
        if (signedIn) {
            addKeptRow(ui::tr("library.playlists"), "library/FEplaylist_aggregation",
                       signedInFeed(session_, "FEplaylist_aggregation"), signedInFeedMore(session_));
        }
    }
};

}  // namespace

void addSignInInvitation(ShellScreen& screen, ui::Box& column, const std::string& text, Tab tab) {
    AppSession* session = &screen.session();
    addMessage(column, text, ui::tr("shell.signin"), [session, tab] {
        openSignIn(*session, [session, tab] { openTab(*session, tab); });
    });
}

std::unique_ptr<ui::Screen> makeLibrary(AppSession& session) { return std::make_unique<LibraryScreen>(session); }

std::vector<std::string> defaultTopics() {
    return {ui::tr("home.topic.music"), ui::tr("home.topic.gaming"), ui::tr("home.topic.news"),
            ui::tr("home.topic.sport"), ui::tr("home.topic.science")};
}

std::vector<HomeRow> homeRows(const AppSession& session) {
    if (!session.settings().customTopics) {
        return defaultHomeRows(defaultTopics());
    }
    // a list in memory may lack a built-in row (no topics at all, say): it comes back at its default place
    std::vector<HomeRow> rows = session.settings().homeRows;
    restoreBuiltIns(rows);
    return rows;
}

std::vector<std::string> homeTopics(const AppSession& session) { return topicsOf(homeRows(session)); }

std::unique_ptr<ui::Screen> makeHome(AppSession& session) { return std::make_unique<HomeScreen>(session); }

std::unique_ptr<ui::Screen> makeShorts(AppSession& session) { return std::make_unique<ShortsScreen>(session); }

std::unique_ptr<ui::Screen> makeMusic(AppSession& session) { return std::make_unique<MusicScreen>(session); }

}  // namespace playtube::app
