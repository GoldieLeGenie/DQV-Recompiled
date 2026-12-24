#include "Setup.hpp"
#include "AssetPack.hpp"
#include "GameInstall.hpp"
#include <fstream>
#include <shellapi.h>

namespace setup {
Path knownFolder(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    if (FAILED(SHGetKnownFolderPath(id, 0, nullptr, &p))) {
        return {};
    }
    Path result(p);
    CoTaskMemFree(p);
    return result;
}

namespace {
bool writeEmbeddedEngine(const Path& engine) {
    auto resource = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_ENGINE), RT_RCDATA);
    if (!resource) {
        return false;
    }
    auto bytes = LockResource(LoadResource(nullptr, resource));
    auto length = SizeofResource(nullptr, resource);
    if (!bytes || !length) {
        return false;
    }
    std::ofstream out(engine, std::ios::binary);
    out.write(static_cast<const char*>(bytes), length);
    out.close();
    return out.good() && !pc::hasAssetPack(engine);
}

struct Workspace {
    Path dir;

    explicit Workspace(const Path& folder) {
        fs::create_directories(folder);
        GUID guid{};
        wchar_t id[40]{};
        if (FAILED(CoCreateGuid(&guid)) || !StringFromGUID2(guid, id, 40)) {
            throw std::runtime_error("GUID");
        }
        dir = folder / (Text(L".dqv-") + id);
        if (!fs::create_directory(dir)) {
            throw std::runtime_error("Temporary directory");
        }
    }

    ~Workspace() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

void unpackZip(const Path& zip, const Path& dir) {
    // Use the Windows ZIP reader. Paths are data, never PowerShell source.
    wchar_t system[MAX_PATH]{};
    if (!GetSystemDirectoryW(system, MAX_PATH)) {
        throw std::runtime_error("Windows");
    }
    auto shell = Path(system) / L"WindowsPowerShell/v1.0/powershell.exe";
    Text cmd = LR"(powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop';
Add-Type -AssemblyName System.IO.Compression.FileSystem;
$z=[IO.Compression.ZipFile]::OpenRead($env:DQV_SETUP_ZIP);
try {
    $a=@($z.Entries | Where-Object { $_.Name -like '*.nds' });
    if($a.Count -ne 1 -or $a[0].Length -gt 536870912){exit 2};
    [IO.Compression.ZipFileExtensions]::ExtractToFile($a[0],(Join-Path $PWD 'rom.nds'))
} finally { $z.Dispose() }")";
    SetEnvironmentVariableW(L"DQV_SETUP_ZIP", zip.c_str());
    STARTUPINFOW si{sizeof(si)};
    PROCESS_INFORMATION pi{};
    BOOL started = CreateProcessW(shell.c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                                  nullptr, dir.c_str(), &si, &pi);
    SetEnvironmentVariableW(L"DQV_SETUP_ZIP", nullptr);
    if (!started) {
        throw std::runtime_error("PowerShell");
    }
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    if (code) {
        throw std::runtime_error("ZIP");
    }
}

// writePack reads each resource twice, first to write it and then to verify it.
void packAndVerify(const Path& engine, const pc::InstallFiles& assets, const Path& ready,
                   const auto& progress) {
    std::vector<std::string> names;
    for (const auto& entry : assets) {
        names.push_back(entry.first);
    }
    size_t count = 0;
    int last = 0;
    pc::writePack(
        engine, names,
        [&](const std::string& name) {
            int percent = 60 + int(38 * count / (2 * names.size()));
            if (last != percent) {
                last = percent;
                progress(percent,
                         count < names.size()
                             ? tr(L"Création de DragonQuestV.exe…", L"Building DragonQuestV.exe…")
                             : tr(L"Vérification des fichiers intégrés…", L"Verifying packed files…"));
            }
            ++count;
            return assets.at(name)();
        },
        ready);
}
} // namespace

