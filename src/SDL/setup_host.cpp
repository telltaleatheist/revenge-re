#include "setup_host.h"

#include "Setup/FileCheck.h"
#include "Setup/OldInstalls.h"
#include "Setup/Setup.h"

#include "game_paths.h"
#include "host_config.h"
#include "kit_menu.h"
#include "kit_menu.h"

#include <rekit/family_root.h>
#include <rekit/files.h>
#include <rekit/game_folder.h>
#include <rekit/game_location.h>
#include <rekit/old_install.h>
#include <rekit/program_record.h>
#include <rekit/sdl/pickers.h>
#include <rekit/sdl/setup_screen.h>
#include <rekit/sdl/setup_serve.h>
#include <rekit/sdl/uninstall_serve.h>
#include <rekit/sdl/update.h>
#include <rekit/sdl/update_serve.h>
#include <rekit/sources.h>
#include <rekit/status.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <io.h>
#define REVENGE_STDERR_IS_TERMINAL() (_isatty(_fileno(stderr)) != 0)
#else
#include <unistd.h>
#define REVENGE_STDERR_IS_TERMINAL() (isatty(fileno(stderr)) != 0)
#endif

#ifndef CHR_VERSION
#define CHR_VERSION "development"
#endif

namespace fs = std::filesystem;
namespace setup = chr::setup;

