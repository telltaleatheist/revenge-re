// The launcher's --update and --uninstall on a copy it installed (BT-99; the kit's rekit/sdl/update_serve.h and
// uninstall_serve.h), with this game's update source (SetupHost_UpdateSource): "update": 2 and "uninstall": 1 in its
// status; the update installs a stand-in release from a local catalog signed by the kit's test key (file:// for
// https://) and rewrites the launcher's record; the removal takes the copy and the record and keeps the saves.
//
// And the program itself, asked --status first thing after an update of its folder that stopped (the kit's
// rekit/folder_update.h): the old version put back or the new one finished, the player's files untouched.
//
//   launcher_verbs_test WORK_DIR PROGRAM

#include "SDL/setup_host.h"
#include "file_url.h"
#include "own_home.h"
#include "test_keys.h"

#include <rekit/family.h>
#include <rekit/folder_update.h>
#include <rekit/hash.h>
#include <rekit/manifest.h>
#include <rekit/player_files.h>
#include <rekit/program_record.h>
#include <rekit/sdl/uninstall_serve.h>
#include <rekit/sdl/update_serve.h>
#include <rekit/status.h>
#include <rekit/update.h>

#include <SDL3/SDL.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <unistd.h>

namespace fs = std::filesystem;

namespace
{

int failures = 0;

void check(bool ok, const std::string &what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) ++failures;
}

