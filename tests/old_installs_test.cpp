// Earlier Setups' folders (src/Setup/OldInstalls.h): the folders the Setups used, the AppId, and twins cleared through
// re-kit's clear_old_installs. No known-files table: a record-less folder is left whole. Twins only, under the
// work folder given.
#include "own_home.h"
#include "rekit/family.h"
#include "Setup/OldInstalls.h"

#include <rekit/hash.h>
#include <rekit/old_install.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace setup = chr::setup;

static int failures = 0;
#define EXPECT(c) \
    do \
    { \
        if (!(c)) ++failures, std::fprintf(stderr, "FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); \
    } while (0)

static void put(const fs::path &p, const std::string &text)
{
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

static std::string sum_of(const std::string &s)
{
    return rekit::sha256_hex(reinterpret_cast<const uint8_t *>(s.data()), s.size());
}

// The folders: the old default and the family folder's under each base, the recorded root's, each once; the AppId.
static void folders()
{
    const std::vector<std::string> f = setup::old_install_folders({ "C:/PF", "C:/PF86", "", "C:/PF" }, "C:/PF/BattleTech");
    for (const std::string &s : f) std::printf("folder: %s\n", s.c_str());
    const auto n = [](const fs::path &p) { return p.lexically_normal().string(); };  // the system's separators
    const std::vector<std::string> want = { n(fs::path("C:/PF") / "Revenge Rebuild"),
                                            n(fs::path("C:/PF") / "BattleTech" / "Revenge Rebuild"),
                                            n(fs::path("C:/PF86") / "Revenge Rebuild"),
                                            n(fs::path("C:/PF86") / "BattleTech" / "Revenge Rebuild") };
    EXPECT(f == want);
    const rekit::OldInstallGame g = setup::old_install_game("u", { "a", "b" });
    EXPECT(g.key == "chr" && g.folders == std::vector<std::string>({ "a", "b" }) &&
           g.app_ids == std::vector<std::string>({ "{332207BE-F98B-4055-A1AF-5DCD78F47FEB}" }) && g.user_folder == "u" &&
           g.known_files.empty() && g.players.empty());
}

// Through the kit: a recorded Setup twin cleared; a record-less one not looked at (no table names its files), left whole.
static void cleared(const fs::path &work)
{
    std::error_code ec;
    fs::remove_all(work, ec);
    const fs::path recorded = work / "PF" / "Revenge Rebuild", bare = work / "PF" / "BattleTech" / "Revenge Rebuild";
    put(recorded / "Revenge.exe", "a later program"), put(recorded / "unins000.dat", "inno");
    put(recorded / "rebuild-files.sha256", sum_of("a later program") + "  Revenge.exe\n");
    put(bare / "Revenge.exe", "an early program"), put(bare / "unins000.exe", "inno");
    rekit::OldInstallGame g = setup::old_install_game("", { recorded.string(), bare.string() });
    g.registered = []
    { return std::vector<fs::path>{}; };
    const std::vector<rekit::OldInstall> r = rekit::clear_old_installs(g, (work / "new").string());
    for (const rekit::OldInstall &o : r) std::printf("  %s\n", rekit::old_install_log(o, "Revenge Rebuild").c_str());
    EXPECT(r.size() == 1 && !fs::exists(recorded) && fs::exists(bare / "Revenge.exe") && fs::exists(bare / "unins000.exe"));
    if (r.size() == 1) EXPECT(r[0].removed && r[0].dir == recorded.string());
    fs::remove_all(work, ec);
}

int main(int argc, char **argv)
{
    rekit::use_family(rekit::kBattleTechFamily);
    if (argc != 2) return std::fprintf(stderr, "usage: test_old_installs WORK\n"), 2;
    const std::vector<rekit_test::RealPlace> real = rekit_test::watch({"Revenge Rebuild"});
    const rekit_test::UserFolders own(std::string(argv[1]) + "-home");
    if (!own.ok()) return std::fprintf(stderr, "refused: %s\n", own.why().c_str()), 1;
    folders();
    cleared(argv[1]);
    for (const std::string &c : rekit_test::changed(real)) ++failures, std::fprintf(stderr, "FAILED a real user folder changed: %s\n", c.c_str());
    std::printf("%s\n", failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
