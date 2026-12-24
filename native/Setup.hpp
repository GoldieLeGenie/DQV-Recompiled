#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <filesystem>
#include <string>
#include "SetupControls.h"

namespace setup {
namespace fs = std::filesystem;
using Path = fs::path;
using Text = std::wstring;

inline const wchar_t* tr(const wchar_t* french, const wchar_t* english) {
    static const bool useFrench = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
    return useFrench ? french : english;
}

inline constexpr UINT progressMessage = WM_APP + 1;
inline constexpr UINT finishedMessage = WM_APP + 2;
inline constexpr auto gameFilename = L"DragonQuestV.exe";

struct InstallRequest {
    Path rom, main, patch, folder;
    bool replace = false;
};

Path knownFolder(REFKNOWNFOLDERID id);
bool createDesktopShortcut(const Path& exe);
// The worker returns a localized string literal on failure, nullptr on success.
const wchar_t* install(InstallRequest request, HWND window);
} // namespace setup
