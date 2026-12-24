#pragma once
#include "Setup.hpp"

namespace setup {
// All layout coordinates are in 96-dpi units.
constexpr int width = 576, height = 534;

struct SetupView {
    InstallRequest job;
    Path exe;
    Text status;
    bool busy = false, complete = false, link = true, error = false, existing = false;
    int hover = 0, percent = 0, dpi = 96;

    int px(int n) const {
        return MulDiv(n, dpi, 96);
    }

    const Path& file(int id) const {
        return id == IDC_ROM ? job.rom : id == IDC_MAIN_OBB ? job.main : job.patch;
    }

    bool empty() const {
        return job.rom.empty() && job.main.empty() && job.patch.empty();
    }
};

void paintWindow(HWND window, HDC dc, const SetupView& ui);
void paintButton(DRAWITEMSTRUCT& item, const SetupView& ui);
} // namespace setup
