// Touch panel (TP_*) for the slime touch mini-game: the screen point comes from the
// mouse on the bottom screen (TouchPanel, updated by pc::setTouch).
#include "main/dss/MainHeap.hpp"
extern "C" {
#include <nitro/tp.h>
}

namespace {
TPData sample{};
}

extern "C" {
void func_020786d4() {}

int func_0207871c(TPCalibrateParam* calibrate) {
    if (calibrate) {
        *calibrate = {};
    }
    return 1;
}

void func_02078794(const TPCalibrateParam*) {}

void func_02078844() {
    sample.touch = g_TouchPanel.touch_ ? TP_TOUCH_ON : 0;
    sample.validity = 0;
    if (sample.touch) {
        sample.x = static_cast<u16>(g_TouchPanel.x_);
        sample.y = static_cast<u16>(g_TouchPanel.y_);
    }
}

unsigned int func_020788d4(TPData* result) {
    if (result) {
        *result = sample;
    }
    return TP_RESULT_SUCCESS;
}

unsigned short func_020788e8() {
    return 0;
}

void func_02078a70(TPData* disp, const TPData* raw) {
    if (disp && raw) {
        *disp = *raw;
    }
}
}
