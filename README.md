<h1 align="center">Playtube X</h1>

<p align="center">A YouTube client for PlayStation 4 consoles running homebrew (GoldHEN).<br>
A modified fork of <a href="https://github.com/LowganDev/PlaytubePS4">Playtube</a> by LowganDev.</p>

<p align="center">
  <img alt="PS4 with GoldHEN" src="https://img.shields.io/badge/PS4-GoldHEN-003791">
  <a href="LICENSE"><img alt="Licence GPL-3.0" src="https://img.shields.io/badge/licence-GPL--3.0-blue"></a>
</p>

> **Beta / test build.** Playtube X is early software. Its owner has tried start, sign-in and playback on a PS4. It has
> not been tested on every firmware version or console model. Expect bugs, back up your data first, and use it at your
> own risk.

> **It replaces Playtube.** Playtube X uses the same title ID as Playtube (`PLTB00000`), so installing it overwrites
> Playtube and shares its data.

**Download:** [Releases](https://github.com/kkaixzz/PlaytubeX/releases)

## What this is

Playtube X is based on [Playtube 1.9.1](https://github.com/LowganDev/PlaytubePS4) (commit `c3e11f3`), written by
[LowganDev](https://github.com/LowganDev) and published under the GNU General Public License v3.0. It has been modified
since 30 December 2026. It is not the original app and it is not supported by its author. Please do not report
Playtube X problems to the original project.

## What is new in Playtube X

- **Left sidebar** instead of the top bar: Home, Search, Shorts, Music, Subscriptions, Library, Downloads, your account
  or sign-in, and Settings.
- **New Home order:** when signed in, recommendations, then a row of Shorts, then more videos.
- **Basic Shorts and Music sections:** simple rows of videos (Shorts by Home topic, music found by search). They are
  not dedicated screens yet.
- **Liked videos** row in the Library (signed in).
- **Share a Short** as a QR code.
- **Aurora** accent colour.
- The in-app updater looks at this repository instead of the original one.
- **Local media groundwork only:** code that lists media files in a folder, with unit tests. Nothing in the app uses it,
  so you cannot play your own files.

See the [changelog](CHANGELOG.md).

## Features inherited from Playtube

- No ads. [SponsorBlock](https://sponsor.ajay.app) skips sponsors, self-promotion, reminders, intros and outros.
- Controller navigation, and the TV remote over HDMI-CEC (turn on "Enable HDMI Device Link" in the PS4 settings).
- Playback up to 1080p and live streams, chapters, seek previews, playback speed and subtitle size.
- Upright Shorts player.
- Resume where you left off, and a queue.
- Downloads with groups and search, to watch later without a connection. Pre-load (off by default).
- Optional sign-in with a code on your phone: recommendations, subscriptions, history, watch later, playlists, like,
  subscribe and save.
- Or no account: follow channels and keep a history on the console only.
- Live chat, comments, and dislike counts from [Return YouTube Dislike](https://returnyoutubedislike.com).
- A setting to hide Shorts, optional [DeArrow](https://dearrow.ajay.app) titles and thumbnails.
- One profile per PS4 account, 15 languages, accent colours, a clock screensaver.

## Roadmap (NOT built yet)

None of the following exists today. No dates are promised.

- Dedicated Shorts and Music screens (now playing, artists, albums, audio only).
- Playing your own local or USB media.
- Reorganized Settings.
- Phone remote.
- More Home customization, beyond the existing choice and order of rows.
- Profile changes (profile picker, settings per profile).

Design notes: [docs/INSPECTION.md](docs/INSPECTION.md) and [docs/ROADMAP.md](docs/ROADMAP.md).

## Known issues

- Four UI screenshot test suites differ from their reference images, so the CI run of the beta build is marked as
  failed although the PS4 package was built. The memory check (ASan) was cancelled, so it gave no result.
- The crash report QR code still opens a new issue on the **original** project. Please do not submit it there: open an
  issue here and copy the details into it.
- On the console the app is still called Playtube and shows version 1.9.1.
- The in-app updater only offers a version number higher than the installed one, so get new betas from the Releases
  page.

## Install

You need a PS4 already running GoldHEN.

1. **Back up your data first.** This replaces Playtube (same title ID) and shares its data.
2. Get the `.pkg` from the [v0.1.0-beta release](https://github.com/kkaixzz/PlaytubeX/releases/tag/v0.1.0-beta): use the
   `.pkg` under Assets, or, if none is listed there, follow the download link in the release notes and unzip it.
3. Copy the `.pkg` to the console (USB drive or FTP).
4. Install it from GoldHEN, Debug Settings, Package Installer.
5. Start it from the home screen.

Do not power off the console while a package is installing.

## Build from source

Linux (development and tests), on Ubuntu 24.04:

```sh
sudo apt-get install clang cmake pkg-config libsdl2-dev libgles-dev libegl-dev mesa-utils \
  libcurl4-openssl-dev libssl-dev libmpv-dev xvfb
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

PS4 package (needs Docker):

```sh
scripts/build-ps4.sh
```

It uses the open-source OpenOrbis toolchain and the PS4 libraries of the original project's `deps` release. The package
is written to `dist/`.

## Reporting bugs

Open an [issue](https://github.com/kkaixzz/PlaytubeX/issues) with your console model, firmware, GoldHEN version, whether
you are signed in, the steps to reproduce, and a photo if it helps. Never post passwords, sign-in codes or account
details.

## Licence, credits and disclaimer

Playtube X is a fork of [LowganDev/PlaytubePS4](https://github.com/LowganDev/PlaytubePS4) and, like it, is free
software under the GNU General Public License v3.0 (see [LICENSE](LICENSE)). The original work is by LowganDev and its
contributors, and their attribution and licence are kept. Third-party components keep their own licences, listed in
[THIRD_PARTY_LICENSES](THIRD_PARTY_LICENSES).

This project is not affiliated with, endorsed by or supported by Sony, Google or YouTube. All trademarks belong to their
owners. It does not host or distribute any copyrighted content: it is a client, and what you watch comes from YouTube.
You are responsible for how you use it.