namespace
{

// A path from UTF-8 (fs::u8path is deprecated in C++20).
fs::path utf8_path(const std::string &s)
{
    return fs::path(std::u8string(s.begin(), s.end()));
}

// The release's file an install of this kind updates from (tools/build_package.py names them; the kit's DESIGN.md,
// Release file names): Revenge-v<X.Y.Z>-<platform>, Revenge-Setup-v<X.Y.Z>.exe. The signed catalog's "files" win over
// these.
std::string release_file(rekit::InstallKind kind)
{
    using K = rekit::InstallKind;
    switch (kind)
    {
    case K::kWindowsSetupUser:
    case K::kWindowsSetupMachine: return "Revenge-Setup-v{version}.exe";
    case K::kMacApp: return "Revenge-v{version}-mac.dmg";
    case K::kAppImage: return "Revenge-v{version}-x86_64.AppImage";
#if defined(_WIN32)
    case K::kFolder: return "Revenge-v{version}-win64.zip";
#else
    case K::kFolder: return "Revenge-v{version}-linux-x86_64.tar.gz";
#endif
    default: return "";
    }
}

std::string program_dir()
{
    const char *base = SDL_GetBasePath();
    return base ? base : "";
}

// SDL_getenv, never std::getenv: on Windows, SDL_setenv_unsafe (apply_play's --write-dir) sets the process's
// environment, and the C library's own copy, taken at start-up, never sees it.
std::string env(const char *name)
{
    const char *v = SDL_getenv(name);
    return v ? v : "";
}

// No player at this run: a hidden or scripted one (--hidden, an offscreen or dummy video driver, the trace harness).
// No picker, message box or window that takes focus ever opens then.
bool unattended()
{
    if (!env("REVENGE_HARNESS_SCRIPT").empty()) return true;
    const char *driver = SDL_GetHint(SDL_HINT_VIDEO_DRIVER);
    return driver && (!std::strcmp(driver, "offscreen") || !std::strcmp(driver, "dummy"));
}

// The game folder a start uses first: REVENGE_ASSET_DIRECTORY, else the one the setup chose.
std::string remembered(const std::string &user)
{
    const std::string configured = env("REVENGE_ASSET_DIRECTORY");
    return configured.empty() ? setup::remembered_folder(user) : configured;
}

// The program's file name as the player knows it: "chr" in a package, "Revenge" in a build tree. An AppImage starts it
// through its AppRun link, which is not a name the player knows: that is chr too.
std::string program_name(const char *argv0)
{
    std::string name = argv0 ? std::filesystem::path(argv0).filename().string() : "chr";
    if (name.size() > 4 && (name.ends_with(".exe") || name.ends_with(".EXE"))) name.resize(name.size() - 4);
    return name.empty() || name == "AppRun" ? "chr" : name;
}

void usage(std::FILE *to, const std::string &name)
{
    std::fprintf(to,
        "Usage: %s [--windowed] [--window WxH] [--nosound] [--hidden] [--write-dir DIRECTORY] [--ready-file FILE]\n"
        "       %s --status | --setup | --setup --then-play | --version | --help\n"
        "       %s --setup --describe | --search | --copies | --look PICK | --install PICK [--folder DIRECTORY]\n"
        "       %s --update --to TAG | --uninstall [--remove-saves]\n"
        "Plays The Crescent Hawks' Revenge from your own copy of the DOS game. With no copy set up it opens the\n"
        "setup: pick your copy, its folder or the archive it came in, and it is copied beside the saves. --status\n"
        "prints what is found as JSON; --setup only sets the game up, with more words as the launcher asks it;\n"
        "--setup --then-play (the menu's CHANGE) sets it up, then plays the copy chosen. --update and --uninstall\n"
        "update or remove this copy as the launcher asks, with no window; the saves stay without --remove-saves.\n",
        name.c_str(), name.c_str(), name.c_str(), name.c_str());
}

// The launcher's start options (rekit::kPlayOptions).
struct PlayOptions
{
    int width = 0, height = 0;  // --window WxH
    bool nosound = false, hidden = false;
    std::string write_dir, ready_file;
};
PlayOptions play;
bool window_sized = false, ready_written = false;

// "" when the arguments are the launcher's options, else what is wrong with them.
std::string parse_play(const std::vector<std::string> &args, PlayOptions *o)
{
    for (size_t i = 0; i < args.size(); ++i)
    {
        const std::string &a = args[i];
        const auto value = [&](std::string *out)
        {
            if (i + 1 >= args.size() || args[i + 1].empty()) return false;
            *out = args[++i];
            return true;
        };
        if (a == "--windowed") continue;  // the game always plays in a window
        if (a == "--nosound") o->nosound = true;
        else if (a == "--hidden") o->hidden = true;
        else if (a == "--write-dir")
        {
            if (!value(&o->write_dir)) return "--write-dir needs a folder";
        }
        else if (a == "--ready-file")
        {
            if (!value(&o->ready_file)) return "--ready-file needs a file";
        }
        else if (a == "--window")
        {
            std::string size;
            char x = 0, rest = 0;
            if (!value(&size) || std::sscanf(size.c_str(), "%d%c%d%c", &o->width, &x, &o->height, &rest) != 3 ||
                (x != 'x' && x != 'X') || o->width < 320 || o->height < 200 || o->width > 16384 || o->height > 16384)
                return "--window needs a size, WxH, at least 320x200";
        }
        else
            return "unknown option " + a;
    }
    return "";
}

// The options SDL and the game read from the environment and hints, before either starts.
void apply_play(const PlayOptions &o)
{
    if (!o.write_dir.empty()) SDL_setenv_unsafe("REVENGE_SAVE_DIRECTORY", o.write_dir.c_str(), 1);
    if (o.nosound) SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    if (o.hidden) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
  // A run no player is at never takes the foreground on macOS.
    if (unattended()) SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
}

// The window's size and the ready file, on the game window's first showing: watched among SDL's events, so the game's
// own window code is left as it is.
bool SDLCALL watch_window(void *, SDL_Event *event)
{
    if (event->type != SDL_EVENT_WINDOW_SHOWN && event->type != SDL_EVENT_WINDOW_EXPOSED) return true;
    if (play.width > 0 && !window_sized)
    {
        window_sized = true;  // first: setting the size sends events of its own
        if (SDL_Window *window = SDL_GetWindowFromID(event->window.windowID)) SDL_SetWindowSize(window, play.width, play.height);
    }
    if (!play.ready_file.empty() && !ready_written)
    {
        ready_written = true;
        std::ofstream(play.ready_file) << "ready\n";
    }
    return true;
}

void watch_for_play()
{
    if (play.width <= 0 && play.ready_file.empty()) return;
  // The event queue started here stays up through the game's own SDL_Init, which counts it again.
    if (SDL_InitSubSystem(SDL_INIT_EVENTS)) SDL_AddEventWatch(watch_window, nullptr);
}

std::string json_text(const std::string &s)
{
    std::string o;
    for (char c : s)
    {
        if (c == '"' || c == '\\') o += '\\', o += c;
        else if (static_cast<unsigned char>(c) < 0x20)
        {
            char b[8];
            std::snprintf(b, sizeof(b), "\\u%04x", static_cast<unsigned char>(c));
            o += b;
        }
        else o += c;
    }
    return o;
}

void say_error(bool setup_only, const std::string &why)
{
    std::fprintf(stderr, "setup: %s\n", why.c_str());
    if (setup_only) std::printf("{\"error\": \"%s\"}\n", json_text(why).c_str()), std::fflush(stdout);
}

// A file check's one line, in the log (stderr). "" nothing was amiss; else what the player is told.
std::string say_files(const setup::FilesReport &r)
{
    std::fprintf(stderr, "setup: %s\n", setup::files_log(r).c_str());
    return setup::files_note(r);
}

// The words for a find: which REVENGE.EXE it holds, and what is amiss with its files.
std::string describe(const rekit::Found &f)
{
    const std::string which = f.version.empty() ? "" : " (" + f.version + ")";
    const setup::FilesReport report = setup::check_found(f);
    say_files(report);
    if (const std::string files = setup::files_pick_note(report); !files.empty())
        return std::string(setup::kTitle) + which + ". " + files;
    return std::string(f.on_disk ? "An installed copy of " : "A download of ") + setup::kTitle + which + ".";
}

// Revenge on the kit's screens: its title and the rebuild's own badge (data/setup/badge.png;
// tools/package/ICONS.md). The look is the kit's, the same in every game (re-kit one_look). Nothing in it is the
// original game's.
rekit::sdl::Theme theme()
{
    rekit::sdl::Theme t;
    t.header = "BATTLETECH: THE CRESCENT HAWKS' REVENGE";
    const char *data = GamePaths_DataDirectory();
    std::error_code ec;
    if (data)
    {
        const std::filesystem::path badge = std::filesystem::path(data) / "setup" / "badge.png";
        if (std::filesystem::is_regular_file(badge, ec)) t.badge = badge.string();
    }
    return t;
}

// A copy installed in a plain folder is used where it is, never copied (the kit's Game::in_place, its DESIGN.md, A
// player's own copy is read where it is): its folder, or "" for what is copied into the game's folder (an archive, a
// disc image). The game never writes into it: everything it writes goes to the player's folder (game_paths.h).
std::string in_place(const rekit::Found &f)
{
    if (f.kind != rekit::Found::kInstall || !f.on_disk || !f.steps.empty()) return "";
    std::error_code ec;
    fs::path from = f.root.empty() ? utf8_path(f.path) : (utf8_path(f.path) / f.root).lexically_normal();
    if (from.filename().empty()) from = from.parent_path();  // a root ending '/'
    return (fs::is_directory(from, ec) ? from : from.parent_path()).string();
}

// The recipe for the kit's setup, on its screen or on the launcher's (`served`). `in_use`: the game folder in use, ""
// none.
rekit::sdl::Game kit_game(const std::string &user, const std::string &in_use, bool served)
{
    rekit::sdl::Game g;
    g.id = setup::kId, g.title = setup::kTitle, g.folder_key = setup::kFolderKey, g.folder_name = setup::kFolderName;
    g.program = "REVENGE.EXE";
    g.rules = setup::rules(), g.hints = setup::hints();
    // A fresh setup searches this computer first and offers the catalog's download only when it finds no copy.
    g.original_catalogs.assign(std::begin(setup::kOriginalCatalogs), std::end(setup::kOriginalCatalogs));
    g.catalog_keys = { setup::kCatalogKey }, g.original_key = setup::kId;
    g.version = setup::build_tag();
    const std::string pdir = program_dir();
    g.search = [user, pdir, in_use, served]
    {
        bool s = false;
        if (in_use.empty())
        {
            const std::string found = setup::find_install("", user, pdir, &s, SetupHost_GameInstall(user));
            return found.empty() ? setup::find_download() : found;
        }
    // Choosing again: another copy than the one in use, or the player's own. But for the launcher a ready one of the
    // player's own is the answer while the one in use can't be played: its look finds that in place, and it is used.
        const std::string own = SetupHost_GameInstall(user);
        if (served && setup::check_install(in_use).state != rekit::Status::kReady &&
            setup::check_install(own).state == rekit::Status::kReady)
            return own;
        return setup::find_other_install({ in_use, own }, user, pdir);
    };
    g.describe = describe;
    // A copy found on this computer is shown before it is used when its files are missing, damaged or not the
    // editions this program knows, or its REVENGE.EXE is not one it knows.
    g.asks_first = [](const rekit::Found &f)
    { return f.version.empty() || !setup::check_found(f).all_known(); };
    g.recognise = setup::recognise;
    // One rule for the screen's words, the launcher's --look and the install: the kit uses such a copy as it is, and
    // g.install below only ever copies.
    g.in_place = in_place;
    g.install = [](const rekit::Found &f, const std::string &out, const std::string &, const rekit::sdl::ProgressFn &progress)
    {
        const setup::Installed r = setup::install(f, out, [&](double at, const std::string &file)
            { return progress(rekit::sdl::Progress{ "Copying the game files", at, file, "" }); });
        rekit::sdl::InstallResult o;
        o.ok = r.ok, o.cancelled = r.cancelled, o.install_dir = r.dir;
        o.summary = r.ok  ? std::string(setup::kTitle) + " is set up: " + std::to_string(r.files) + " files copied into " + r.dir + "."
            : r.cancelled ? "Stopped. Nothing was changed."
                          : "Nothing was copied: " + r.error;
        // Shown before the setup ends (BT-244); the kit adds them to the served summary.
        if (r.ok)
            if (const std::string files = setup::files_note(setup::check_folder(r.dir)); !files.empty()) o.warnings.push_back(files);
        return o;
    };
  // --copies: every copy on this computer. (--add and --first-run have no hook: a DOS copy has no disc to add from,
  // and the story's import is made by the first start that plays.)
    g.copies = [user, pdir](const rekit::sdl::SetupOptions &o)
    { return setup::copies(o.in_use, user, pdir); };
    return g;
}

// The kit's screen: the find offered or looked for, copied in, the game's folder (or "").
std::string run_screen(bool setup_only, const std::string &found, bool searched, const std::string &user, int *exit)
{
    const rekit::sdl::Game g = kit_game(user, searched ? std::string() : found, false);
    rekit::sdl::SetupOptions o;
    o.hidden = unattended();
    o.user_folder = user, o.default_out = SetupHost_GameInstall(user), o.program_dir = program_dir();
    o.log = [](const std::string &line)
    { std::fprintf(stderr, "setup: %s\n", line.c_str()); };
    // Found by the search. A first start (no game folder given or chosen yet) leaves it to the kit's own first-start
    // search, which sets that copy up at once; after a chosen folder went missing, it is offered, to copy in or pass over.
    if (searched)
    {
        if (!remembered(user).empty()) o.look_first = found;
    }
    else if (!found.empty())
    {
        o.in_use = found, o.play_button = !setup_only && setup::check_install(found).state == rekit::Status::kReady;
        const std::string files = say_files(setup::check_folder(found));
        if (!files.empty()) o.notice = "The files in use: " + files;
        o.same_words = "Those are the files in use. Pick another copy.";
    }
    const rekit::sdl::SetupResult r = rekit::sdl::run_setup(g, theme(), o);
    *exit = r.exit;
    if (r.exit == rekit::kSetupFailed) say_error(setup_only, r.error);
    return r.exit == rekit::kSetupReady ? r.install_dir : std::string();
}

// A test's stand-in for the player's pick: walked by the kit, with no screen; a plain folder is used where it is, an
// archive copied into the game's folder. "" with `why` when not.
std::string take_copy(const std::string &picked, const std::string &user, std::string *why)
{
    const rekit::Found f = rekit::find_source(picked, setup::rules());
    std::fprintf(stderr, "setup: looked at %s: %s\n", picked.c_str(),
        f.kind == rekit::Found::kNothing ? "nothing" : f.version.c_str());
    if (f.kind != rekit::Found::kInstall)
    {
        *why = setup::recognise(picked);
        if (why->empty()) *why = "No copy of " + std::string(setup::kTitle) + " this program knows was found in " + picked + ".";
        return "";
    }
    say_files(setup::check_found(f));
    if (const std::string own = in_place(f); !own.empty())
    {
        std::fprintf(stderr, "setup: your copy is read where it is: %s\n", own.c_str());
        return own;
    }
    const setup::Installed r = setup::install(f, SetupHost_GameInstall(user));
    if (!r.ok)
    {
        *why = r.error;
        return "";
    }
    std::fprintf(stderr, "setup: copied %d files into %s\n", r.files, r.dir.c_str());
    return r.dir;
}

// A test's hook without the test's own player's folder: why it is refused, else "".
std::string hook_without_folder()
{
    if (!env("REVENGE_SAVE_DIRECTORY").empty()) return "";
    for (const char *hook : { "REVENGE_SETUP_PICK", "REKIT_SETUP_GO" })
        if (!env(hook).empty())
            return std::string(hook) + " is a test's, so it needs REVENGE_SAVE_DIRECTORY to name the test's own folder. Nothing was done.";
    return "";
}

// What is wrong with a served ask's arguments, else "". The kit passes over arguments it doesn't know, and would
// install into the default folder for a --folder without its folder. A verb not listed here is told what the kit would
// say, "not a setup this game answers" (exit 2).
std::string wrong_ask(const std::vector<std::string> &args)
{
    const std::string &ask = args[0];
    const size_t n = args.size();
    // A verb this game doesn't serve (--shared, --add and --first-run, whose hooks it doesn't set, or one a later
    // launcher asks) gets the kit's answer here, before anything is looked for or written: not even the game folder's
    // write probe (rekit::game_location).
    bool known = false;
    for (const char *verb : { "--describe", "--search", "--copies", "--look", "--install" })
        known = known || ask == verb;
    if (!known) return "not a setup this game answers";
    if (ask == "--describe" || ask == "--search" || ask == "--copies") return n == 1 ? "" : "--setup " + ask + " takes nothing after it.";
    if (n < 2 || args[1].empty()) return "--setup " + ask + " needs the pick.";
    if (ask != "--install") return n == 2 ? "" : "--setup " + ask + " takes one word after it and nothing more.";
    if (n == 2 || (n == 4 && args[2] == "--folder" && !args[3].empty())) return "";
    return "--setup --install takes the pick, then --folder and a folder or nothing.";
}

// A served ask that isn't answered: its last line and exit.
int refuse_ask(const std::string &why)
{
    rekit::SetupMessage m;
    m.done = true, m.summary = why;
    std::printf("%s\n", rekit::setup_message_json(m).c_str());
    std::fflush(stdout);
    std::fprintf(stderr, "setup: %s\n", why.c_str());
    return rekit::kSetupFailed;
}

// stderr of a served look or install, into setup.log in the player's folder, anew each time: the launcher shows
// nobody what is said there. Left where it is when the file can't be written.
void open_served_log(const std::string &user)
{
    std::error_code ec;
    std::filesystem::create_directories(user, ec);
    const std::string path = (std::filesystem::path(user) / "setup.log").string();
    std::FILE *can = std::fopen(path.c_str(), "w");  // freopen closes a stream it can't open: see first that it can
    if (!can) return;
    std::fclose(can);
    if (std::freopen(path.c_str(), "w", stderr)) std::setvbuf(stderr, nullptr, _IONBF, 0);
}

// The game's folder L (rekit::game_location), "" when none; for the setup's default_out (L/install).
std::string game_folder()
{
    static bool said = false;
    std::string file;
    const rekit::InstallKind kind = SetupHost_InstallKind(&file);
    const std::string self = rekit::self_path();
    std::string program = kind == rekit::InstallKind::kAppImage ? env("APPIMAGE") : self;
    if (kind != rekit::InstallKind::kMacApp && kind != rekit::InstallKind::kAppImage && !self.empty())
        program = utf8_path(self).parent_path().string();
    const bool all_users = kind == rekit::InstallKind::kWindowsSetupMachine;
    const rekit::GameLocation l = rekit::game_location(program, setup::kFolderKey, setup::kFolderName, kind, all_users,
        SetupHost_Stay());
    if (!said) std::fprintf(stderr, "setup: the game's folder: %s (%s)\n", l.folder.empty() ? "none" : l.folder.c_str(), l.why.c_str());
    said = true;
    return l.folder;
}

// The game's folder made ours once the original's files are set up in its install/: its mark, and the family root
// recorded when this folder already sits in one (rekit::may_record_run).
void settle_game_folder(const std::string &install)
{
    const std::string folder = game_folder();
    std::error_code ec;
    if (folder.empty() || install.empty() || !fs::exists(utf8_path(install), ec) ||
        !fs::equivalent(utf8_path(install), utf8_path(folder) / "install", ec))
        return;
    std::string error;  // the kit judges the folder itself and writes its words (rekit/game_folder.h)
    if (!rekit::mark_game_folder(folder, setup::kFolderKey, SetupHost_Stay(), &error))
        std::fprintf(stderr, "setup: %s is not marked as the game's folder: %s\n", folder.c_str(), error.c_str());
    std::string file;
    const bool all_users = SetupHost_InstallKind(&file) == rekit::InstallKind::kWindowsSetupMachine;
    if (rekit::may_record_run(folder, all_users) &&
        !rekit::write_family_root({ utf8_path(folder).parent_path().string(), all_users ? "all" : "user", setup::kId, "" }, &error))
        std::fprintf(stderr, "setup: couldn't record the family folder: %s\n", error.c_str());
}

// Every copy so far was set up in the player's folder's install/. On the first start that has a game folder, that
// copy moves once into the game folder's install/ (the kit's DESIGN.md, Existing installs): only one our setup made
// (its revenge-install.txt), never a player's own copy, and only while it is the one in use (setup.txt names it, or
// nothing does). On the same disk a rename; across disks a copy (its free space checked first), then the old one
// removed; never half moved. setup.txt is pointed at the new place. A copy that can't move is read where it is.
void move_old_install(const std::string &user)
{
    const std::string from = setup::default_install(user), to = SetupHost_GameInstall(user);
    std::error_code ec;
    const fs::path old_dir = utf8_path(from), new_dir = utf8_path(to);
    if (from.empty() || to == from || !fs::is_regular_file(old_dir / setup::kInstallMarker, ec)) return;
    const std::string in_use = setup::remembered_folder(user);
    if (!in_use.empty() && !fs::equivalent(utf8_path(in_use), old_dir, ec)) return;
    if (fs::exists(new_dir, ec) && !fs::is_empty(new_dir, ec))
    {
        std::fprintf(stderr, "setup: the game files stay in %s: %s is already there\n", from.c_str(), to.c_str());
        return;
    }
    fs::remove(new_dir, ec);  // an empty one
    fs::create_directories(new_dir.parent_path(), ec);
    fs::rename(old_dir, new_dir, ec);
    if (ec)
    {  // another disk
        const rekit::CopyResult c = rekit::copy_folder(from, to);
        if (!c.ok)
        {
            std::fprintf(stderr, "setup: the game files are read where they are, %s: %s\n", from.c_str(),
                c.no_space ? "not enough room to move them" : c.error.c_str());
            return;
        }
        fs::remove_all(old_dir, ec);
        if (ec) std::fprintf(stderr, "setup: %s could not be removed after the move (%s)\n", from.c_str(), ec.message().c_str());
    }
    std::fprintf(stderr, "setup: moved the game files from %s into %s\n", from.c_str(), to.c_str());
    if (!in_use.empty() && !setup::remember_folder(user, to))
        std::fprintf(stderr, "setup: couldn't save the game folder in %s\n", setup::kSetupFile);
}

// The original's own save in the game files `game`, carried into the player's folder (setup::carry_save): at every
// start, before this start's setup can replace a copy, and again for a copy picked at it.
void carry_save(const std::string &game, const std::string &user)
{
    const setup::CarriedSave c = setup::carry_save(game, user);
    if (c.kind == setup::CarriedSave::kCopied)
        std::fprintf(stderr, "setup: the original's save %s copied into %s (left there as it was)\n", c.from.c_str(), user.c_str());
    else if (c.kind == setup::CarriedSave::kKept)
        std::fprintf(stderr, "setup: the original's save %s stays there; the game plays yours in %s\n", c.from.c_str(), user.c_str());
    else if (c.kind == setup::CarriedSave::kFailed)
        std::fprintf(stderr, "setup: the original's save %s could not be copied into %s (%s); tried again next start\n",
            c.from.c_str(), user.c_str(), c.why.c_str());
}

void keep_folder(const std::string &user, const std::string &dir)
{
    settle_game_folder(dir);
    if (dir.empty() || setup::remembered_folder(user) == dir) return;
    if (!setup::remember_folder(user, dir))
        std::fprintf(stderr, "setup: couldn't save the game folder in %s\n", setup::kSetupFile);
}

int print_status()
{
    std::fflush(stdout);
    const std::string user = setup::user_folder();
    rekit::Status st = setup::status(remembered(user), user, program_dir(), CHR_VERSION);
  // The files, for a copy that is ready and has nothing else to be said of it.
    if (st.state == rekit::Status::kReady && st.note.empty()) st.note = setup::files_status_note(setup::check_folder(st.where));
    st.setup = rekit::sdl::served_setup(kit_game(user, "", true));  // kServedShared when it answers --shared
    st.play = rekit::kPlayOptions;
    rekit::InstallKind kind;
    const rekit::sdl::UpdateSource src = SetupHost_UpdateSource(&kind);
    st.update = rekit::sdl::served_update(src), st.update_failed = rekit::sdl::update_failed_words(src);
    st.uninstall = rekit::sdl::served_uninstall();
    std::printf("%s\n", rekit::status_json(st).c_str());
    std::fflush(stdout);
    return 0;
}

int serve(const std::vector<std::string> &args)
{
#if !defined(_WIN32)
    std::signal(SIGPIPE, SIG_IGN);  // a launcher that has gone: the work goes on
#endif
    if (const std::string why = wrong_ask(args); !why.empty()) return refuse_ask(why);
    if (const std::string why = hook_without_folder(); !why.empty()) return refuse_ask(why);
    const std::string user = setup::user_folder();
    if (user.empty()) return refuse_ask("There is no folder for the player's files.");
    try
    {
        if (args[0] == "--look" || args[0] == "--install") open_served_log(user);
        const std::string first = remembered(user);
        std::string in_use;
        if (args[0] == "--search" || args[0] == "--copies")
        {
            bool searched = false;
            in_use = setup::find_install(first, user, program_dir(), &searched, SetupHost_GameInstall(user));
            if (searched) in_use.clear();
        }
        rekit::sdl::SetupOptions o;
        o.hidden = true, o.user_folder = user, o.default_out = SetupHost_GameInstall(user), o.program_dir = program_dir();
        o.in_use = args[0] == "--copies" ? in_use : std::string();
        o.log = [](const std::string &line)
        { std::fprintf(stderr, "setup: %s\n", line.c_str()); };
        const rekit::sdl::SetupResult r =
            rekit::sdl::serve_setup(kit_game(user, args[0] == "--search" ? in_use : std::string(), true), o, args);
        keep_folder(user, r.install_dir);
        return r.exit;
    }
    catch (const std::exception &e)
    {
        return refuse_ask(std::string("The setup failed: ") + e.what());
    }
}

// The game folder this start plays from, into `folder`: the remembered one, the player's own install, else the setup
// (the player picks a copy, a folder or an archive, which is copied into the player's folder). `setup_only`: the
// setup whatever is found (--setup). Returns the launcher contract's exit.
int resolve_game(bool setup_only, std::string *folder)
{
    rekit::sdl::unattended() = []
    { return unattended(); };
    if (const std::string why = hook_without_folder(); !why.empty()) return say_error(setup_only, why), rekit::kSetupFailed;
    const std::string user = setup::user_folder();
    bool searched = false;
    const std::string found = setup::find_install(remembered(user), user, program_dir(), &searched, SetupHost_GameInstall(user));
    std::string game;  // a copy with files missing is never played: the setup opens on it
    if (!setup_only && !found.empty() && !searched && setup::check_install(found).state == rekit::Status::kReady) game = found;
    if (const std::string scripted = env("REVENGE_SETUP_PICK"); game.empty() && !scripted.empty())
    {
        std::string why;
        game = take_copy(scripted, user, &why);
        if (game.empty()) return say_error(setup_only, why), rekit::kSetupFailed;
    }
  // A check's hidden screen (REKIT_SETUP_FRAMES, the kit's hooks driving it; still no picker), else none unattended.
    if (game.empty() && unattended() && env("REKIT_SETUP_FRAMES").empty())
    {
        say_error(setup_only, "No copy of " + std::string(setup::kTitle) + " is set up, and no player is at this run.");
        return rekit::kSetupFailed;
    }
    if (game.empty())
    {  // a player is here (or a check): the kit's setup screen
        int exit = rekit::kSetupCancelled;
        game = run_screen(setup_only, found, searched, user, &exit);
        if (game.empty())
        {
            if (exit == rekit::kSetupCancelled) std::fprintf(stderr, "setup: cancelled\n");
            return exit;
        }
    }
    keep_folder(user, game);
    std::fprintf(stderr, "setup: game files %s\n", game.c_str());
    *folder = game;
    return rekit::kSetupReady;
}

std::string play_log;

// A start that plays with a player and no terminal on stderr (a package's, the launcher's): stderr into revenge.log
// in the player's folder, the last start's moved to revenge.old.log first, so two starts are kept at most.
void open_play_log()
{
    if (unattended() || REVENGE_STDERR_IS_TERMINAL()) return;
    const std::string user = setup::user_folder();
    if (user.empty()) return;
    std::error_code ec;
    const std::filesystem::path log = std::filesystem::path(user) / "revenge.log";
    std::filesystem::create_directories(user, ec);
    if (std::filesystem::exists(log, ec)) std::filesystem::rename(log, std::filesystem::path(user) / "revenge.old.log", ec);
    std::FILE *can = std::fopen(log.string().c_str(), "w");  // freopen closes a stream it can't open: see first that it can
    if (!can) return;
    std::fclose(can);
    if (!std::freopen(log.string().c_str(), "w", stderr)) return;
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    play_log = log.string();
}

// A released build's start with a player at it says where this program is, for the BattleTech launcher.
void record_program()
{
    const char *tag = setup::build_tag();
    if (!*tag || unattended()) return;
    rekit::record_program(setup::user_folder(), setup::kId, tag);
}

// The old installs' note for the menu's corner, from this start's clear (SetupHost_StartNote).
std::string &start_note()
{
    static std::string note;
    return note;
}

// Earlier Setups' folders no uninstaller points to (Setup/OldInstalls.h): cleared once, at a start the setup resolved
// and that plays, each result logged. Never the machine's folders in a run that names its own save folder
// (REVENGE_SAVE_DIRECTORY: a test's or a sandbox's) or under any check (RE_KIT_TEST), unless the run names the folders
// too (REVENGE_OLD_INSTALL_FOLDERS, ';' between them: checks' twins).
void clear_old_installs(const std::string &user)
{
    std::vector<std::string> folders;
    if (const std::string all = env("REVENGE_OLD_INSTALL_FOLDERS"); !all.empty())
    {
        for (size_t at = 0; at <= all.size();)
        {
            const size_t end = std::min(all.find(';', at), all.size());
            if (end > at) folders.push_back(all.substr(at, end - at));
            at = end + 1;
        }
    }
    else if (!env("REVENGE_SAVE_DIRECTORY").empty() || !env("RE_KIT_TEST").empty())
    {
        std::fprintf(stderr, "setup: old installs: none looked at (%s names no folders)\n",
                     env("RE_KIT_TEST").empty() ? "a run with its own save folder" : "a check");
        return;
    }
    const std::vector<rekit::OldInstall> results = rekit::clear_old_installs(setup::old_install_game(user, folders), program_dir());
    for (const rekit::OldInstall &r : results)
        std::fprintf(stderr, "setup: %s\n", rekit::old_install_log(r, setup::kFolderName).c_str());
    start_note() = rekit::old_install_note(user, results, setup::kFolderName);
}

// Whether a start already knows its game folder without the setup: REVENGE_ASSET_DIRECTORY, or REVENGE.CFG beside
// the program (src/SDL/host_config.cpp reads them).
bool folder_configured()
{
    if (!env("REVENGE_ASSET_DIRECTORY").empty()) return true;
    std::error_code ec;
    return std::filesystem::is_regular_file(std::filesystem::path(program_dir()) / "REVENGE.CFG", ec);
}

}  // namespace

