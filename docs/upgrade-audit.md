# Upgrade audit: a player's data and our old copies (Revenge Rebuild)

What an upgrade to 1.1.0 does with everything a player has from 1.0.0 to 1.0.3. No player loses a save; no old copy
of ours is left where we can tell it is ours; when in doubt, the data is kept.

## 1. Where a player's data lives

The player's folder is `BattleTech/Revenge Rebuild` in SDL's per-user folder, in every release:
`%APPDATA%\BattleTech\Revenge Rebuild\`, `~/Library/Application Support/BattleTech/Revenge Rebuild/`,
`~/.local/share/BattleTech/Revenge Rebuild/`. It holds:

- **saves:** `SAVEGAME.DAT`;
- **settings and keys:** `settings.txt`;
- **the log:** `revenge.log`;
- **the setup's record:** `setup.txt`;
- **up to 1.0.3:** the setup's copy of the game, `install/`.

The game writes only `settings.txt` and `SAVEGAME.DAT` (every trace run's save folder). A file it reads is the save
folder's copy, else the game copy's (src/SDL/game_paths.h). Its first write copies the game copy's file into the
save folder first. So the original's own `SAVEGAME.DAT` (and its `MEDIA.CFG`, `SCRIPT.CFG`) in a copy is played on,
and lands in the save folder at the first save. `REVENGE.CFG` beside the program is written only by a player, and
read; it stays across a folder update (`SetupHost_Stay`). 1.1.0 moves the setup's `install/` from the player's
folder into the game's folder, once, while it is in use and marked (`revenge-install.txt`).

## 2. Install kinds

Saves are in the player's folder in every row, and no install, update or uninstall touches it. The update's backup
copies `settings.txt` and `SAVEGAME.DAT` first.

| Install kind | Where the new copy lands | Our old copy removed? |
| --- | --- | --- |
| Setup 1.0.x, for every user, `%ProgramFiles%\Revenge Rebuild` (each with `rebuild-files.sha256`) | By hand: `%ProgramFiles%\BattleTech\Revenge Rebuild`, still for every user. By 1.0.x's in-game update (no `/DIR`): in place; 1.1.0's own update moves it later (`setup_move_dir`). | Yes, by its record (`RemoveOldCopy`), under the one AppId. Files a player added stay. |
| Setup in a chosen folder | The same folder. | Inno's own files only. |
| zip, tar.gz | In place, by the folder update; `install/`, the marks and `REVENGE.CFG` stay. The update refuses a folder holding files its record doesn't name. | A player's own unzip of an older zip has no mark and stays: the notes say so. |
| Mac app (dmg, flat in every release) | In place, by the in-game update; at the next plain start it moves into `/Applications/BattleTech/Revenge Rebuild/`. | Moved, not copied. A player who downloads the new dmg and drags the app beside the old one keeps both (as mw1r's gap 2: kit). |
| AppImage | The file replaced in place. | The one replaced. |
| Launcher-installed | The launcher's. | The launcher's. |

## 3. Gaps

1. **The original's save in a copy the setup made (fixed).** A DOS folder the setup copied into `install/` brings
   its `SAVEGAME.DAT`. That save is played on through the read-through, but until the player saves once in the
   Rebuild it lives only in `install/`. A GAME FILES repick, a launcher's setup or the uninstaller's "also remove the
   copy" then takes it away. From 1.1.0, `setup::carry_save` (src/Setup/Setup.h) copies it into the player's folder:
   - at every start, from the copy in use, before that start's setup can replace a copy, and again for a copy picked
     at that start;
   - only when the player's folder has no `SAVEGAME.DAT` (any case), and never the blank one 1.00 ships (25,024
     bytes, nearly all zero): carrying that would hide a played save in a copy picked later;
   - written beside as `SAVEGAME.DAT.part`, its SHA-256 checked, then renamed into place;
   - never removed from the copy, which stays as it was;
   - a log line when copied, when the copy's own differs from the player's (both kept), or when it failed (tried
     again at the next start).
   Play is unchanged: the save folder's copy already won every read. `MEDIA.CFG` and `SCRIPT.CFG` (the original's
   sound and script settings) are not carried: the game never writes them, and they stay with the copy they describe.
2. **A Mac app left beside a dragged-in new one (open, kit).** As mw1r's gap 2.
3. **Checked, no gap:** an update or reinstall never writes the stock `SAVEGAME.DAT` over a save. The save folder's
   copy wins every read, the game never writes into a copy, and a new setup goes only into a new folder or replaces
   our own marked one.

## The MW3 audit's checks

1. Files made from the original following it: not applicable. Nothing is converted; every read falls through to the
   copy where it is.
2. Folders written inside an all-users `{app}`: only `install/` (users-modify, uninsneveruninstall). The game writes
   nothing there.
3. The update's backup: done; both files the game writes.
4. Old defaults: done; `RemoveOldCopy` by record, one AppId.
5. Player-placed files: done; their own copy is read in place, and `REVENGE.CFG` stays.
6. The DOS saves: found and fixed (gap 1). An update, a reinstall or a repick never writes the stock file over a
   save: the game never writes into a copy. But a repick, a launcher's setup or the uninstaller can take away a copy
   holding the original's save; it is now carried first.

## 4. Tests

- `setup.recipe` (tests/setup_test.cpp, `carried`), on stand-in bytes:
  - a save copied byte for byte, the copy's left as it was, no `.part` left;
  - the same save again: nothing;
  - never over the player's own save, in any case on disk;
  - any case in the copy;
  - no game folder, no save, or the player's folder itself: nothing;
  - with `REVENGE_GAME`, the 1990 copy's blank save is not carried.
- Breaks: writing over the player's save fails 3 checks; carrying the blank one fails 1.
- The real program: a `--setup` start whose remembered copy (our mark, the 1990 files linked, a played save from
  stage 5) carries the save byte for byte with its log line; a second start does nothing.
- At the gate: each kind's upgrade from 1.0.3 with a real save.
