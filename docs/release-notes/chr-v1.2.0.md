**Revenge Rebuild** is a fan rebuild of BattleTech: The Crescent Hawks'
Revenge (1990, the DOS game by Westwood Associates, published by Infocom) for
today's Windows, macOS and Linux. It is built on
[Elthial's Crescent Hawks' Revenge SDL port](https://github.com/Elthial/Crescent-Hawks-Revenge-sdl-port),
the readable reconstruction of the original program, whose research and code
it continues. It is not an emulator and not a patched copy. It is unofficial
and free, and not affiliated with or endorsed by any holder of rights in the
game.

**1.2.0 gives the downloads new, shorter names, tidies away old copies earlier
Setups left behind, and keeps the Setup out of folders holding other files.**

## New in 1.2.0

- **The files have new, shorter names:** `Revenge-v<version>-win64.zip`,
  `Revenge-Setup-v<version>.exe`, `Revenge-v<version>-mac.dmg` and
  `Revenge-v<version>-x86_64.AppImage`. The old names are there too, so earlier
  copies update themselves.
- **The Mac download holds the game's folder.** Open the dmg and drag the
  **Revenge Rebuild** folder to Applications. The app sits in it, and the
  original game's files go beside it, in its `install` folder.
- **Windows: old copies an earlier Setup left behind are cleared.** A Revenge
  Rebuild folder from an earlier Setup that no uninstaller points to any more is
  tidied at the game's start and by the new Setup: only the files the Rebuild
  installed there, each checked against the record of what was installed, are
  removed. Anything else in it, your own files included, stays, and what stayed
  is said once in the menu's corner.
- **The Setup won't install into a folder holding other files,** such as the
  original game's. It takes the folder the game is installed in now, an empty or
  new one, or one already marked as this game's.
- **Windows: the game's log keeps every line.** A message written straight to
  the error stream could write over the lines before it.
- **The SETUP reminder shows at every start,** started from the launcher too,
  for a few seconds in the corner.
- **Started from the launcher, the game shows UPDATE AVAILABLE in its corner
  when the launcher knows of a newer version,** and sends you back to the
  launcher to get it. Started on its own, it keeps its own update check.
- **The game counts its installs and updates.** On its first start after an
  install or an update it sends one request to reverse-engineered.com: the
  game, the version it went from and to, who did it (the game, the launcher, or
  you with a Setup, disk image or zip) and where the files came from. No name,
  account, machine id or path. A line `send_counts = off` in `settings.txt`, in
  your folder, turns it off. Going back to 1.1.x after turning it off: delete
  the `send_counts` line first.

## New in 1.1.1

- **Installed for all users: every account can set the game up, and the
  install folder keeps its permissions.**

## New in 1.1.0

- **The game lives in the BattleTech folder.** The Windows Setup now installs
  for you alone by default, into
  `%LOCALAPPDATA%\Programs\BattleTech\Revenge Rebuild`, without asking for an
  administrator. Choose "for all users" to install into
  `%ProgramFiles%\BattleTech\Revenge Rebuild`, or pick any other folder. On a
  Mac the folder is `/Applications/BattleTech/Revenge Rebuild`, on Linux
  `~/BattleTech/Revenge Rebuild`. The other rebuilt BattleTech games and the
  launcher use the same BattleTech folder.
- **The original game's files sit with the game.** The copy the setup makes of
  your original game now goes into an `install` folder inside the game's own
  folder, not into your personal folder. The copy earlier versions made is
  moved there once, at the first start. If the game's folder can't be written
  to, the copy stays in your personal folder, as before.
- **Your own copy of the original is played where it is.** A copy found on your
  computer, or one you pick, that is already unpacked in a folder is now read
  from that folder and never copied. Nothing is ever written into it. A copy in
  an archive (a `.zip`) is still unpacked into the game's folder.
- **A save from the original game is kept.** If the copy of the original you
  play from holds a save of its own, it is copied into your personal folder
  the first time you start, as long as you have no save of your own yet. The
  copy keeps its save too. So choosing other game files, or removing the
  copy, can no longer take that save away. The empty save the original game
  ships with is never copied.
- **A copy with a file missing isn't played.** If the game files you chose lack
  a file the game needs, the setup window opens and shows what is missing, with
  no PLAY button, instead of starting a game that would stop part way.
- **A copy found at the first start is set up at once**, as these notes always
  said, instead of being shown with an INSTALL button to press.
- **CHANGE starts the game again.** Choosing other game files in the setup menu
  now opens the setup window and then starts the game with the files you chose.
  CANCEL there just closes the game.
- **The Setup:**
  - Only one copy is installed at a time. If the game is installed for all
    users, a Setup run for you alone says so and stops, and the other way
    round. There is one entry in Windows' installed apps.
  - Uninstalling asks whether to remove the original game's files too. The
    answer is No unless you choose Yes, and your saves and settings are never
    removed. No empty folder is left behind.
  - Folder names with letters outside English, such as accented letters, are
    handled correctly.
- **On a Mac, the app moves into its folder by itself.** If you drag Revenge
  Rebuild straight into Applications, the first start you make moves it into
  `/Applications/BattleTech/Revenge Rebuild` (or into the same folder under
  your own Applications, if the main one can't be written to). A start by the
  launcher or for the setup never moves it.
- **A 'Mech goes where the original sent it once its wall is down.** A 'Mech
  ordered to fire on a wall or a building, once that target is destroyed, now
  walks off towards the spot of the last rolling barrage (or the map's top-left
  corner, if none was called since the game was loaded) until it gets a new
  order or meets an enemy, as in the original. Earlier versions sent it along
  its route instead.

## Updating

Your saves and settings are in your personal folder, and no install, update or
uninstall touches them: `%APPDATA%\BattleTech\Revenge Rebuild` on Windows,
`~/Library/Application Support/BattleTech/Revenge Rebuild` on a Mac,
`~/.local/share/BattleTech/Revenge Rebuild` on Linux. An update from the setup
menu backs them up first.

- **Installed through the BattleTech launcher:** the launcher brings 1.2.0
  itself, with its own update.
- **Windows Setup copies:** take 1.2.0 from the setup menu (UPDATES, then UPDATE
  NOW); it updates the copy where it is. Or run the new Setup by hand: a copy in
  the old default folder, `%ProgramFiles%\Revenge Rebuild`, is then moved to
  `%ProgramFiles%\BattleTech\Revenge Rebuild`, still for all users. A copy in a
  folder you picked stays there.
- **Windows zip and Linux tar.gz copies:** take 1.2.0 from the setup menu. The
  original game's files and your `REVENGE.CFG` stay in the folder.
- **If you unpacked an earlier version yourself and now use another copy, you
  can delete the old folder.** Your saves and settings aren't in it.
- **macOS:** take 1.2.0 from the setup menu. At the next start you make, the app
  moves into the BattleTech folder (above). If you download the new dmg and drag
  its Revenge Rebuild folder in instead, drag the old app to the Trash
  afterwards; your saves stay in your personal folder.
- **Linux AppImage:** take 1.2.0 from the setup menu; the file is replaced where
  it is.

## Downloads

- **Windows (64-bit):** `Revenge-Setup-v1.2.0.exe` installs it with a
  Start-menu shortcut. `Revenge-v1.2.0-win64.zip` is the same program to
  unpack anywhere and run `chr.exe`. Neither is signed, so Windows may warn
  first: choose "More info", then "Run anyway".
- **macOS 12 or later (Apple silicon and Intel):** `Revenge-v1.2.0-mac.dmg`.
  Open it and drag the Revenge Rebuild folder to Applications. The app is
  signed and notarized, so it opens like any other app.
- **Linux (x86-64):** `Revenge-v1.2.0-x86_64.AppImage`: make it executable
  and run it. If it doesn't start, your system may lack FUSE 2 (the
  `libfuse2` package). `Revenge-v1.2.0-linux-x86_64.tar.gz` is the same
  program as a plain archive, to unpack and run as `./chr`.
- **The old names** (`CHR-Rebuild-chr-v1.2.0-Setup.exe`, `-win64.zip`,
  `-mac.dmg`, `-x86_64.AppImage`, `-linux-x86_64.tar.gz`) are the same
  programs, for the updates of earlier copies. The old-name Mac image holds
  the app alone, as earlier versions' did.
- **`SHA256SUMS`** lists every file's SHA-256.

## Bring your own copy of the game

None of the game's files are in these downloads. The game plays the US DOS
release 1.00, from your own copy. The first start gets it ready by itself, in
a small window:

- **A copy found on your computer** is checked and set up at once, with no
  question asked. Your copy is never changed. If the check finds files
  missing, damaged or unlike the ones this project knows, it shows you what is
  wrong first.
- **Or you pick your copy** in the setup window: its REVENGE.EXE, any file in
  its folder, or the archive it came in.

The BattleTech launcher can install, set up and start the game too.

## Not yet played or heard by a person

Automated tests and recorded runs check these, but nobody has gone through
them yet:

- The whole campaign, from start to end. Recorded runs match the original
  through the tenth battle. The eleventh, the prison raid, is won in a
  recorded run but not yet compared with the original; the battles after it
  haven't been recorded yet.
- The UPGRADES switches over a whole campaign. Each is checked by its own
  recorded run or tests.
- Moving into the BattleTech folder: the Setup's move of an old default
  install, the first start's move of the original game's files, and the Mac
  app's move. Each was tested on stand-in copies, not yet on a player's
  computer.
- Updating this game from the setup menu. The same updater has updated the
  Inception rebuild from one release to the next, on Windows (Setup and zip),
  on macOS and with the Linux AppImage.
- The setup menu and its mouse pointer on a real screen. They were tested on
  hidden windows.
- The Linux packages, which are built and smoke-tested automatically.
- The Intel half of the Mac package. Its checks ran under Rosetta, not on a
  real Intel Mac.
- Setting the game up on the launcher's screens. It has been tested with the
  launcher's own file, not yet by a player.
- The effects and speech on real speakers. They were checked as recordings,
  not by ear. The music has been listened to.
- The window on a real screen: resized, maximised or in full screen.

Please report anything that looks or sounds wrong.

## Known differences from the original

- **How long a battle message stays up.** The original counted its own
  drawing passes, so on a faster or slower computer a message stayed up for a
  shorter or longer time, and a prompt could be gone before it opened. Here
  it is a fixed time of the game's clock, about 20 seconds: as long as on the
  machine the original was measured on.
- **One battle can wait for ever, as it does in the original.** In the
  campaign's eighth battle the lance's leader can be crippled where it
  stands. The other two keep formation on it, the last enemy never comes, and
  the battle doesn't end. Send one of the other two after the last enemy, but
  only once the nearer enemy is down: sent earlier, it leaves the leader
  alone and the battle is lost. This is kept as the original has it; the
  **Lance pursuit** switch on the UPGRADES page fixes it if you turn it on.
- The music plays on a General MIDI soundfont, not on an MT-32, so its
  instruments are the soundfont's.
- Only the US DOS release 1.00 is known so far. Other releases may differ.