std::string SetupHost_StartNote()
{
    return start_note();
}

rekit::sdl::Game SetupHost_KitGame(const std::string &user)
{
    return kit_game(user, "", false);
}

rekit::sdl::Theme SetupHost_Theme()
{
    return theme();
}

rekit::InstallKind SetupHost_InstallKind(std::string *file)
{
    std::error_code ec;
    const fs::path self = utf8_path(rekit::self_path());
    const fs::path dir = self.parent_path();
    if (!*setup::build_tag() || self.empty() || fs::is_regular_file(dir / "CMakeCache.txt", ec) ||
        fs::is_regular_file(dir.parent_path() / "CMakeCache.txt", ec))
        return rekit::InstallKind::kDevelopment;
#if defined(__APPLE__)
    if (self.generic_string().find(".app/Contents/MacOS/") != std::string::npos)
        return *file = release_file(rekit::InstallKind::kMacApp), rekit::InstallKind::kMacApp;
    return rekit::InstallKind::kUnknown;
#elif defined(_WIN32)
    // Inno Setup's uninstaller beside the program: the Setup's install, for this user when it is in this user's own
    // programs folder (%LOCALAPPDATA%\Programs, the Setup's choice "only for me"), else for every user.
    if (fs::is_regular_file(dir / "unins000.exe", ec))
    {
        const std::string local = env("LOCALAPPDATA");
        const fs::path mine = local.empty() ? fs::path() : utf8_path(local) / "Programs";
        const std::string at = dir.lexically_normal().generic_string(), base = mine.lexically_normal().generic_string();
        const bool own = !base.empty() && at.size() > base.size() && _strnicmp(at.c_str(), base.c_str(), base.size()) == 0;
        const rekit::InstallKind kind = own ? rekit::InstallKind::kWindowsSetupUser : rekit::InstallKind::kWindowsSetupMachine;
        *file = release_file(kind);
        return kind;
    }
    return *file = release_file(rekit::InstallKind::kFolder), rekit::InstallKind::kFolder;
#else
    // An AppImage only when this program runs from it: rekit::self_path() is $APPIMAGE only under its mount ($APPDIR).
    // A copy the launcher's AppImage starts inherits the launcher's APPIMAGE, and is still the folder it is in.
    if (const std::string appimage = env("APPIMAGE"); !appimage.empty() && self.string() == appimage)
        return *file = release_file(rekit::InstallKind::kAppImage), rekit::InstallKind::kAppImage;
    return *file = release_file(rekit::InstallKind::kFolder), rekit::InstallKind::kFolder;
#endif
}

