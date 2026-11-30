#pragma once
// Earlier Setups' folders no uninstaller points to any more (re-setup-kit's old_install.h and docs/plan-old-installs.md):
// the folders this game's Setups ever defaulted to and the AppId, for rekit::clear_old_installs at a start that plays.
// No known-files table: a folder without rebuild-files.sha256 is left whole, as the Setup's own pass leaves it
// (tools/package/installer.iss, ClearOldInstall).
#include <string>
#include <vector>

#include <rekit/old_install.h>

namespace chr::setup
{

// The Setup's AppId (tools/package/installer.iss's ReleaseGuid), whose registered folders are always left.
inline constexpr const char *kSetupAppId = "{332207BE-F98B-4055-A1AF-5DCD78F47FEB}";

// Where the Setups put the game, from `bases` (Program Files, Program Files (x86), the user's Programs folder) and the
// recorded family root ("" none): <base>/Revenge Rebuild, <base>/BattleTech/Revenge Rebuild, <root>/Revenge Rebuild,
// each once.
std::vector<std::string> old_install_folders(const std::vector<std::string> &bases, const std::string &family_root);

// This system's bases: on Windows its Program Files, Program Files (x86) and the user's Programs folder (UTF-8); none
// elsewhere (Setups are Windows').
std::vector<std::string> program_files_bases();

// The game for rekit::clear_old_installs: `folders` (else this system's: old_install_folders of program_files_bases and
// the family record), the Setup's AppId, the user folder for its program record.
rekit::OldInstallGame old_install_game(const std::string &user, const std::vector<std::string> &folders = {});

}  // namespace chr::setup
