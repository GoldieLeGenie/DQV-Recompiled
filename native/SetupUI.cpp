#include "SetupView.hpp"
#include "AssetPack.hpp"
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <algorithm>
#include <thread>
#pragma comment(lib, "dwmapi.lib")
// clang-format off
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' " \
                        "version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
// clang-format on

namespace setup {
namespace {
SetupView ui;

LRESULT CALLBACK handleControlMouse(HWND child, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_MOUSEMOVE && ui.hover != GetDlgCtrlID(child)) {
        ui.hover = GetDlgCtrlID(child);
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, child};
        TrackMouseEvent(&track);
        InvalidateRect(child, nullptr, FALSE);
    }
    if (msg == WM_MOUSELEAVE) {
        if (ui.hover == GetDlgCtrlID(child)) {
            ui.hover = 0;
        }
        InvalidateRect(child, nullptr, FALSE);
    }
    if (msg == WM_SETCURSOR) {
        SetCursor(LoadCursorW(nullptr, IDC_HAND));
        return TRUE;
    }
    if (msg == WM_DROPFILES) {
        return SendMessageW(GetParent(child), msg, wp, lp);
    }
    return DefSubclassProc(child, msg, wp, lp);
}

void refreshControls(HWND w) {
    auto place = [&](int id, int y, int h, const Text& label) {
        HWND ctrl = GetDlgItem(w, id);
        SetWindowTextW(ctrl, label.c_str());
        MoveWindow(ctrl, ui.px(28), ui.px(y), ui.px(width - 56), ui.px(h), FALSE);
        EnableWindow(ctrl, !ui.busy && (!ui.complete || id == IDOK));
        ShowWindow(ctrl, h ? SW_SHOWNA : SW_HIDE);
    };
    int top = 134;
    for (int id = IDC_ROM; id <= IDC_PATCH_OBB; ++id) {
        auto& f = ui.file(id);
        bool show = !f.empty();
        place(id, top, show ? 39 : 0, tr(L"Retirer ", L"Remove ") + f.filename().wstring());
        if (show) {
            top += 45;
        }
    }
    place(IDC_DROP_AREA, top, 316 - top,
          tr(L"Choisir une ROM ou des fichiers OBB", L"Select ROM or OBB files"));
    place(IDC_GAME_FOLDER, 350, 40, ui.job.folder.wstring());
    place(IDC_DESKTOP_LINK, 396, 28, tr(L"Raccourci sur le bureau", L"Desktop shortcut"));
    place(IDOK, 463, 48,
          ui.complete                         ? tr(L"Lancer le jeu", L"Play game")
          : ui.existing && ui.job.rom.empty() ? tr(L"Mettre à jour et jouer", L"Update and play")
                                              : tr(L"Installer et jouer", L"Install and play"));
    RedrawWindow(w, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

// A drop is atomic. Only commit the new paths after the entire selection is valid.
Path* destinationFor(InstallRequest& request, const Path& file) {
    const auto extension = file.extension().wstring();
    if (!_wcsicmp(extension.c_str(), L".nds") || !_wcsicmp(extension.c_str(), L".zip")) {
        return &request.rom;
    }
    if (_wcsicmp(extension.c_str(), L".obb")) {
        return nullptr;
    }
    const auto name = file.filename().wstring();
    return !_wcsnicmp(name.c_str(), L"patch", 5) ? &request.patch : &request.main;
}

void selectFiles(HWND w, const std::vector<Path>& paths) {
    InstallRequest selection;
    for (const auto& path : paths) {
        auto* slot = destinationFor(selection, path);
        if (!slot || !fs::is_regular_file(path)) {
            ui.status = tr(L"Formats acceptés : .nds, .zip et .obb", L"Supported files: .nds, .zip and .obb");
            ui.error = true;
            refreshControls(w);
            return;
        }
        if (!slot->empty()) {
            ui.status = tr(L"Choisis un seul fichier par type (ROM, main, patch).",
                           L"Choose one file per type (ROM, main, patch).");
            ui.error = true;
            refreshControls(w);
            return;
        }
        *slot = path;
    }
    if (!selection.rom.empty()) {
        ui.job.rom = selection.rom;
    }
    if (!selection.main.empty()) {
        ui.job.main = selection.main;
    }
    if (!selection.patch.empty()) {
        ui.job.patch = selection.patch;
    }
    ui.error = false;
    ui.status.clear();
    refreshControls(w);
}

void browse(HWND w) {
    std::vector<wchar_t> path(65536);
    OPENFILENAMEW dlg{sizeof(dlg)};
    dlg.hwndOwner = w;
    dlg.lpstrFile = path.data();
    dlg.nMaxFile = DWORD(path.size());
    dlg.lpstrFilter = L"Dragon Quest V (*.nds, *.zip, *.obb)\0*.nds;*.zip;*.obb\0";
    dlg.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_ALLOWMULTISELECT;
    if (!GetOpenFileNameW(&dlg)) {
        return;
    }
    std::vector<Path> files;
    auto p = path.data() + wcslen(path.data()) + 1;
    if (!*p) {
        files.emplace_back(path.data());
    }
    for (; *p; p += wcslen(p) + 1) {
        files.push_back(Path(path.data()) / p);
    }
    selectFiles(w, files);
}

void chooseFolder(HWND w) {
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) {
        return;
    }
    dlg->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    IShellItem* item = nullptr;
    if (SUCCEEDED(dlg->Show(w)) && SUCCEEDED(dlg->GetResult(&item))) {
        PWSTR path = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
            ui.job.folder = path;
            CoTaskMemFree(path);
            ui.existing = pc::hasAssetPack(ui.job.folder / gameFilename);
            ui.status.clear();
            refreshControls(w);
        }
        item->Release();
    }
    dlg->Release();
}

