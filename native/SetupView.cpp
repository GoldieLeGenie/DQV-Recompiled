#include "SetupView.hpp"
#include <cmath>

namespace setup {
constexpr COLORREF night = RGB(13, 20, 37), panel = RGB(23, 35, 59), lit = RGB(31, 48, 78),
                   ink = RGB(240, 245, 255), muted = RGB(168, 185, 213), gold = RGB(255, 209, 127),
                   blue = RGB(125, 201, 255);

// Double-buffer the window and its buttons so progress and hover changes don't flash.
struct Canvas {
    HDC target, dc;
    HBITMAP image;
    HGDIOBJ original;
    int w, h;

    Canvas(HDC dest, RECT r, int dpi) : target(dest), dc(CreateCompatibleDC(dest)), w(r.right), h(r.bottom) {
        image = CreateCompatibleBitmap(dest, w, h);
        original = SelectObject(dc, image);
        SetMapMode(dc, MM_ANISOTROPIC);
        SetWindowExtEx(dc, 96, 96, nullptr);
        SetViewportExtEx(dc, dpi, dpi, nullptr);
        SetBkMode(dc, TRANSPARENT);
        box(0, 0, width, height, night);
    }

    ~Canvas() {
        SetMapMode(dc, MM_TEXT);
        BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
        SelectObject(dc, original);
        DeleteObject(image);
        DeleteDC(dc);
    }

    void box(int x, int y, int a, int b, COLORREF color, int radius = 0) {
        auto old = SelectObject(dc, GetStockObject(DC_BRUSH));
        SetDCBrushColor(dc, color);
        auto pen = SelectObject(dc, GetStockObject(NULL_PEN));
        if (radius) {
            RoundRect(dc, x, y, x + a, y + b, radius * 2, radius * 2);
        } else {
            RECT r{x, y, x + a, y + b};
            FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
        }
        SelectObject(dc, pen);
        SelectObject(dc, old);
    }