std::vector<std::string> SetupHost_Stay()
{
    std::vector<std::string> stay = rekit::sdl::UpdateSource().stay;
    stay.push_back("REVENGE.CFG");  // beside the program (host_config.cpp)
    return stay;
}

std::string SetupHost_GameInstall(const std::string &user)
{
    const std::string folder = game_folder();
    if (folder.empty()) return setup::default_install(user);
    // An AppImage's folder in the family folder is the only one not judged by what it holds: one by that name holding
    // other things, not marked as this game's, is never filled.
    std::error_code ec;
    std::string file;
    const fs::path l = utf8_path(folder);
    if (SetupHost_InstallKind(&file) == rekit::InstallKind::kAppImage && fs::exists(l, ec) && !fs::is_empty(l, ec) &&
        !fs::exists(l / rekit::kGameFolderMark, ec))
    {
        static bool said = false;
        if (!said) std::fprintf(stderr, "setup: %s holds other things and is not this game's: the player's folder is used\n", folder.c_str());
        said = true;
        return setup::default_install(user);
    }
    return (l / "install").string();
}

bool SetupHost_MovesLooseApp(int argc, bool unattended)
{
    return argc == 1 && !unattended;
}

std::string SetupHost_LogFile()
{
    return play_log;
}

int SetupHost_Start(int argc, char **argv)
try
{
    const std::vector<std::string> args(argv + (argc > 0 ? 1 : 0), argv + argc);
    const std::string name = program_name(argc > 0 ? argv[0] : nullptr);
  // The launcher's asks about the setup, answered on stdout alone, before anything else of a start.
    // Every `--setup --<verb>` but the screen's (--then-play, a start option) is answered here, an unknown one too, and
    // never falls through to a start (rekit::sdl::serves_setup).
    if (args.size() >= 2 && args[0] == "--setup" && rekit::sdl::serves_setup({ args.begin() + 1, args.end() }))
        return serve({ args.begin() + 1, args.end() });
    if (args.size() == 1 && args[0] == "--status") return print_status();
    // The launcher's --update and --uninstall (BT-99), answered on stdout alone, as --status.
    if (rekit::sdl::serves_update(args) || rekit::sdl::serves_uninstall(args))
    {
#if !defined(_WIN32)
        std::signal(SIGPIPE, SIG_IGN);  // as serve: a launcher that has gone never ends a swap half way
#endif
        rekit::InstallKind kind;
        const rekit::sdl::UpdateSource src = SetupHost_UpdateSource(&kind);
        const std::vector<std::string> rest(args.begin() + 1, args.end());
        return rekit::sdl::serves_update(args) ? rekit::sdl::serve_update(src, kind, setup::user_folder(), rest)
                                               : rekit::sdl::serve_uninstall(src, kind, setup::user_folder(), rest);
    }
    if (args.size() == 1 && (args[0] == "--help" || args[0] == "-h")) return usage(stdout, name), 0;
    // A Mac app run from directly in /Applications or ~/Applications: moved into its game folder in the family folder
    // and started again from there, once (the kit's DESIGN.md, Existing installs). Only a player's plain start
    // (SetupHost_MovesLooseApp).
    if (SetupHost_MovesLooseApp(argc, unattended()) && rekit::sdl::move_loose_mac_app_at_start(setup::kFolderKey, setup::kFolderName, [](const std::string &line)
                                                           { std::fprintf(stderr, "setup: %s\n", line.c_str()); }))
        return 0;
    // --setup --then-play: the in-game menu's CHANGE. The setup screen whatever is found, then the game on the copy
    // chosen; a cancel there just ends.
    const bool then_play = args.size() == 2 && args[0] == "--setup" && args[1] == "--then-play";
    const bool setup_only = args.size() == 1 && args[0] == "--setup";
    if (!setup_only && !then_play)
    {
        if (const std::string why = parse_play(args, &play); !why.empty())
        {
            std::fprintf(stderr, "%s: %s\n", name.c_str(), why.c_str());
            usage(stderr, name);
            return 2;
        }
    }
    apply_play(play);
    if (!setup_only && folder_configured())
    {
        open_play_log();
        Platform_SetMenu(KitMenu_Platform());
        record_program();
        watch_for_play();
        return -1;
    }
    const std::string user = setup::user_folder();
    move_old_install(user);
    const std::string in_use = setup::remembered_folder(user);
    carry_save(in_use.empty() ? SetupHost_GameInstall(user) : in_use, user);
    std::string folder;
    const int ready = resolve_game(setup_only || then_play, &folder);
    if (ready == rekit::kSetupReady) carry_save(folder, user);
    if (setup_only) return ready;
    if (ready != rekit::kSetupReady) return ready == rekit::kSetupCancelled ? 0 : 1;  // the player's own cancel ends quietly
    SDLHost_SetAssetDirectory(folder.c_str());  // the start's own folder (src/SDL/host_config.cpp)
    SDL_setenv_unsafe("REVENGE_ASSET_DIRECTORY", folder.c_str(), 1);  // and the menu's (kit_menu.cpp, SDL_getenv)
    open_play_log();
    clear_old_installs(user);  // after the log is open: its lines go there
    Platform_SetMenu(KitMenu_Platform());
    record_program();
    watch_for_play();
    return -1;
}
catch (const std::exception &e)
{
    std::fprintf(stderr, "setup: %s\n", e.what());
    return 1;
}
