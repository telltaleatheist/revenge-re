#ifndef REVENGE_SDL_SETUP_HOST_H
#define REVENGE_SDL_SETUP_HOST_H
#include <rekit/sdl/setup_screen.h>
#include <rekit/sdl/update.h>
#include <rekit/update.h>
#include <string>
#include <vector>

/*
 * The program's side of the setup (src/Setup/Setup.h is the recipe): the
 * launcher contract of re-setup-kit (extern/re-setup-kit, DESIGN.md there),
 * the launcher's start options, and the game folder a start plays from.
 * Nothing here is the original's: the DOS game was started from its own
 * folder by hand.
 */


/*
 * Everything the command line asks before the game starts. Returns -1 when
 * the game goes on, else the exit code:
 *
 *   --status                  one JSON line on stdout, nothing written, no window
 *   --setup                   the setup screen, nothing played (0 ready, 1 cancelled, 2 failed)
 *   --setup --describe | --search | --copies | --look PICK | --install PICK [--folder DIR]
 *                             the setup on the launcher's own screens: JSON lines on stdout
 *   --help                    the usage
 *
 * and, for a start that plays, the launcher's options: --windowed, --window
 * WxH, --nosound, --hidden, --write-dir DIR and --ready-file FILE. A start
 * plays from REVENGE_ASSET_DIRECTORY when it is set, or as REVENGE.CFG
 * beside the program says when there is one (a build tree's); else from the
 * folder the setup chose (setup.txt in the player's folder), found, or
 * picked on the setup screen, which is handed to the start directly
 * (SDLHost_SetAssetDirectory) and becomes REVENGE_ASSET_DIRECTORY for the
 * menu.
 */
int SetupHost_Start(int argc, char **argv);
/* The recipe for the kit's setup screen, for a fresh setup of the player's folder `user`
 * (tests/setup_download_test.cpp). */
rekit::sdl::Game SetupHost_KitGame(const std::string &user);
/* Revenge's look on the kit's screens: the setup and the menu over the game (src/SDL/kit_menu.cpp). */
rekit::sdl::Theme SetupHost_Theme();
/* The play log, revenge.log in the player's folder, when this start writes one: a start that plays with no
 * terminal on stderr (a package's, the launcher's) sends stderr there, the last start's kept as revenge.old.log; a
 * terminal start leaves stderr as it is. "" when none. */
std::string SetupHost_LogFile();
/* What this start's clear of earlier Setups' folders (src/Setup/OldInstalls.h) left to say once in the menu's corner:
 * the folders that stayed, and why. "" when none, or when the start didn't clear (a configured folder, a check). */
std::string SetupHost_StartNote();
/* How this program was installed, from where it runs, and the release file an update installs from (the packages
 * tools/build_package.py makes). A build in its tree, or one with no release tag, is never updated. */
rekit::InstallKind SetupHost_InstallKind(std::string *file);
/* Where updates come from and what they keep (src/SDL/kit_menu.cpp): the in-game menu's, and the launcher's
 * --update and --uninstall (the kit's rekit/sdl/update_serve.h, uninstall_serve.h). `kind`: this copy's. */
rekit::sdl::UpdateSource SetupHost_UpdateSource(rekit::InstallKind *kind);
/* What stays in the game's folder across a folder update: the kit's own list and REVENGE.CFG. */
std::vector<std::string> SetupHost_Stay();
/* The game's folder's install/ (rekit::game_location, the kit's DESIGN.md "Where a game lives"): where the setup puts
 * the original's files. The player's folder's install/ when there is no game folder (a development build, a folder
 * holding other files, one this user can't write); why is logged once. */
std::string SetupHost_GameInstall(const std::string &user);
/* Whether a start may move a loose Mac app into its game folder (rekit::sdl::move_loose_mac_app_at_start): only a
 * player's plain start, no words at all (`argc` 1), and a player at it (not `unattended`: the trace harness, an
 * offscreen or dummy video driver). The restart through `open` takes no arguments, so a --setup, CHANGE (--setup
 * --then-play), --hidden or folder start would lose what it was started for, and a run no player is at never moves
 * anything. */
bool SetupHost_MovesLooseApp(int argc, bool unattended);


#endif