void play(HWND w) {
    if (INT_PTR(ShellExecuteW(w, L"open", ui.exe.c_str(), nullptr, ui.job.folder.c_str(), SW_SHOW)) > 32) {
        EndDialog(w, 0);
    } else {
        ui.status = tr(L"Jeu installé. Impossible de le lancer, réessaie ci-dessous.",
                       L"Game installed. Could not launch it. Try again below.");
        ui.error = true;
        refreshControls(w);
        SetFocus(GetDlgItem(w, IDOK));
    }
}

void startInstallation(HWND w) {
    if (ui.complete) {
        play(w);
        return;
    }
    ui.exe = ui.job.folder / gameFilename;
    InstallRequest request = ui.job;
    if (fs::exists(ui.exe)) {
        if (!fs::is_regular_file(ui.exe) || !pc::hasAssetPack(ui.exe)) {
            ui.status = tr(L"Exécutable non reconnu. Choisis un autre dossier.",
                           L"Unrecognized executable. Choose another folder.");
            ui.error = true;
            refreshControls(w);
            return;
        }
        if (MessageBoxW(
                w,
                tr(L"Remplacer le jeu ? Les sauvegardes seront conservées. Avec une nouvelle ROM, sélectionne à nouveau les sons souhaités.",
                   L"Replace the game? Saves will be kept. With a new ROM, select any desired audio files again."),
                L"DQV-PC", MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) {
            return;
        }
        request.replace = true;
    } else if (request.rom.empty()) {
        ui.status =
            tr(L"Dépose la ROM européenne du jeu (.nds ou .zip).", L"Drop your European ROM (.nds or .zip).");
        ui.error = true;
        refreshControls(w);
        return;
    }
    ui.busy = true;
    ui.error = false;
    ui.status.clear();
    ui.percent = 0;
    refreshControls(w);
    std::thread([request, w] {
        auto error = install(request, w);
        PostMessageW(w, finishedMessage, 0, LPARAM(error));
    }).detach();
}

void initializeDialog(HWND w) {
    BOOL dark = TRUE;
    DwmSetWindowAttribute(w, 20, &dark, sizeof(dark));
    SendMessageW(w, WM_SETICON, ICON_BIG, LPARAM(LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1))));
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    RECT outer{}, client{};
    GetWindowRect(w, &outer);
    GetClientRect(w, &client);
    int dx = outer.right - outer.left - client.right, dy = outer.bottom - outer.top - client.bottom;
    ui.dpi = std::min({int(GetDpiForWindow(w)), int((work.bottom - work.top - dy) * 96 / height),
                       int((work.right - work.left - dx) * 96 / width)});
    const int windowWidth = ui.px(width) + dx;
    const int windowHeight = ui.px(height) + dy;
    SetWindowPos(w, nullptr, (work.left + work.right - windowWidth) / 2,
                 (work.top + work.bottom - windowHeight) / 2, windowWidth, windowHeight, SWP_NOZORDER);
    for (int id :
         {IDC_ROM, IDC_MAIN_OBB, IDC_PATCH_OBB, IDC_DROP_AREA, IDC_GAME_FOLDER, IDC_DESKTOP_LINK, IDOK}) {
        SetWindowSubclass(GetDlgItem(w, id), handleControlMouse, 1, 0);
    }
    ui.job.folder = knownFolder(FOLDERID_LocalAppData) / L"Programs" / L"Dragon Quest V";
    ui.existing = pc::hasAssetPack(ui.job.folder / gameFilename);
    DragAcceptFiles(w, TRUE);
    refreshControls(w);
    SetFocus(GetDlgItem(w, IDC_DROP_AREA));
}

