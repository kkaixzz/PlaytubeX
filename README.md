<h1 align="center">Playtube X</h1>

<p align="center">A PlayStation 4 entertainment hub for consoles running homebrew (GoldHEN).<br>
A modified fork of <a href="https://github.com/LowganDev/PlaytubePS4">Playtube</a> by LowganDev.</p>

<p align="center">
  <img alt="PS4 with GoldHEN" src="https://img.shields.io/badge/PS4-GoldHEN-003791">
  <a href="LICENSE"><img alt="Licence GPL-3.0" src="https://img.shields.io/badge/licence-GPL--3.0-blue"></a>
</p>

## This is a modified version

Playtube X is based on [Playtube 1.9.1](https://github.com/LowganDev/PlaytubePS4) (commit `c3e11f3`), written by
[LowganDev](https://github.com/LowganDev) and published under the GNU General Public License v3.0. It has been modified
since 30 December 2026. It is not the original app, it is not supported by its author, and it is not affiliated with
Google, YouTube or Sony. Please do not report Playtube X problems to the original project.

Plans and design notes: [docs/INSPECTION.md](docs/INSPECTION.md) and [docs/ROADMAP.md](docs/ROADMAP.md).

## Features (from Playtube)

- **No ads, no sponsors:** [SponsorBlock](https://sponsor.ajay.app) skips sponsors, self-promotion, reminders,
  intros and outros.
- **Made for the controller:** a home by topics with a row of Shorts, a smooth interface at 60 frames a second,
  its buttons always shown on screen.
- **Your TV's remote:** with HDMI-CEC, the app answers the TV's remote, no controller needed (turn on "Enable
  HDMI Device Link" in the PS4's settings).
- **Playback up to 1080p and live streams,** with chapters (L2 / R2 jump between them), a picture of where you
  land while seeking, the time the video ends, the volume, the picture's size and subtitles of the size you like.
- **Shorts** played upright, ↑ / ↓ to the next one.
- **Picks up where you left off:** a red bar under the videos you started, a queue (△ on any video) played before
  the next suggestion.
- **Downloads:** keep a video on the console and watch it later, even without a connection, sorted into groups and
  searchable (the Downloads tab).
- **Pre-load** (off by default): the video is read ahead onto the console's disk, for a connection that cannot
  keep up.
- **Your account, if you want it:** sign in with a code on your phone for your recommendations, subscriptions,
  history, watch later and playlists; like, subscribe, save; what you watch goes into your YouTube history (a
  setting turns it off).
- **Or no account at all:** follow channels and keep a history on the console only, tied to no Google account.
- **Subscriptions:** a row of your channels at the top, those with the newest videos first, then their latest videos,
  with a dot on what is new.
- **Live chat** beside a live stream, and **comments** beside a video, with dislike counts from
  [Return YouTube Dislike](https://returnyoutubedislike.com).
- **Shorts only when you want them:** a setting hides them everywhere but in search.
- **[DeArrow](https://dearrow.ajay.app):** an option (off by default) that replaces the (often clickbait) thumbnails
  and titles with the ones its community chose.
- **For the whole household:** one profile per PS4 account, 15 languages, an accent colour of your choice, a
  clock as the screensaver.

The screenshots below are from the original Playtube's Linux build.

![Home](images/screens/home.jpg)

![V2F's channel](images/screens/channel.jpg)

![Downloads](images/screens/downloads.jpg)

![Settings](images/screens/settings.jpg)

## Requirements

- A PS4 with GoldHEN (the app is a homebrew package; the console's firmware and saves are not touched).

## Getting the package

No release of Playtube X has been published. The package is built by GitHub Actions: open the repository's
**Actions** tab, pick a successful `ci` run of the `dev` branch and download the `playtube-ps4` artifact (a zip that
holds the `.pkg`).

1. Unzip it, copy the `.pkg` to the console (USB drive or FTP) and install it from GoldHEN → Debug Settings →
   Package Installer.
2. Start it from the home screen.

Before installing: back up your saves and settings, never power off the console while a package is installing,
and prefer external storage for testing builds.

## Building

Linux (development): `cmake --preset linux-debug && cmake --build --preset linux-debug`, then
`ctest --preset linux-debug` for the tests.
PS4 package: `scripts/build-ps4.sh` (Docker, with the open-source OpenOrbis toolchain and the PS4 libraries of the
upstream project's `deps` release).

## Licence and source

Playtube X, like Playtube, is free software under the GNU General Public License v3.0 (see [LICENSE](LICENSE)). The
original work is by LowganDev and its contributors. It is built with third-party components under their own licences,
listed in [THIRD_PARTY_LICENSES](THIRD_PARTY_LICENSES).
