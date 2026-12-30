#include <doctest/doctest.h>

#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "app/media_files.hpp"

using namespace playtube::app;

namespace {

// a folder of its own under /tmp, removed with what was made in it
class TempFolder {
public:
    TempFolder() {
        char pattern[] = "/tmp/playtube-media-XXXXXX";
        const char* made = ::mkdtemp(pattern);
        if (made != nullptr) {
            path_ = made;
        }
    }
    TempFolder(const TempFolder&) = delete;
    TempFolder& operator=(const TempFolder&) = delete;
    ~TempFolder() {
        for (auto it = made_.rbegin(); it != made_.rend(); ++it) {
            std::remove(it->c_str());
        }
        if (!path_.empty()) {
            ::rmdir(path_.c_str());
        }
    }
    const std::string& path() const { return path_; }
    bool file(const std::string& name, const std::string& text) {
        const std::string full = path_ + "/" + name;
        std::FILE* out = std::fopen(full.c_str(), "wb");
        if (out == nullptr) {
            return false;
        }
        made_.push_back(full);
        const bool written = std::fwrite(text.data(), 1, text.size(), out) == text.size();
        return std::fclose(out) == 0 && written;
    }
    bool folder(const std::string& name) {
        const std::string full = path_ + "/" + name;
        made_.push_back(full);
        return ::mkdir(full.c_str(), 0700) == 0;
    }
    bool link(const std::string& name, const std::string& target) {
        const std::string full = path_ + "/" + name;
        made_.push_back(full);
        return ::symlink(target.c_str(), full.c_str()) == 0;
    }

private:
    std::string path_;
    std::vector<std::string> made_;
};

}  // namespace

TEST_CASE("media files: kinds by extension whatever the case, hidden and unknown names are not media") {
    CHECK(mediaKind("Film.MKV") == MediaKind::Video);
    CHECK(mediaKind("clip.final.mp4") == MediaKind::Video);
    CHECK(mediaKind("song.Flac") == MediaKind::Audio);
    CHECK(mediaKind("film.fr.srt") == MediaKind::Subtitle);
    CHECK(mediaKind("notes.txt") == MediaKind::Other);
    CHECK(mediaKind("mp4") == MediaKind::Other);
    CHECK(mediaKind(".mp4") == MediaKind::Other);
    CHECK(mediaKind(".hidden.mp4") == MediaKind::Other);
    CHECK(mediaKind("trailing.") == MediaKind::Other);
    CHECK(mediaKind("") == MediaKind::Other);
}

TEST_CASE("media files: folders first, then playable files by name; hidden files, links and others left out") {
    TempFolder temp;
    REQUIRE_FALSE(temp.path().empty());
    REQUIRE(temp.file("b.mp3", "12345"));
    REQUIRE(temp.file("A.mp4", "1"));
    REQUIRE(temp.file("c.srt", "1"));
    REQUIRE(temp.file("notes.txt", "1"));
    REQUIRE(temp.file(".secret.mp4", "1"));
    REQUIRE(temp.folder("zeta"));
    REQUIRE(temp.link("link.mp4", temp.path() + "/A.mp4"));

    const auto entries = listMediaFolder(temp.path());
    REQUIRE(entries.has_value());
    REQUIRE(entries->size() == 3);
    CHECK((*entries)[0].name == "zeta");
    CHECK((*entries)[0].folder);
    CHECK((*entries)[1].name == "A.mp4");
    CHECK((*entries)[1].kind == MediaKind::Video);
    CHECK((*entries)[1].path == temp.path() + "/A.mp4");
    CHECK((*entries)[2].name == "b.mp3");
    CHECK((*entries)[2].kind == MediaKind::Audio);
    CHECK((*entries)[2].size == 5);

    const auto slashed = listMediaFolder(temp.path() + "/");
    REQUIRE(slashed.has_value());
    REQUIRE(slashed->size() == 3);
    CHECK((*slashed)[1].path == temp.path() + "/A.mp4");
}

TEST_CASE("media files: a folder that cannot be opened is not an empty folder") {
    CHECK_FALSE(listMediaFolder("").has_value());
    CHECK_FALSE(listMediaFolder("/nonexistent/playtube-media").has_value());
    TempFolder temp;
    REQUIRE_FALSE(temp.path().empty());
    const auto empty = listMediaFolder(temp.path());
    REQUIRE(empty.has_value());
    CHECK(empty->empty());
}