    void text(const Text& s, int x, int y, int a, int b, int size, COLORREF color, int weight = 400,
              UINT align = DT_LEFT, const wchar_t* face = L"Segoe UI") {
        auto font =
            CreateFontW(-size, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
        auto old = SelectObject(dc, font);
        SetTextColor(dc, color);
        RECT r{x, y, x + a, y + b};
        DrawTextW(dc, s.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | align);
        SelectObject(dc, old);
        DeleteObject(font);
    }

    void symbol(wchar_t glyph, int x, int y, int a, int b, int size, COLORREF color) {
        text(Text(1, glyph), x, y, a, b, size, color, 400, DT_CENTER, L"Segoe MDL2 Assets");
    }
};

void landscape(Canvas& c) {
    // Pixel skyline at dusk, with a lit keep on the ridge.
    for (int y = 0; y < 136; y += 2) {
        c.box(0, y, width, 2, RGB(14 + y / 4, 24 + y / 4, 51 + y / 2));
    }
    unsigned seed = 471;
    auto random = [&](unsigned limit) {
        seed = seed * 1664525 + 1013904223;
        return (seed >> 8) % limit;
    };
    for (int i = 0; i < 100; ++i) {
        int x = random(width), y = random(102);
        if (x < 338 && y > 16 && y < 95) {
            continue;
        }
        c.box(x, y, 2, 2, i % 5 ? RGB(101, 123, 181) : ink);
        if (i % 13 == 0) {
            c.box(x - 2, y, 6, 2, gold);
            c.box(x, y - 2, 2, 6, gold);
        }
    }
    for (int i = -13; i <= 13; ++i) {
        int r = int(std::sqrt(175 - i * i));
        c.box(430 - 2 * r, 52 + i * 2, 4 * r, 2, i < 5 ? RGB(255, 234, 184) : gold);
    }
    for (int i = 0; i < 9; ++i) {
        c.box(367 + random(94), 60 + random(26), 20 + random(44), 2, RGB(76, 84, 146));
    }
    for (int x = 0; x < width; x += 3) {
        int y = 99 + int(9 * std::sin(x * .04) + 7 * std::sin(x * .076)) + random(4);
        c.box(x, y, 3, 140 - y, RGB(34, 48, 92));
    }
    auto tower = [&](int x, int y, int a) {
        c.box(x, y, a, 118 - y, night);
        c.box(x, y, 4, 110 - y, RGB(35, 44, 72));
        for (int i = 0; i <= a / 2 + 2; i += 2) {
            c.box(x + a / 2 - i, y - a - 4 + 2 * i, 2 * i, 4, night);
        }
        c.box(x + a / 2, y - a - 14, 2, 14, night);
        c.box(x + a / 2 + 2, y - a - 14, 9, 4, gold);
        for (int row = y + 6; row < 105; row += 11) {
            c.box(x + a / 2 - 1, row, 3, 5, gold);
        }
    };
    c.box(473, 82, 61, 34, night);
    tower(470, 75, 14);
    tower(491, 53, 20);
    tower(518, 68, 14);
    for (int x = 0; x < width; x += 3) {
        int y =
            117 - int(21 * std::exp(-std::pow((x - 501) / 61., 2))) + int(4 * std::sin(x * .06)) + random(4);
        c.box(x, y, 3, 142 - y, night);
        if (x > 335 && random(6) == 0) {
            for (int row = 0; row < 5; ++row) {
                c.box(x - row * 2, y - 18 + row * 4, 2 + 4 * row, 5, night);
            }
        }
    }
    c.text(L"Dragon Quest V", 28, 28, 340, 56, 39, RGB(255, 229, 169), 700, DT_LEFT, L"Georgia");
}

void paintWindow(HWND w, HDC dc, const SetupView& ui) {
    RECT r;
    GetClientRect(w, &r);
    Canvas c(dc, r, ui.dpi);
    landscape(c);
    c.text(tr(L"DOSSIER DU JEU", L"GAME FOLDER"), 30, 325, 510, 20, 12, muted, 700);
    if (ui.status.empty() && !ui.complete && !ui.busy) {
        c.text(ui.existing && ui.job.rom.empty()
                   ? tr(L"Mise à jour sans ROM. Les sauvegardes seront conservées.",
                        L"Update without a ROM. Your saves will be kept.")
               : !ui.job.main.empty() || !ui.job.patch.empty()
                   ? tr(L"Audio mobile sélectionné. Les sons DS restent disponibles.",
                        L"Mobile audio selected. DS sounds remain available.")
                   : tr(L"Le jeu se lancera automatiquement après l’installation.",
                        L"The game will launch automatically after installation."),
               18, 426, 540, 32, 14, muted, 400, DT_CENTER);
    } else {
        c.text(ui.status, 12, 426, 552, 32, 14, ui.error ? RGB(255, 158, 148) : ink, 500, DT_CENTER);
    }
}

void paintButton(DRAWITEMSTRUCT& d, const SetupView& ui) {
    Canvas c(d.hDC, d.rcItem, ui.dpi);
    int id = d.CtlID, a = MulDiv(c.w, 96, ui.dpi), b = MulDiv(c.h, 96, ui.dpi);
    bool hot = (ui.hover == id || d.itemState & ODS_SELECTED) && !(d.itemState & ODS_DISABLED);
    bool focus = (d.itemState & ODS_FOCUS) && !(d.itemState & ODS_NOFOCUSRECT);
    auto bg = hot ? lit : panel;
    if (id == IDC_DROP_AREA) {
        c.box(0, 0, a, b, hot || focus ? blue : RGB(66, 109, 155), 14);
        c.box(1, 1, a - 2, b - 2, bg, 13);
        if (ui.complete || ui.busy) {
            c.symbol(ui.complete ? 0xe73e : 0xe895, 0, 0, 78, b, 22, blue);
            c.text(ui.complete ? L"DragonQuestV.exe" : tr(L"Installation en cours…", L"Installing…"), 80, 0,
                   a - 90, b, 16, ink, 600);
        } else if (ui.empty()) {
            c.symbol(0xe898, 0, 22, a, 44, 35, blue);
            c.text(tr(L"Dépose tes fichiers ici", L"Drop your files here"), 0, 71, a, 30, 22, ink, 600,
                   DT_CENTER);
            c.text(tr(L"ROM Europe (.nds ou .zip)   +   Audio mobile (.obb) en option",
                      L"European ROM (.nds or .zip)   +   Optional mobile audio (.obb)"),
                   0, 105, a, 24, 15, muted, 400, DT_CENTER);
            c.text(tr(L"Parcourir les fichiers", L"Browse files"), 0, 139, a, 26, 15, blue, 600, DT_CENTER);
        } else {
            c.symbol(0xe710, 68, 0, 32, b, 17, blue);
            c.text(tr(L"Déposer ou choisir d’autres fichiers", L"Drop or choose more files"), 100, 0, a - 110,
                   b, 16, blue, 600);
        }
    } else if (id >= IDC_ROM && id <= IDC_PATCH_OBB) {
        c.box(0, 0, a, b, bg, 8);
        c.text(id == IDC_ROM        ? L"ROM"
               : id == IDC_MAIN_OBB ? L"AUDIO"
                                    : L"PATCH",
               15, 0, 60, b, 12, blue, 700);
        c.text(ui.file(id).filename().wstring(), 79, 0, a - 128, b, 15, ink);
        if (!ui.busy && !ui.complete) {
            c.symbol(0xe711, a - 44, 0, 40, b, 13, hot ? gold : muted);
        }
    } else if (id == IDC_GAME_FOLDER) {
        c.box(0, 0, a, b, bg, 8);
        c.symbol(0xe838, 5, 0, 36, b, 18, gold);
        auto path = ui.job.folder.wstring();
        const auto local = knownFolder(FOLDERID_LocalAppData).wstring();
        if (!local.empty() && path.starts_with(local + L"\\")) {
            path.replace(0, local.size(), L"%LOCALAPPDATA%");
        }
        c.text(path, 46, 0, a - 142, b, 14, ink, 400, DT_PATH_ELLIPSIS);
        c.text(tr(L"Modifier", L"Change"), a - 89, 0, 84, b, 14, blue, 600, DT_CENTER);
    } else if (id == IDC_DESKTOP_LINK) {
        c.symbol(ui.link ? 0xe73a : 0xe739, 0, 0, 23, b, 17, hot || ui.link ? gold : muted);
        c.text(tr(L"Créer un raccourci sur le bureau", L"Create a desktop shortcut"), 30, 0, a - 32, b, 14,
               ink);
    } else if (id == IDOK) {
        if (ui.busy) {
            c.box(0, 0, a, b, panel, 10);
            c.box(0, 0, a * ui.percent / 100, b, RGB(47, 94, 145), 10);
            c.text(std::to_wstring(ui.percent) + L" %", 0, 0, a, b, 17, ink, 600, DT_CENTER);
        } else {
            c.box(0, 0, a, b, hot ? RGB(255, 226, 165) : gold, 10);
            wchar_t label[128];
            GetWindowTextW(d.hwndItem, label, 128);
            c.text(label, 0, 0, a, b, 18, night, 700, DT_CENTER);
            c.symbol(0xe72a, a - 52, 0, 40, b, 18, night);
        }
    }
    if (focus && id != IDC_DROP_AREA) {
        RECT r{6, 5, a - 6, b - 5};
        DrawFocusRect(c.dc, &r);
    }
}
} // namespace setup
