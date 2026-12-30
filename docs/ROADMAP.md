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

### 0. Verification (next, before more features)

1. Get CI running on the fork and fix what it finds.
2. Regenerate `tests/ui/references/shell/settings_accent.png`.
3. Install the package on the console: start, sign-in, playback, download, settings.

### 1. Theming foundation (started)

Done: `aurora` accent, updater pointed at this fork. Both are unbuilt and untested.

Next: theme presets for background and surface colours (default unchanged), then ring and tab styles from the declared tokens.

### 2. PS5-inspired home

Large backdrop that follows the focused item (`backdropFollowsFocus` is declared), wider spacing, reworked navigation bar, more section types on top of `HomeRow`. Measure frame time on the console after each step. No Sony assets or fonts.

### 3. Player and subtitles

Refreshed control layout. Subtitle colour, outline and position through libmpv's subtitle options, checked against libmpv 0.36 and the project's patch first.

### 4. Local media library

First a console test: which folders can the app read (internal storage, USB). Then a folder browser and playback of single files through `Engine::load`, then an indexed library with resume through `ProgressStore`.

### 5. Music

Audio-only playback using `EngineOptions::audioOnly`, a now-playing screen, artist and album browsing from file tags, queue and repeat reused.

### 6. Profiles

Per-profile settings and, if wanted, a picker for profiles that are not tied to a PS4 user.

### 7. Screensaver and backgrounds

Delay and off switch, more styles, user pictures once stage 4 can read them.

### 8. Phone companion (experimental)

A web remote served by the console on the local network, with a pairing code and off by default. Needs a console prototype first: listening sockets are not proven here. Highest risk, so last.

## Open decisions

- Title ID: keep it (Playtube X replaces Playtube) or choose a new one (both installed, separate data).
- When to rename the app and package from Playtube to Playtube X.
- Where crash reports should go. Today they go to the upstream project.
- Release version numbers: the updater only offers a version higher than the installed one.
