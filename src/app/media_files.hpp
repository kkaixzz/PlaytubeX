// The user's own media files: which names the player could play, and the listing of one folder.
// Foundation for the local media library (docs/ROADMAP.md, stage 4). No screen uses it yet.
// Header only for now: the unit tests compile it, the app does not include it.
#pragma once

#include <dirent.h>
#include <sys/stat.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace playtube::app {

enum class MediaKind { Other, Video, Audio, Subtitle };

struct MediaEntry {
    std::string name;
    std::string path;
    MediaKind kind = MediaKind::Other;  // Other for a folder
    bool folder = false;
    long long size = 0;  // in bytes; 0 for a folder
};

inline std::string lowerAscii(std::string_view text) {
    std::string lower(text);
    for (char& c : lower) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return lower;
}

// By extension, whatever the case. Only containers that scripts/ps4/ffmpeg/PKGBUILD builds a demuxer for. A name
// starting with a dot is hidden and never media.
inline MediaKind mediaKind(std::string_view name) {
    const std::size_t dot = name.rfind('.');
    if (dot == std::string_view::npos || dot == 0 || name.front() == '.') {
        return MediaKind::Other;
    }
    const std::string extension = lowerAscii(name.substr(dot + 1));
    for (const char* video : {"mp4", "m4v", "mov", "mkv", "webm", "avi", "ts", "m2ts", "mpg", "mpeg", "flv", "wmv"}) {
        if (extension == video) {
            return MediaKind::Video;
        }
    }
    for (const char* audio : {"mp3", "m4a", "aac", "flac", "ogg", "oga", "opus", "wav", "aif", "aiff", "wma", "ac3"}) {
        if (extension == audio) {
            return MediaKind::Audio;
        }
    }
    for (const char* subtitle : {"srt", "ass", "ssa", "vtt"}) {
        if (extension == subtitle) {
            return MediaKind::Subtitle;
        }
    }
    return MediaKind::Other;
}

// The folders and the video and audio files directly in `directory`: folders first, then by name without regard to
// case. Hidden names, symbolic links (they could lead outside the folder chosen) and other files are left out.
// nullopt when the folder cannot be opened. At most `limit` entries are read.
inline std::optional<std::vector<MediaEntry>> listMediaFolder(const std::string& directory, std::size_t limit = 5000) {
    if (directory.empty()) {
        return std::nullopt;
    }
    DIR* listing = ::opendir(directory.c_str());
    if (listing == nullptr) {
        return std::nullopt;
    }
    const std::string prefix = directory.back() == '/' ? directory : directory + "/";
    std::vector<MediaEntry> entries;
    while (entries.size() < limit) {
        const dirent* found = ::readdir(listing);
        if (found == nullptr) {
            break;
        }
        MediaEntry entry;
        entry.name = found->d_name;
        if (entry.name.empty() || entry.name.front() == '.') {
            continue;
        }
        entry.path = prefix + entry.name;
        struct stat info {};
        if (::lstat(entry.path.c_str(), &info) != 0) {
            continue;
        }
        if (S_ISDIR(info.st_mode)) {
            entry.folder = true;
        } else if (S_ISREG(info.st_mode)) {
            entry.kind = mediaKind(entry.name);
            if (entry.kind != MediaKind::Video && entry.kind != MediaKind::Audio) {
                continue;
            }
            entry.size = static_cast<long long>(info.st_size);
        } else {
            continue;
        }
        entries.push_back(entry);
    }
    ::closedir(listing);
    std::sort(entries.begin(), entries.end(), [](const MediaEntry& a, const MediaEntry& b) {
        if (a.folder != b.folder) {
            return a.folder;
        }
        const std::string left = lowerAscii(a.name);
        const std::string right = lowerAscii(b.name);
        return left != right ? left < right : a.name < b.name;
    });
    return entries;
}

}  // namespace playtube::app