void put(const fs::path &p, const std::string &text)
{
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

std::string read(const fs::path &p)
{
    std::ifstream f(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

std::string sha(const std::string &s)
{
    return rekit::sha256_hex(reinterpret_cast<const uint8_t *>(s.data()), s.size());
}

// serve_update as the launcher asks it, its stdout's last line read back.
struct Answer
{
    int exit = -1;
    rekit::UpdateMessage last;
};

Answer ask(const rekit::sdl::UpdateSource &src, rekit::InstallKind kind, const fs::path &user, const fs::path &out,
    const std::vector<std::string> &args)
{
    Answer a;
    std::fflush(stdout);
    const int keep = dup(fileno(stdout));
    std::FILE *f = std::fopen(out.string().c_str(), "wb");
    dup2(fileno(f), fileno(stdout));
    a.exit = rekit::sdl::serve_update(src, kind, user.string(), args);
    std::fflush(stdout);
    dup2(keep, fileno(stdout));
    close(keep), std::fclose(f);
    std::ifstream in(out);
    for (std::string line; std::getline(in, line);)
    {
        rekit::UpdateMessage m;
        if (rekit::parse_update_message(line, &m) && m.done) a.last = m;
    }
    return a;
}

// Every backup's copy of `name` under `user` holds `text`, and there is one.
bool backed_up(const fs::path &user, const std::string &name, const std::string &text)
{
    bool found = false;
    std::error_code ec;
    for (const fs::directory_entry &e : fs::recursive_directory_iterator(user, ec))
        if (e.path().filename() == name && e.path().parent_path() != user)
        {
            if (read(e.path()) != text) return false;
            found = true;
        }
    return found;
}

struct Stopped
{
};

// PROGRAM's copy in a plain folder with files of the player's, its update to a new version stopped before the program was
// swapped or after; then its --status, asked as the launcher asks it.
void status_after_a_stop(const fs::path &program, const fs::path &dir, const fs::path &user, bool swapped)
{
    const std::string at = swapped ? "a stop after the swap: " : "a stop before the swap: ";
    std::string error;
    fs::create_directories(dir);
    const auto lay = [&](const fs::path &to, bool runs, const std::string &data)
    {
        if (runs) fs::copy_file(program, to / "chr");
        else put(to / "chr", "a program not run here");
        put(to / "data" / "rules.txt", data);
        check(rekit::write_manifest(to.string(), {}, nullptr, &error), at + "the record is written " + error);
    };
    lay(dir, !swapped, "old rules");
    put(dir / "data" / "rules.txt", "rules of the player's");  // changed since: kept, and said
    put(dir / "taxes.pdf", "the player's"), put(dir / "data" / "notes.txt", "the player's too");
    const std::string fresh = rekit::stage_folder_update(dir.string(), &error);
    fs::create_directories(fresh);
    lay(fresh, swapped, "new rules");
    check(rekit::prepare_folder_update(dir.string(), "chr", { "install" }, "", "", &error), at + "the update is prepared " + error);
    if (!swapped)  // the process gone before the program's turn, which is the last
        rekit::disk_step = [](const char *, const std::string &path)
        {
            if (fs::path(path).filename() == "chr") throw Stopped{};
            return true;
        };
    try
    {
        rekit::swap_folder_update(dir.string(), &error);
    }
    catch (const Stopped &)
    {
    }
    rekit::disk_step = nullptr;
    check(read(dir / "data" / "rules.txt") == "new rules" && fs::file_size(dir / "chr") == fs::file_size(program),
        at + "the new rules are in, the program is the one to run " + error);
    std::string said;
    std::FILE *p = popen(("REVENGE_SAVE_DIRECTORY=\"" + user.string() + "\" \"" + (dir / "chr").string() + "\" --status").c_str(), "r");
    for (int c; p && (c = std::fgetc(p)) != EOF;) said.push_back(static_cast<char>(c));
    const int code = p ? pclose(p) : -1;
    rekit::Status st;
    check(code == 0 && rekit::parse_status(said, &st, &error) && st.game == "chr",
        at + "--status answers, one object and nothing else on stdout " + error);
    check(read(dir / "data" / "rules.txt") == (swapped ? "new rules" : "rules of the player's") &&
            (!swapped || read(dir / "kept files" / "data" / "rules.txt") == "rules of the player's") && !fs::exists(dir / rekit::kUpdateStage) &&
            !fs::exists(dir / rekit::kUpdateLock),
        at + (swapped ? "the new version is finished" : "the old version is back"));
    check(read(dir / "taxes.pdf") == "the player's" && read(dir / "data" / "notes.txt") == "the player's too", at + "the player's files stay");
    check(read(user / rekit::kUpdateLogName).find(swapped ? "last steps done" : "put back") != std::string::npos, at + "update.log says it");
}

}  // namespace

int main(int argc, char **argv)
{
    if (argc != 3) return std::fprintf(stderr, "usage: launcher_verbs_test WORK_DIR PROGRAM\n"), 2;
    rekit::use_family(rekit::kBattleTechFamily);
    const fs::path work = fs::absolute(argv[1]).lexically_normal();  // a catalog's addresses hold no ".."
    fs::remove_all(work);
    const std::vector<rekit_test::RealPlace> real = rekit_test::watch({ "Revenge Rebuild" });
    const rekit_test::UserFolders own(work.parent_path() / (work.filename().string() + "-home"));
    if (!own.ok()) return std::fprintf(stderr, "refused: %s\n", own.why().c_str()), 1;
    const fs::path user = work / "user", folder = work / "games" / "Revenge Rebuild", app = folder / "Revenge.AppImage";
    fs::create_directories(user);
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "REVENGE_SAVE_DIRECTORY", user.string().c_str(), true);
    // A release chr-v1.3.0 in one home, its sums signed.
    const std::string file = "Revenge-{tag}-x86_64.AppImage", named = rekit::release_file_name(file, "chr-v1.3.0"), payload = "the new program";
    const fs::path rel = work / "home" / "chr-v1.3.0";
    const std::string sums = sha(payload) + "  " + named + "\n";
    put(rel / named, payload), put(rel / "SHA256SUMS", sums), put(rel / "SHA256SUMS.sig", test_keys::sign(sums, 1));
    std::string assets;
    for (const std::string &f : { named, std::string("SHA256SUMS"), std::string("SHA256SUMS.sig") })
        assets += std::string(assets.empty() ? "" : ",") + "{\"name\": \"" + f + "\", \"size\": " + std::to_string(fs::file_size(rel / f)) +
            ", \"browser_download_url\": \"" + file_url(rel / f) + "\"}";
    put(work / "home" / "revenge-re.json", "[{\"tag_name\": \"chr-v1.3.0\", \"body\": \"New.\", \"assets\": [" + assets + "]}]");
    const std::string cat = "{\"catalog\": 1, \"homes\": [{\"key\": \"gh\", \"releases\": \"" + file_url(work / "home" / "{repo}.json") +
        "\", \"order\": 1}], \"games\": []}";
    put(work / "catalog.json", cat), put(work / "catalog.json.sig", test_keys::sign(cat, 1));

    rekit::InstallKind kind;
    rekit::sdl::UpdateSource src = SetupHost_UpdateSource(&kind);
    check(src.recipe.key == "chr" && src.recipe.tag_prefix == "chr-v" && src.updates_launchers_copy, "the game's source takes the launcher's copies");
    check(rekit::sdl::served_uninstall() == rekit::kServedUninstall, "its status says uninstall 1");
    // As a release build installed by the launcher has it: the release's tag, the AppImage's file, the stand-in catalog.
    src.recipe.repo = "revenge-re", src.recipe.tag = "chr-v1.2.0", src.recipe.file = file, src.recipe.kind = rekit::InstallKind::kAppImage;
    src.catalogs = { file_url(work / "catalog.json") }, src.keys = { test_keys::public_key(1) };
    src.temp = (work / "temp").string(), src.allow_file = true, src.no_restart = true, src.target = app.string();
    check(rekit::sdl::served_update(src) == rekit::kServedUpdateLauncherCopy, "its status says update 2");
    put(app, "the old program"), put(folder / rekit::kInstalledMark, "game=chr\ntag=chr-v1.2.0\nfile=x\nsha256=x\nfrom=github\n");
    put(user / "SAVEGAME.DAT", "progress"), put(user / "settings.txt", "send_counts = off\n");
    // The in-game UPDATE NOW on the same source (no launcher asking): the launcher's copy refused, nothing changed; a
    // copy of the player's own (no record above it) updated.
    {
        std::string counts, error, got;
        bool github = false, cancelled = false;
        const rekit::UpdateCheck c = rekit::sdl::check_update(src, &counts, nullptr);
        check(c.kind == rekit::UpdateCheck::kNewer && c.tag == "chr-v1.3.0", "the in-game check finds chr-v1.3.0");
        check(rekit::sdl::update_blocked(src, rekit::InstallKind::kAppImage).find("from the launcher") != std::string::npos,
            "the in-game UPDATE NOW refuses the launcher's copy");
        const std::string dir = rekit::sdl::update_dir(src.temp, src.recipe.key, &error);
        const bool downloaded = rekit::sdl::download_update(src, c, dir, nullptr, &got, &github, &error, &cancelled);
        rekit::sdl::UpdateInstall r = rekit::sdl::install_update(src, rekit::InstallKind::kAppImage, user.string(), got, github, c.tag, counts);
        check(downloaded && !r.quit && read(app) == "the old program" && read(folder / rekit::kInstalledMark).find("tag=chr-v1.2.0\n") != std::string::npos,
            "its install refuses it too: the copy and the record unchanged (" + r.words + ")");
        rekit::sdl::UpdateSource own = src;
        const fs::path mine = work / "mine" / "Revenge.AppImage";
        put(mine, "the player's old program");
        own.target = mine.string();
        check(rekit::sdl::update_blocked(own, rekit::InstallKind::kAppImage).empty(), "a copy of the player's own isn't refused");
        const bool again = rekit::sdl::download_update(own, c, dir, nullptr, &got, &github, &error, &cancelled);
        r = rekit::sdl::install_update(own, rekit::InstallKind::kAppImage, user.string(), got, github, c.tag, counts);
        check(again && r.quit && read(mine) == payload, "the in-game UPDATE NOW updates a copy of the player's own");
    }
    // Refused, the copy and its record left: no tag, one that isn't the newest, a program with no release's tag, and a
    // release that isn't signed with the game's key.
    const fs::path out = work / "out.txt";
    const auto untouched = [&]
    { return read(app) == "the old program" && read(folder / rekit::kInstalledMark).find("tag=chr-v1.2.0\n") != std::string::npos; };
    const auto refused = [&](const rekit::sdl::UpdateSource &s, rekit::InstallKind k, const std::vector<std::string> &args, const std::string &what)
    {
        const Answer a = ask(s, k, user, out, args);
        check(a.exit == 2 && a.last.done && !a.last.ok && !a.last.why.empty() && untouched(), what + " is refused (" + a.last.why + ")");
    };
    refused(src, rekit::InstallKind::kAppImage, {}, "no tag");
    refused(src, rekit::InstallKind::kAppImage, { "--to", "chr-v1.2.5" }, "a tag that isn't the newest");
    rekit::InstallKind dev_kind;
    const rekit::sdl::UpdateSource dev = SetupHost_UpdateSource(&dev_kind);  // this test's own program
    check(rekit::sdl::served_update(dev) == 0, "a development build's status says no update");
    refused(dev, dev_kind, { "--to", "chr-v1.3.0" }, "a development build");
    rekit::sdl::UpdateSource other_key = src;
    other_key.keys = { test_keys::public_key(2) };
    refused(other_key, rekit::InstallKind::kAppImage, { "--to", "chr-v1.3.0" }, "a catalog signed with another key");
    fs::remove(user / rekit::kUpdateNoteName), fs::remove_all(user / "Backups");
    const Answer done = ask(src, rekit::InstallKind::kAppImage, user, out, { "--to", "chr-v1.3.0" });
    int code = done.exit;
    check(done.last.ok && done.last.version == "1.3.0" && done.last.pending.empty(), "its last line says version 1.3.0");
    check(backed_up(user, "SAVEGAME.DAT", "progress") && backed_up(user, "settings.txt", "send_counts = off\n"),
        "the save and the settings are in the backup");
    check(read(user / rekit::kUpdateNoteName).find("agent=launcher") != std::string::npos, "the update's note names the launcher (the count's)");
    const std::string mark = read(folder / rekit::kInstalledMark);
    check(code == 0 && read(app) == payload, "--update --to chr-v1.3.0 installs the release over the launcher's copy (exit " + std::to_string(code) + ")");
    check(mark.find("tag=chr-v1.3.0\n") != std::string::npos && mark.find("file=" + named + "\n") != std::string::npos &&
            mark.find("sha256=" + sha(payload) + "\n") != std::string::npos && mark.find("from=github\n") != std::string::npos,
        "the launcher's record says the new release, its other lines kept");
    check(read(user / "SAVEGAME.DAT") == "progress", "the save stays across the update");
    std::fflush(stdout);
    code = rekit::sdl::serve_uninstall(src, rekit::InstallKind::kAppImage, user.string(), {});
    check(code == 0 && !fs::exists(app) && !fs::exists(folder / rekit::kInstalledMark), "--uninstall removes the copy and the record (exit " + std::to_string(code) + ")");
    check(read(user / "SAVEGAME.DAT") == "progress" && fs::exists(user / "settings.txt"), "--uninstall keeps the saves and settings");
    // A copy the launcher didn't install: refused, nothing touched.
    put(work / "loose" / "Revenge.AppImage", "the player's copy");
    src.target = (work / "loose" / "Revenge.AppImage").string();
    std::fflush(stdout);
    code = rekit::sdl::serve_uninstall(src, rekit::InstallKind::kAppImage, user.string(), { "--remove-saves" });
    check(code == 2 && read(work / "loose" / "Revenge.AppImage") == "the player's copy" && fs::exists(user / "SAVEGAME.DAT"),
        "a copy the launcher didn't install is refused, the saves untouched");
    for (const bool swapped : { false, true })
        status_after_a_stop(fs::absolute(argv[2]), work / (swapped ? "swapped" : "stopped"), user, swapped);
    for (const std::string &c : rekit_test::changed(real)) check(false, "a real user folder changed: " + c);
    std::printf("%d failed\n", failures);
    if (!failures) fs::remove_all(work);
    return failures ? 1 : 0;
}
