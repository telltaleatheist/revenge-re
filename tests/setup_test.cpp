// The setup's recipe (src/Setup/Setup.h, FileCheck.h) without a window: the edition by its bytes, the release tag,
// the remembered folder, the file check's verdicts and words, and what a pick that isn't the game is said to be. With a
// copy of the game (REVENGE_GAME): it is the 1.00 edition, its files are all known, it is installed from a folder into
// the work folder and found there, and the original is left as it was. Prints names and counts only; nothing of the
// game is kept.
//
//   setup_test WORK_DIR

#include "own_home.h"
#include "rekit/family.h"
#if !defined(_WIN32)
#include <sys/stat.h>
#endif
#include "Setup/FileCheck.h"
#include "Setup/Setup.h"

#include <rekit/files.h>
#include <rekit/manifest.h>
#include <rekit/player_files.h>
#include <rekit/sources.h>
#include <rekit/status.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace setup = chr::setup;

namespace
{

int failures = 0;

void check(bool ok, const std::string &what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) ++failures;
}

void write(const fs::path &p, const std::string &text)
{
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

std::string bytes_of(const fs::path &p)
{
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::vector<std::string> tree(const fs::path &root)
{
    std::vector<std::string> out;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        out.push_back(fs::relative(it->path(), root).generic_string());
    std::sort(out.begin(), out.end());
    return out;
}

void game_free(const fs::path &work)
{
    check(setup::edition({}).empty(), "edition: nothing is no edition");
    check(setup::edition(std::vector<uint8_t>(256411, 0)).empty(), "edition: the right size with other bytes is none");
    check(setup::release_tag("chr-v1.0.0") && setup::release_tag("chr-v12.3.45"), "release_tag: chr-vX.Y.Z");
    for (const char *bad : { "", "chr-v1.0", "chr-v1.0.0.1", "chr-v1..0", "mw1r-v1.0.0", "chr-v1.0.0-rc1", "chr-vA.0.0" })
        check(!setup::release_tag(bad), std::string("release_tag: not \"") + bad + "\"");
    check(std::string(setup::build_tag()).empty(), "build_tag: none in a test build");

    const fs::path user = work / "user";
    check(setup::remembered_folder(user.string()).empty(), "remembered: nothing before the setup");
    check(setup::remember_folder(user.string(), "/some/where"), "remember: written");
    check(setup::remembered_folder(user.string()) == "/some/where", "remember: read back");
    check(setup::remember_folder(user.string(), "/else/where") && setup::remembered_folder(user.string()) == "/else/where",
        "remember: replaced");
    check(tree(user) == std::vector<std::string>{ setup::kSetupFile }, "remember: setup.txt alone, no temporary left");
    check(!setup::story_imported(user.string()), "story: not imported");
    write(user / "story" / "import.json", "{}");
    check(setup::story_imported(user.string()), "story: imported");
    check(setup::default_install(user.string()) == (user / "install").lexically_normal().string(), "the default install");

    const fs::path notgame = work / "notgame";
    write(notgame / "README.TXT", "not a game\n");
    check(setup::check_install(notgame.string()).state == rekit::Status::kMissing, "check_install: no REVENGE.EXE");
    check(setup::recognise(notgame.string()).empty(), "recognise: nothing to say of an empty pick");
    const fs::path other = work / "other";
    write(other / "REVENGE.EXE", std::string(300, 'x'));
    check(setup::check_install(other.string()).why == "REVENGE.EXE is not an edition this program knows",
        "check_install: another edition");
    check(setup::recognise(other.string()).find("an edition this program doesn't know") != std::string::npos,
        "recognise: another edition of REVENGE.EXE");
    const fs::path btech = work / "btech";
    write(btech / "BTECH.EXE", "MZ");
    check(setup::recognise(btech.string()).find("another BattleTech game") != std::string::npos, "recognise: BTECH.EXE");
    check(setup::game_in(work.string(), 2) == other.string(), "game_in: the folder holding REVENGE.EXE");

  // The file check on a table of its own.
    const setup::GameFile files[] = {
        { "A.DAT", 3, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", setup::GameFile::When::kStart, "can't start" },
        { "B.MUS", 1, "ca978112ca1bbdcafac231b39a23dc4da786eff8147c4e72b9807785afee48bb", setup::GameFile::When::kSome, "later" },
    };
    const fs::path folder = work / "files";
    write(folder / "a.dat", "abc");
    write(folder / "B.MUS", "a");
    setup::FilesReport r = setup::check_folder(folder.string(), files, {});
    check(r.all_known() && setup::files_note(r).empty() && setup::files_status_note(r).empty(), "files: all known, any case");
    write(folder / "B.MUS", "b");
    r = setup::check_folder(folder.string(), files, {});
    check(r.different == std::vector<std::string>{ "B.MUS" } && r.missing.empty(), "files: one differs");
    fs::remove(folder / "a.dat");
    r = setup::check_folder(folder.string(), files, {});
    check(r.missing == std::vector<std::string>{ "A.DAT" } && r.effects == std::vector<std::string>{ "can't start" },
        "files: one missing, and what that does");
    check(setup::files_note(r).find("Missing: A.DAT.") != std::string::npos, "files: the note names it");
    // Missing is never played (check_install), so the words never say to go on.
    check(setup::files_note(r).find("It can't be played without them: choose another copy.") != std::string::npos &&
            setup::files_note(r).find("You can continue") == std::string::npos,
        "files: a file missing: it can't be played, no \"continue\" (" + setup::files_note(r) + ")");
    check(setup::files_pick_note(r) == "A.DAT missing, B.MUS different: can't start. It can't be played without them.",
        "files: beside INSTALL, the same (" + setup::files_pick_note(r) + ")");
    check(setup::files_status_note(r).rfind("Missing, damaged or different: ", 0) == 0, "files: the status's line");
    check(!setup::check_folder((work / "nowhere").string(), files, {}).unchecked.empty(), "files: no folder, not checked");
    check(!setup::game_files().empty() && setup::known_damage().empty(), "files: the table, and no known damage");

    rekit::Found nothing;
    check(!setup::install(nothing, (work / "into").string()).ok && !fs::exists(work / "into"), "install: nothing found, nothing made");
}

void with_game(const fs::path &work, const fs::path &game)
{
    const setup::Check c = setup::check_install(game.string());
    check(c.state == rekit::Status::kReady && c.version == "1.00", "the copy: REVENGE.EXE 1.00");
    const setup::FilesReport r = setup::check_folder(game.string());
    check(r.all_known(), "the copy: " + setup::files_log(r));
    const rekit::Found f = rekit::find_source(game.string(), setup::rules());
    check(f.kind == rekit::Found::kInstall && f.game == setup::kId && f.version == "1.00", "the walk finds it");
    const std::vector<std::string> before = tree(game);
    const fs::path user = work / "game-user";
    const setup::Installed in = setup::install(f, setup::default_install(user.string()));
    check(in.ok && in.files > 0 && fs::is_regular_file(fs::path(in.dir) / "REVENGE.EXE"), "install: copied");
    check(tree(game) == before, "install: the original left as it was");
    check(setup::check_folder(in.dir).all_known(), "install: every file as it was");
    check(!fs::exists(in.dir + ".new") && !fs::exists(in.dir + ".lock"), "install: nothing left beside it");
    bool searched = true;
    check(setup::find_install("", user.string(), "", &searched) == in.dir && !searched, "find_install: the player's own install");
    std::vector<rekit::sdl::CopyRow> rows;
    {
        const rekit_test::UserFolders home(work / "copies-home");  // the search's places in a home of the test's
        check(home.ok(), "copies: the user folders inside the test's (" + home.why() + ")");
        if (home.ok()) rows = setup::copies(in.dir, user.string(), "");
    }
#if defined(_WIN32)
    // The registry and the system drive's top are the machine's: a copy there is listed too, never in use.
    const bool alone = std::none_of(rows.begin() + (rows.empty() ? 0 : 1), rows.end(), [](const rekit::sdl::CopyRow &r) { return r.in_use; });
#else
    const bool alone = rows.size() == 1;
#endif
    check(alone && !rows.empty() && rows[0].in_use && rows[0].data == "1.00" && rows[0].missing.empty(), "copies: the install, in use");
    const rekit::Status st = setup::status("", user.string(), "", "9.9.9");
    check(st.state == rekit::Status::kReady && st.where == in.dir && st.data == "1.00" && st.game == "chr", "status: ready");
    const setup::Installed again = setup::install(f, in.dir);
    check(again.ok && setup::check_install(in.dir).state == rekit::Status::kReady, "install: again over our own install");
    // Again with the kit's list of what is the game's (BT-200): a file the player added stays in its place, one they
    // changed goes to "kept files", the game's own in its place; twice, nothing more moves.
    {
        std::string why;
        check(rekit::write_manifest(in.dir, {}, nullptr, &why), "the list of the game's files is written");
        write(fs::path(in.dir) / "MINE.TXT", "the player's");
        write(fs::path(in.dir) / "REVENGE.EXE", "changed");
        for (int round = 0; round < 2; ++round) {
            const setup::Installed once = setup::install(f, in.dir);
            check(once.ok && bytes_of(fs::path(in.dir) / "MINE.TXT") == "the player's" && bytes_of(fs::path(in.dir) / rekit::kKeptFolder / "REVENGE.EXE") == "changed" &&
                      bytes_of(fs::path(in.dir) / "REVENGE.EXE") == bytes_of(game / "REVENGE.EXE"),
                  "install: again keeps the player's own files");
            rekit::write_manifest(in.dir, {}, nullptr, &why);
        }
    }
#if !defined(_WIN32)
    // An install folder that is there, in a folder the setup can't write (an all-users Setup's {app}, where only
    // install\ is the player's to change): filled inside it, the folder itself kept, nothing written beside it.
    {
        const fs::path app = work / "allusers", aout = app / "install";
        fs::create_directories(aout);
        fs::permissions(app, fs::perms::owner_read | fs::perms::owner_exec | fs::perms::group_read | fs::perms::group_exec |
                fs::perms::others_read | fs::perms::others_exec);
        struct stat before{}, after{};
        ::stat(aout.c_str(), &before);
        setup::Installed all = setup::install(f, aout.string());
        ::stat(aout.c_str(), &after);
        const auto beside = [&] { return std::distance(fs::directory_iterator(app), fs::directory_iterator()); };
        check(all.ok && fs::is_regular_file(aout / "REVENGE.EXE") && fs::exists(aout / setup::kInstallMarker),
            "install: inside a Setup's install folder");
        check(before.st_ino == after.st_ino && beside() == 1, "install: the folder itself kept, nothing written beside it");
        check(!fs::exists(aout / rekit::kFillStage) && !fs::exists(aout / rekit::kFillOld) && !fs::exists(aout / rekit::kFillMark) &&
                !fs::exists(aout / rekit::kFillLock), "install: none of the put-in-place's own names left");
        all = setup::install(f, aout.string());
        ::stat(aout.c_str(), &after);
        check(all.ok && before.st_ino == after.st_ino && beside() == 1 && fs::is_regular_file(aout / "REVENGE.EXE"),
            "install: an older copy of ours replaced inside the same folder");
        fs::permissions(app, fs::perms::owner_all);
    }
#endif
    // A file the program opens gone from the install: incomplete, never played (the setup opens on it), and named.
    const std::string gone = setup::game_files().front().name;
    const std::string at = rekit::any_case_path(in.dir, gone);
    fs::remove(at);
    const setup::Check without = setup::check_install(in.dir);
    check(without.state == rekit::Status::kIncomplete && without.missing.size() == 1 &&
            without.missing[0].find(gone) != std::string::npos,
        "check_install: a file the game needs missing (" + gone + ") is incomplete");
    check(setup::status("", user.string(), "", "9.9.9").state == rekit::Status::kIncomplete, "status: incomplete");
}

// The player's folder under an account name outside ASCII (Zoë, 日本): the carry checks its copy by
// the path itself (rekit::sha256_path_hex), so it works wherever the folder is.
void carried_unicode(const fs::path &work)
{
    const fs::path base = work / fs::path(u8"Zo\u00eb \u65e5\u672c"), game = base / "game", user = base / "user";
    const auto utf8 = [](const fs::path &p) {
        const auto u = p.u8string();
        return std::string(u.begin(), u.end());
    };
    write(game / "SAVEGAME.DAT", std::string(25024, '\0'));
    const setup::CarriedSave c = setup::carry_save(utf8(game), utf8(user));
    check(c.kind == setup::CarriedSave::kCopied && bytes_of(user / "SAVEGAME.DAT") == bytes_of(game / "SAVEGAME.DAT"),
        "carry: into a player's folder with a name outside ASCII, its copy checked");
}

// setup::carry_save on stand-in bytes: the original's save carried into the player's folder, never over one there,
// never the blank one, the game files never changed.
void carried(const fs::path &work)
{
    const fs::path game = work / "carry" / "game", user = work / "carry" / "user";
    using K = setup::CarriedSave;
    check(setup::carry_save(game.string(), user.string()).kind == K::kNothing, "carry: no game folder, nothing");
    write(game / "REVENGE.EXE", "x");
    check(setup::carry_save(game.string(), user.string()).kind == K::kNothing && !fs::exists(user),
        "carry: no save in the copy, nothing made");
    write(game / "SAVEGAME.DAT", std::string(25024, '\0'));  // not the blank one's bytes: a played stand-in
    const std::string played = bytes_of(game / "SAVEGAME.DAT");
    const K first = setup::carry_save(game.string(), user.string());
    check(first.kind == K::kCopied && bytes_of(user / "SAVEGAME.DAT") == played, "carry: the save copied, byte for byte");
    check(bytes_of(game / "SAVEGAME.DAT") == played && tree(user) == std::vector<std::string>{ "SAVEGAME.DAT" },
        "carry: the copy's left as it was, no .part left");
    check(setup::carry_save(game.string(), user.string()).kind == K::kNothing, "carry: the same save again, nothing");
    write(user / "SAVEGAME.DAT", "the player's own, played in the rebuild");
    const K kept = setup::carry_save(game.string(), user.string());
    check(kept.kind == K::kKept && bytes_of(user / "SAVEGAME.DAT") == "the player's own, played in the rebuild",
        "carry: never over the player's save");
    fs::remove(user / "SAVEGAME.DAT");
    fs::rename(game / "SAVEGAME.DAT", game / "savegame.dat");
    check(setup::carry_save(game.string(), user.string()).kind == K::kCopied && fs::exists(user / "SAVEGAME.DAT"),
        "carry: any case in the copy");
    fs::remove(user / "SAVEGAME.DAT");
    write(user / "savegame.dat", "lower-case, the player's");
    check(setup::carry_save(game.string(), user.string()).kind == K::kKept && bytes_of(user / "savegame.dat") == "lower-case, the player's",
        "carry: any case in the player's folder");
    check(setup::carry_save(user.string(), user.string()).kind == K::kNothing, "carry: the player's folder itself, nothing");
}

// The game's marker and the kit's put in place (BT-200), as install() calls it, on made-up files: a second copy put in
// keeps a file the player added and one they changed.
void own_files_kept(const fs::path& work) {
    const fs::path out = work / "install";
    std::error_code ec;
    std::string why;
    const auto copy_in = [&] {
        const fs::path stage = rekit::stage_folder(out.string());
        write(stage / setup::kInstallMarker, "made up");
        write(stage / "DATA" / "A.DAT", "the game's");
        write(stage / "GAME.EXE", "the game");
        const bool in = stage == fs::path(out.string() + ".new") ? rekit::swap_in_folder(stage.string(), out.string(), setup::kInstallMarker, ec)
                                                                 : rekit::put_in_folder(stage.string(), out.string(), setup::kInstallMarker, ec);
        return in && rekit::write_manifest(out.string(), {}, nullptr, &why);
    };
    check(copy_in(), "made up: put in place");
    write(out / "DATA" / "MINE.DAT", "the player's");
    write(out / "GAME.EXE", "changed");
    for (int round = 0; round < 2; ++round)
        check(copy_in() && bytes_of(out / "DATA" / "MINE.DAT") == "the player's" && bytes_of(out / rekit::kKeptFolder / "GAME.EXE") == "changed" &&
                  bytes_of(out / "GAME.EXE") == "the game",
              "made up: put in place again, the player's own files kept");
}

}  // namespace

int main(int argc, char **argv)
{
    rekit::use_family(rekit::kBattleTechFamily);
    if (argc != 2)
    {
        std::fprintf(stderr, "usage: setup_test WORK_DIR\n");
        return 2;
    }
    const fs::path work(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    const std::vector<rekit_test::RealPlace> real = rekit_test::watch({"Revenge Rebuild"});
    const rekit_test::UserFolders own(work.parent_path() / (work.filename().string() + "-home"));
    if (!own.ok()) return std::fprintf(stderr, "refused: %s\n", own.why().c_str()), 1;
    own_files_kept(work / "again");
    if (std::getenv("SETUP_TEST_AGAIN_ONLY")) return std::printf("again only (%d failed)\n", failures), failures ? 1 : 0;  // nothing that looks for a copy
    game_free(work);
    carried(work);
    carried_unicode(work);
    const char *game = std::getenv("REVENGE_GAME");
    if (game && *game)
    {
        with_game(work, game);
        check(setup::carry_save(game, (work / "carry" / "blank").string()).kind == setup::CarriedSave::kNothing &&
                !fs::exists(work / "carry" / "blank"),
            "carry: the blank save 1.00 ships is not carried");
    }
    else std::printf("skipped: the copy's checks (no REVENGE_GAME)\n");
    for (const std::string &c : rekit_test::changed(real)) check(false, "a real user folder changed: " + c);
    std::printf("%d failed\n", failures);
    return failures ? 1 : 0;
}