const wchar_t* install(InstallRequest request, HWND w) {
    const wchar_t* failure = tr(L"Choisis un dossier accessible en écriture.", L"Choose a writable folder.");
    auto progress = [&](int n, const wchar_t* msg) {
        if (w) {
            SendMessageW(w, progressMessage, n, LPARAM(msg));
        }
    };
    try {
        if (request.folder.empty()) {
            return failure;
        }
        Workspace tmp(request.folder);
        const auto output = request.folder / gameFilename, engine = tmp.dir / L"engine.exe",
                   ready = tmp.dir / gameFilename;
        failure = tr(L"Le moteur intégré est illisible.", L"Cannot load the embedded engine.");
        if (!writeEmbeddedEngine(engine)) {
            return failure;
        }
        if (!request.rom.empty() && !_wcsicmp(request.rom.extension().c_str(), L".zip")) {
            progress(8, tr(L"Décompression de la ROM…", L"Unpacking ROM…"));
            failure = tr(L"ZIP illisible. Sélectionne directement un fichier .nds.",
                         L"Cannot open ZIP. Select a single .nds file directly.");
            unpackZip(fs::absolute(request.rom), tmp.dir);
            request.rom = tmp.dir / L"rom.nds";
        }
        progress(18, tr(L"Vérification et lecture des données du jeu…", L"Checking and reading game data…"));
        pc::InstallFiles assets;
        if (request.rom.empty()) {
            failure = tr(L"Sélectionne la ROM européenne du jeu (.nds ou .zip).",
                         L"Select the European ROM (.nds or .zip).");
            pc::indexInstalledGame(output, assets);
        } else {
            failure = tr(L"ROM invalide. Il faut Dragon Quest V Europe (YV5P).",
                         L"Invalid ROM. Dragon Quest V Europe (YV5P) required.");
            if (pc::romGameCode(request.rom) != pc::europeanGameCode) {
                return failure;
            }
            failure = tr(L"Extraction impossible. Vérifie la ROM et l’espace libre.",
                         L"Extraction failed. Check ROM and free disk space.");
            pc::indexRom(request.rom, assets);
        }
        if (!assets.contains("data/sound/sound_data.sdat")) {
            return failure;
        }
        for (int i = 0; i < 2; ++i) {
            const auto& file = i ? request.patch : request.main;
            if (file.empty()) {
                continue;
            }
            progress(i ? 52 : 39, tr(L"Import des sons mobiles…", L"Importing mobile audio…"));
            failure =
                i ? tr(L"Patch OBB illisible ou sans sons AKB.", L"Invalid patch OBB or missing AKB audio.")
                  : tr(L"OBB principal illisible ou sans sons AKB.",
                       L"Invalid main OBB or missing AKB audio.");
            pc::indexMobileSounds(file, assets);
        }
        failure = tr(L"Création impossible. Vérifie les fichiers et l’espace libre.",
                     L"Cannot create game. Check files and disk space.");
        packAndVerify(engine, assets, ready, progress);
        assets.clear(); // close the previous game before replacing it on Windows
        failure =
            tr(L"Ferme le jeu ou choisis un autre dossier.", L"Close the game or choose a different folder.");
        if (!MoveFileExW(ready.c_str(), output.c_str(),
                         MOVEFILE_WRITE_THROUGH | (request.replace ? MOVEFILE_REPLACE_EXISTING : 0))) {
            return failure;
        }
        return nullptr;
    } catch (const std::exception&) {
        return failure;
    }
}

bool createDesktopShortcut(const Path& exe) {
    auto desktop = knownFolder(FOLDERID_Desktop);
    if (desktop.empty()) {
        return false;
    }
    auto file = desktop / L"Dragon Quest V.lnk";
    if (GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES) {
        return false;
    }
    IShellLinkW* link = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link)))) {
        return false;
    }
    IPersistFile* save = nullptr;
    bool ok = SUCCEEDED(link->SetPath(exe.c_str())) &&
              SUCCEEDED(link->SetWorkingDirectory(exe.parent_path().c_str())) &&
              SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&save))) &&
              SUCCEEDED(save->Save(file.c_str(), TRUE));
    if (save) {
        save->Release();
    }
    link->Release();
    return ok;
}
} // namespace setup
