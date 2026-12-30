# Playtube X: architecture and roadmap

Read [INSPECTION.md](INSPECTION.md) first.

## Architecture rules

- Keep the existing layers. New code goes where its kind already lives: views in `src/ui`, screens in `src/app/shell`, media handling in `src/player`, file and data logic in `src/app`.
- Extend what exists (`Theme`, `HomeRow`, `EngineOptions`, the profile folders, the queue and repeat modes) instead of adding parallel systems.
- New settings keep the current defaults, and old `settings.json` files must still load.
- No new library without checking that it builds with OpenOrbis.
- Playback hardening stays on for local files too (`access-references=no`, `load-unsafe-playlists=no`), and paths are checked as downloads and updates are.
- One small commit per change, with what was and was not tested in the message.

## Stages

Each stage ends with a package that builds and a short test on the console.

### 0. Verification (in progress)

Measured on GitHub Actions at commit `97dbb41`:

- PS4 package: builds (artifact `playtube-ps4`). Fuzz: passes.
- Linux debug: builds, 12 of 13 tests pass. `ui_shell` fails only on `settings_accent.png`, because the new accent changes that screen.
- Linux ASan: builds, no test verdict. The workflow matrix cancels it when the debug job fails.

Remaining:

1. Replace `tests/ui/references/shell/settings_accent.png`. From the browser: download the `ui-out-linux-debug` artifact of the latest run, look at `shell/settings_accent.png` (the new choice must not be cut off or overlap anything), then upload it to that folder on `dev` with Add file, Upload files.
2. Read the ASan result once the debug job passes. `fail-fast: false` on the matrix in `.github/workflows/ci.yml` would always give both results; the automated GitHub connection could not change workflow files.
3. Install the package on the console: start, sign-in, playback, download, settings.

### 1. Theming foundation (started)

Done: `aurora` accent, updater pointed at this fork. Both compile into the package; neither has been tried on a console.

Next: theme presets for background and surface colours (default unchanged), then ring and tab styles from the declared tokens.

### 2. PS5-inspired home

Large backdrop that follows the focused item (`backdropFollowsFocus` is declared), wider spacing, reworked navigation bar, more section types on top of `HomeRow`. Measure frame time on the console after each step. No Sony assets or fonts.

### 3. Player and subtitles

Refreshed control layout. Subtitle size and a background box already exist (`EngineOptions::subtitleScale`, `subtitleBackground`). Missing: colour, outline and position, through libmpv's `sub-color`, `sub-border-color`, `sub-border-size` and `sub-pos`. To confirm before writing code (from a reading of the libmpv 0.36 sources): ASS subtitles keep their own colour and outline by default. The background option already sets `sub-border-color`, so an outline colour must not override it.

### 4. Local media library (foundation started)

Done: `src/app/media_files.hpp` lists the folders and playable files of one folder, with unit tests. No screen uses it yet. The PS4 FFmpeg build enables the `file` protocol and a demuxer for every extension it accepts.

Next, a console test: which folders can the app read. USB drives (`/mnt/usb0` to `usb7`) are reportedly outside the app sandbox. Another app reaches them with `sys_sdk_jailbreak()` from GoldHEN_Plugins_SDK (MIT), only while listing or opening a file, then restores the sandbox, because staying out broke access to `/app0` ([their pull request](https://github.com/thcolin/gamepad-media-center-aggregator/pull/112), not verified here).

Then a folder browser and playback of single files through `Engine::load`, then an indexed library with resume through `ProgressStore`.

### 5. Music

Audio-only playback using `EngineOptions::audioOnly`, a now-playing screen, artist and album browsing from file tags, queue and repeat reused. libmpv gives tags through its `metadata` property (current manual, to confirm for 0.36). Cover art is a video track, so a screen that shows it cannot use the `vid=no` of audio-only mode.

### 6. Profiles

Per-profile settings and, if wanted, a picker for profiles that are not tied to a PS4 user.

### 7. Screensaver and backgrounds

Delay and off switch, more styles, user pictures once stage 4 can read them.

### 8. Phone companion (experimental)

A web remote served by the console on the local network, with a pairing code and off by default. Other OpenOrbis apps describe serving HTTP on the local network ([OrbisKit](https://github.com/hiya1985/OrbisKit), [Remote PKG Installer NextGen](https://github.com/AldySan/ps4_remote_pkg_installer_nextgen), not tested here). It still needs a console prototype first. Highest risk, so last.

## Open decisions

- Title ID: keep it (Playtube X replaces Playtube) or choose a new one (both installed, separate data).
- When to rename the app and package from Playtube to Playtube X.
- Where crash reports should go. Today they go to the upstream project.
- USB access: leave the app sandbox for short moments as above, or stay inside it and support internal storage only.
- Release version numbers: the updater only offers a version higher than the installed one.
