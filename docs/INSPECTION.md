# Playtube X: inspection of the starting code

Inspected on 30 December 2026. Base: [LowganDev/PlaytubePS4](https://github.com/LowganDev/PlaytubePS4), version 1.9.1, commit `c3e11f3`, GPL-3.0-or-later. This is a reading of the source, not a test on a console. Not every file was read in full.

## Architecture

C++17, CMake. One static library per layer (see `CMakeLists.txt`):

| Library | Contents |
| --- | --- |
| `playtube_base` | `src/core`: files, JSON (yyjson), logging, tasks, crash log |
| `playtube_net` | `src/net`: URLs, HTTP over curl, hashing (mbedTLS on PS4, OpenSSL on Linux) |
| `playtube_render` | `src/render`: NanoVG with a CPU rasterizer, drawn in bands by several threads |
| `playtube_platform` | `src/platform`: SDL2, input, TV remote, system keyboard |
| `playtube_ui` | `src/ui`: views, focus, lists, theme tokens, halo background, translations |
| `playtube_player` | `src/player`: libmpv with its software renderer, seek previews |
| `playtube_youtube` | `src/youtube`: YouTube's private API, sign-in, streams, feeds |
| `playtube_core` | `src/app`: settings, downloads, profiles, update, all screens (`src/app/shell`) |

Outside services: YouTube's private API and sign-in, SponsorBlock, Return YouTube Dislike, DeArrow, an optional Invidious address, and GitHub releases for updates.

Tests: unit tests (doctest) in `tests/unit`, scripted UI screenshot tests against a fake YouTube in `tests/ui`, fuzz targets in `fuzz`.

## What already exists

Do not build these a second time.

| Wanted | Already there | Missing |
| --- | --- | --- |
| Themes | One look. Accent choice (six upstream, plus `aurora` added here) | Background and surface presets. `FocusStyle` and `TabStyle` are declared in `theme.hpp` but no use of them was found |
| Home sections | Rows for For you, History, Subscriptions and up to 12 topics, shown, hidden and reordered (`HomeRow` in `settings.hpp`) | A different layout, new section types |
| Profiles and histories | One folder per PS4 user (`users/<id>/`): sign-in, watch history, resume progress (`profiles.cpp`, `local_library.cpp`, `progress.hpp`). Settings are shared | A profile picker inside the app, per-profile settings |
| Player controls | Speed 0.5x to 2x, quality up to 1080p, picture fit and size, volume, repeat, queue, autoplay, chapters, seek previews, resume, pre-load | Layout refresh |
| Subtitles | Size, dark background, remembered language | Colour, outline, position |
| Offline | Downloads with groups and search, in `<data>/downloads/<video id>/` | Playing the user's own files, a file browser |
| Music | `EngineOptions::audioOnly` exists in the player | A music screen, album and artist browsing. No user toggle was found |
| Screensaver | Clock and date on black after 5 idle minutes, moving every minute (`screensaver.cpp`) | Options, other styles, custom pictures |
| Remote control | The TV's remote over HDMI-CEC (`platform/remote.cpp`). The header says only OK and Back were seen on a PS4 | A phone companion. No HTTP server was found in the files read |
| Languages | 15 languages in `resources/i18n` | |

Tabs today: Home, Search, Subscriptions, Library, Downloads, and Settings as a gear.

## Local media: what the libraries allow

`scripts/ps4/ffmpeg/PKGBUILD` builds FFmpeg with the `file` protocol, demuxers for MP4, Matroska/WebM, MP3, AAC, FLAC, OGG, WAV, AC3, SRT, ASS and WebVTT among others, and decoders for H.264, HEVC, VP8, VP9, AV1 (dav1d), AAC, MP3, FLAC, Opus, Vorbis, AC3 and others. So playing local files looks possible without new libraries. This is read from the build configuration and is not tested. libmpv is built without iconv, so subtitles that are not UTF-8 may display wrongly (inference, not tested).

USB paths: none appear in the files read. Whether the app can read a USB drive must be tested on the console.

## PS4 and GoldHEN limits

- The interface is drawn on the CPU, and video is decoded in software (`--disable-hwaccels`). Large blurs, many animated layers and high resolutions cost frame time.
- CPU flags target the console's AMD Jaguar (`-march=btver2`).
- Built with the open OpenOrbis toolchain. No proprietary SDK is used.
- Title ID `PLTB00000` (development build `PLTB00001`). Playtube X has not changed it, so installing it replaces Playtube and uses the same data.

## Build

`scripts/build-ps4.sh` builds the package in the public Docker image `xfangfang/pacbrew:250221`, with library packages from `build-deps/` or from the upstream `deps` release. Output: `dist/IV0001-PLTB00000_00-PLTB000000100000.pkg`. `.github/workflows/ci.yml` runs the Linux tests, a short fuzz run and this package build.

## Things a fork must watch

- The updater pointed at upstream releases. It now points at this repository.
- The crash report link (`src/app/crash_report.cpp`) still opens a new issue on the upstream repository. Changing it needs Issues enabled on this fork.
- A unit test requires every language file to contain every English key, so each new text must be added to all 15 files.
- The UI tests compare screenshots. Any visible change needs new references (`scripts/update-ui-refs.sh`).
