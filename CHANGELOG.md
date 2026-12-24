# Changelog

All notable preservation releases are documented here. This project uses
semantic release numbers for its own reconstructed source and host layer; they
do not identify an original DOS release.

## 1.3.1 - 2026-12-24

- Windows: the Setup writes `chr.exe` last and removes nothing before it, so one
  stopped part way (a shutdown) leaves the old game, which updates again; `data`
  and `licenses` are never emptied, so a player's file in them stays.
- Windows: the uninstaller removes what the packages brought, by name, and keeps
  files the player added to `data`.
- Setting the game up again from an archive keeps the player's files: an added
  one where it was, a changed game file in `kept files` (the kit's
  `player_files.h`). A Mac app that updates itself does the same with files put
  inside it.
- A controller connected or found while setup is at work is opened, so it no
  longer stays dead for the whole setup.
- A and B in the setup and its menu are the ones printed on the controller.
- `chr.exe` has Windows version details.
- Kit abe83a0.

## 1.3.0 - 2026-12-18

- A start screen of about five seconds before the game's first picture names
  the keys that open the setup and the settings menu; any key, click or pad
  button skips it (the kit's `splash_seconds`, 5 by default).
- Windows: an update waits out a file Windows holds for a moment (up to about
  11 seconds) instead of failing, and the update's helper holds none of the
  game's files open.
- Installs and updates check files with the system's own checksum code on the
  Mac and Windows; a Mac update doesn't check its disk image a second time.
- Kit 0c3c338, the 2.5.4 freeze.

## 1.2.0 - 2026-12-01

- Release files named `Revenge-v<X.Y.Z>-<platform>` and
  `Revenge-Setup-v<X.Y.Z>.exe`, with byte copies (and a flat Mac image) under
  the old `CHR-Rebuild-chr-v<X.Y.Z>-<platform>` names released copies ask for
  (`tools/package/old_names.py`); the Mac image holds a `Revenge Rebuild`
  folder with the app in it.
- Earlier Setups' folders no uninstaller points to are cleared at a start the
  setup resolved, and by the Setup (re-setup-kit's
  `docs/plan-old-installs.md`): only files whose SHA-256 matches the release's
  record or the known-files table; what stays is said once in the corner.
- The Setup refuses a folder holding files not this game's.
- Windows: the log keeps every line (stdout and stderr on one appending
  handle).
- Kit 5999343: the SETUP hint at every start; UPDATE AVAILABLE from the
  launcher under `RE_LAUNCHER`.
- Kit 315a45f: the install and update counts (the kit's `docs/counts.md`) to
  reverse-engineered.com/launcher/hit, the signed catalog's address first;
  `send_counts = off` in `settings.txt` sends none (written only when off, so
  an earlier version still reads a default file; RESET SETTINGS keeps it).

## 1.1.1 - 2026-11-29

- An all-users install's setup: with the game folder's `install/` there (the
  Setup's, users-modify), the copy is staged and put in place inside it
  (`rekit::stage_folder`, `rekit::put_in_folder`) and its lock is
  `rekit::fill_lock`, so nothing is written beside it and its rights stay; a
  stopped put-in-place is finished by `check_install` (`rekit::finish_fill`).

## 1.1.0 - 2026-11-29

- The family folder (re-setup-kit's DESIGN.md, "Where a game lives"). The
  Setup installs for this user by default into
  `%LOCALAPPDATA%\Programs\BattleTech\Revenge Rebuild`, or for every user
  into `%ProgramFiles%\BattleTech\Revenge Rebuild`; an earlier install keeps
  its scope, and an interactive run moves the old default
  (`{autopf}\Revenge Rebuild`) by its record. The family root is recorded in
  `battletech-root.txt`.
- The original's files go into the game folder's `install/`
  (`rekit::game_location`); the copy 1.0.x set up in the player's folder is
  moved there once, while it is the one in use. A player's own unpacked copy,
  found or picked, is read where it is and never copied; an archive is still
  unpacked into the game folder.
- The original's save carried: a `SAVEGAME.DAT` in the game files in use (not
  the blank one 1.00 ships) is copied into the player's folder when it has
  none, verified, never over a save and never removed from the copy
  (`setup::carry_save`, docs/upgrade-audit.md gap 1).
- A copy missing a file the game opens is incomplete and never played: the
  setup opens on it with PLAY hidden.
- CHANGE restarts through `--setup --then-play`: the setup screen, then the
  copy chosen; a cancel just ends.
- Setup: one copy per AppId (a run in the other scope is refused while one is
  there), `battletech-root.txt` read as UTF-8, folder paths and the record's
  lines compared and trimmed per character (no ANSI code page), the
  uninstaller's question about `install\` (default No), and no folder left
  holding only the marks.
- A loose Mac app in an Applications folder moves into
  `/Applications/BattleTech/Revenge Rebuild` at a player's plain start only,
  never for `--setup`, `--hidden` or the launcher's asks.
- A unit whose tactical target is the map-cell slot (a destroyed wall or
  building it was firing on) heads for the last rolling barrage's cell, as the
  original does (2D1B:10E1-112B, finding 14); the port took the route.
- An AppImage only when this program runs from it, never through an `APPIMAGE`
  inherited from the launcher.
- re-setup-kit 57e17c8.
- A copy of the game found on this computer at the first start is set up at
  once, as the notes always said, instead of being shown with INSTALL to
  press. The game searched first itself and handed its find to the setup to
  look at, which turned off the setup's own first-start search. That find is
  still shown first when a folder the setup chose before has gone missing.

## 1.0.3 - 2026-11-28

- Windows: a start that played from the folder the setup chose exited at once
  ("REVENGE.EXE: can't be opened"), in 1.0.0 to 1.0.2. `SDL_setenv_unsafe`
  sets the Win32 environment, which the C library's `getenv` in
  `host_config.cpp` never saw. The setup now hands the folder to
  `SDLHost_SetAssetDirectory`, and the setup and host code read the
  environment with `SDL_getenv` (`--write-dir` had the same gap).
- The package's first-run and title smokes start as a player's start does:
  no `REVENGE_ASSET_DIRECTORY`, another working folder, the game only through
  the setup (`docs/RELEASING.md`).
- re-setup-kit 8b639dd. A Linux folder update keeps the program's execute
  bit (the archive's own mode bits) and checks it before the restart; 1.0.0
  to 1.0.2 tar.gz copies need `chmod +x chr` once after updating. The SETUP
  hint has no ×.

## 1.0.2 - 2026-11-28

- re-setup-kit 8dc2e1b. One look in every game: the setup window and the
  setup menu draw with the launcher's look, and the game's Theme gives only
  its header and its badge (`theme()`, `src/SDL/setup_host.cpp`).
- The badge is the launcher's medallion for this game,
  `data/setup/badge.png` (`tools/package/ICONS.md`), drawn in its own shape.
- The menu shows the pointer the game hid and frees a mouse the game had
  captured (relative mode) while it is open; both are put back before the
  game resumes.
- The note about the menu's keys keeps its words after a fullscreen switch.
- `setup_download_test` builds and passes on Windows: a shadowed name
  (C4456) and its catalog's `file:///E:/...` address.

## 1.0.1 - 2026-11-28

- re-setup-kit d094522. Updating a Windows zip copy from the setup menu works
  when the game was started from its own folder: the updater's helper leaves
  the folder before moving it and starts the game in it again. 1.0.0's zip
  copies take 1.0.1 by hand once.
- The start-up update find is a notice in the corner ("UPDATE AVAILABLE
  <version> · press <keys>", `update_notice_seconds` in
  `setup-kit-settings.json`, 15 by default), not a prompt over the game.
- The log follows an update: the download and its source, the signed sums
  checked, the swap, and the next start's finished A to B.
- A folder copy at a drive's top says up front that it can't update itself.

## 1.0.0 packages (chr-v1.0.0) - 2026-11-27

- The setup, from re-setup-kit: a copy of the game is known by REVENGE.EXE
  (the US DOS release 1.00) and its files by size and SHA-256, and is copied
  into the player's own folder from a folder or the archive it came in.
- The BattleTech launcher's contract: `--status`, `--setup` and its served
  asks, and the start options (`--windowed`, `--window`, `--nosound`,
  `--hidden`, `--write-dir`, `--ready-file`).
- Packages for Windows (zip and installer), macOS (universal dmg) and Linux
  (AppImage and tarball) from `tools/build_package.py`, with `SHA256SUMS`; the program is
  named `chr` in them. Replaces the minimal Windows runtime package
  (`Build.ps1 -Package`).

## 1.0.0 - 2026-10-02

- Established the first standalone preservation snapshot.
- Added the C17 reconstruction, self-contained evidence and verification tests.
- Added the SDL3 replacement for DOS, BIOS and hardware boundaries.
- Added a statically linked Windows runtime package that requires user-supplied
  original game data.
- Declared Windows x64 as the only validated v1.0 host platform.
