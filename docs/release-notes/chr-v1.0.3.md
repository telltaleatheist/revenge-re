**Revenge Rebuild** is a fan rebuild of BattleTech: The Crescent Hawks'
Revenge (1990, the DOS game by Westwood Associates, published by Infocom) for
today's Windows, macOS and Linux. It is built on
[Elthial's Crescent Hawks' Revenge SDL port](https://github.com/Elthial/Crescent-Hawks-Revenge-sdl-port),
the readable reconstruction of the original program, whose research and code
it continues. It is not an emulator and not a patched copy. It is unofficial
and free, and not affiliated with or endorsed by any holder of rights in the
game.

**On Windows, 1.0.0 to 1.0.2 couldn't start once set up; 1.0.3 fixes that.**
It also fixes updating a Linux folder copy, and takes the close button off
the setup menu's hint.

## New in 1.0.3

- **The game starts on Windows.** In 1.0.0, 1.0.1 and 1.0.2, a Windows copy
  closed at once after its setup, with "REVENGE.EXE: can't be opened" in its
  log: the folder the setup chose for the game's files was lost on the way
  to the game. It now reaches it. macOS and Linux weren't affected.
- **Updating a Linux folder copy works.** A copy unpacked from the
  `.tar.gz` could update itself from the setup menu, but the new `chr` lost
  its permission to run, so the game didn't start again. The update now
  keeps it, and checks it before starting the game again. The AppImage
  wasn't affected.
- **The SETUP hint has no close button.** The small hint in the corner
  showed a × that couldn't be clicked in the game. It now has none: it fades
  away by itself, and every click is the game's.

## New in 1.0.2

- **One look in every game.** The setup window and the setup menu over the
  game now have the BattleTech launcher's look and colours, the same in each
  of the rebuilt games, in place of this game's own gold.
- **The game's medallion as its badge.** The round hawk, sword and crescent
  medallion the launcher shows for this game now sits beside the title in the
  setup window and the menu, in its own shape.
- **The mouse pointer shows over the setup menu.** The game hides the pointer
  while it plays, so in 1.0.0 and 1.0.1 there was none over the menu. It now
  shows while the menu is open, and a mouse the game had captured is set free;
  both go back to how they were when the game goes on.
- **The note about the menu's keys no longer goes blank.** After switching to
  or from full screen, the small note in the corner could show an empty box;
  it now keeps its words.

## Updating

- **Installed through the BattleTech launcher:** the launcher brings 1.0.3
  itself, with its own update.
- **Windows Setup or zip copies of 1.0.0 to 1.0.2, installed by hand:
  download 1.0.3 by hand, once.** Those copies couldn't start the game
  (above), so their setup menu can't update them. Run the new Setup, or
  unpack the new zip over the old folder or into a new one. Your saves and
  settings are in your own folder, not the program's, so nothing is lost.
- **macOS, and the Linux AppImage:** take 1.0.3 from the setup menu:
  UPDATES, then UPDATE NOW. Your saves and settings are backed up first.
- **Linux folder (tar.gz) copies of 1.0.0 to 1.0.2:** after updating from
  the menu, run `chmod +x chr` once in the game's folder, or download 1.0.3
  by hand. From 1.0.3 on, the update keeps the permission itself.

## Downloads

- **Windows (64-bit):** `CHR-Rebuild-chr-v1.0.3-Setup.exe` installs it with a
  Start-menu shortcut. `CHR-Rebuild-chr-v1.0.3-win64.zip` is the same program
  to unpack anywhere and run `chr.exe`. Neither is signed, so Windows may warn
  first: choose "More info", then "Run anyway".
- **macOS 12 or later (Apple silicon and Intel):**
  `CHR-Rebuild-chr-v1.0.3-mac.dmg`. Open it and drag Revenge Rebuild to
  Applications. The app is signed and notarized, so it opens like any other
  app.
- **Linux (x86-64):** `CHR-Rebuild-chr-v1.0.3-x86_64.AppImage`: make it
  executable and run it. If it doesn't start, your system may lack FUSE 2
  (the `libfuse2` package). `CHR-Rebuild-chr-v1.0.3-linux-x86_64.tar.gz` is
  the same program as a plain archive, to unpack and run as `./chr`.
- **`SHA256SUMS`** lists every file's SHA-256.

## Bring your own copy of the game

None of the game's files are in these downloads. The game plays the US DOS
release 1.00, and the first start gets it ready by itself, in a small window:

- **A copy found on your computer** is checked and set up at once in the
  rebuild's own folder, with no question asked. Your copy is never changed.
  If the check finds files missing, damaged or unlike the ones this project
  knows, it shows you what is wrong first.
- **With no copy found**, the download of release 1.00 starts at once, from
  the Internet Archive, by the BattleTech launcher's own list. The list is
  used only when its signature checks, and the download only when it is
  exactly the file the list names; a download that breaks off goes on from
  where it stopped. CANCEL and USE MY OWN COPY INSTEAD are there while it
  runs.
- **If the download fails, is cancelled, or can't be had**, the setup window
  opens for you to pick your own copy: its REVENGE.EXE, any file in its
  folder, or the archive it came in.

The BattleTech launcher can install, set up and start the game too.

## Not yet played or heard by a person

Automated tests and recorded runs check these, but nobody has gone through
them yet:

- The whole campaign, from start to end. Recorded runs match the original
  through the tenth battle; the battles after it haven't been compared yet.
- The UPGRADES switches over a whole campaign. Each is checked by its own
  recorded run or tests.
- Updating this game from the setup menu. The same updater has updated the
  Inception rebuild from one release to the next, on Windows (Setup and zip),
  on macOS and with the Linux AppImage. A Linux folder copy's update is new
  in this release's kit and has been checked by its tests.
- The setup menu and its mouse pointer on a real screen. They were tested on
  hidden windows.
- The Linux packages, which are built and smoke-tested automatically.
- The Intel half of the Mac package. Its checks ran under Rosetta, not on a
  real Intel Mac.
- Setting the game up on the launcher's screens, and the download on the
  setup screen. They have been tested with the launcher's own file and with a
  test list, not yet by a player.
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