void handleDrop(HWND w, HDROP drop) {
    std::vector<Path> paths;
    UINT n = DragQueryFileW(drop, 0xffffffff, nullptr, 0);
    if (!ui.busy && !ui.complete) {
        for (UINT i = 0; i < n; ++i) {
            Text file(DragQueryFileW(drop, i, nullptr, 0) + 1, 0);
            file.resize(DragQueryFileW(drop, i, file.data(), UINT(file.size())));
            paths.emplace_back(file);
        }
    }
    DragFinish(drop);
    if (!paths.empty()) {
        selectFiles(w, paths);
    }
}

void handleCommand(HWND w, int id) {
    if (ui.busy) {
        return;
    }

    if (id == IDCANCEL) {
        EndDialog(w, 0);
    } else if (id == IDOK) {
        startInstallation(w);
    } else if (!ui.complete) {
        if (id == IDC_DROP_AREA) {
            browse(w);
        } else if (id == IDC_GAME_FOLDER) {
            chooseFolder(w);
        } else if (id == IDC_DESKTOP_LINK) {
            ui.link = !ui.link;
            InvalidateRect(GetDlgItem(w, id), nullptr, FALSE);
        } else if (id >= IDC_ROM && id <= IDC_PATCH_OBB) {
            if (id == IDC_ROM) {
                ui.job.rom.clear();
            } else if (id == IDC_MAIN_OBB) {
                ui.job.main.clear();
            } else {
                ui.job.patch.clear();
            }
            ui.status.clear();
            refreshControls(w);
            SetFocus(GetDlgItem(w, IDC_DROP_AREA));
        }
    }
}

INT_PTR CALLBACK dialogProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    try {
        switch (msg) {
            case WM_INITDIALOG:
                initializeDialog(w);
                return FALSE;
            case WM_ERASEBKGND:
                return TRUE;
            case WM_PAINT: {
                PAINTSTRUCT ps;
                auto dc = BeginPaint(w, &ps);
                paintWindow(w, dc, ui);
                EndPaint(w, &ps);
                return TRUE;
            }
            case WM_PRINTCLIENT:
                paintWindow(w, HDC(wp), ui);
                return TRUE;
            case WM_DRAWITEM:
                paintButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lp), ui);
                return TRUE;
            case WM_DROPFILES:
                handleDrop(w, HDROP(wp));
                return TRUE;
            case WM_CLOSE:
                if (!ui.busy) {
                    EndDialog(w, 0);
                }
                return TRUE;
            case progressMessage:
                ui.percent = int(wp);
                ui.status = reinterpret_cast<const wchar_t*>(lp);
                InvalidateRect(w, nullptr, FALSE);
                InvalidateRect(GetDlgItem(w, IDOK), nullptr, FALSE);
                return TRUE;
            case finishedMessage:
                ui.busy = false;
                ui.error = lp != 0;
                ui.complete = !lp;
                if (ui.error) {
                    ui.status = reinterpret_cast<const wchar_t*>(lp);
                    refreshControls(w);
                    SetFocus(GetDlgItem(w, IDOK));
                    return TRUE;
                }
                if (ui.link) {
                    createDesktopShortcut(ui.exe);
                }
                play(w);
                return TRUE;
            case WM_COMMAND:
                handleCommand(w, LOWORD(wp));
                return TRUE;
        }
    } catch (...) {
        ui.busy = false;
        ui.error = true;
        ui.status = tr(L"Vérifie les fichiers sélectionnés.", L"Check the selected files.");
        refreshControls(w);
    }
    return FALSE;
}
} // namespace
} // namespace setup

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    SetProcessDPIAware();
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
        return 1;
    }
    auto result = DialogBoxW(instance, MAKEINTRESOURCEW(IDD_SETUP), nullptr, setup::dialogProc);
    CoUninitialize();
    return result == -1 ? 1 : 0;
}
