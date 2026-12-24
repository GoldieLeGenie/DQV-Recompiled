#include "main/dss/ArrayWarning.hpp"
#ifdef DQV_NATIVE
#include <stdexcept>
#include <string>
#endif
#include "main/dss/DssUtils.hpp"

int g_arrayErrorEnabled = 1;
int g_arrayErrorCount;
ArrayWarning g_arrayErrors[16];

ARM void setArrayErrorEnabled(int enable)
{
    g_arrayErrorEnabled = enable;
}

ARM void addArrayError(int index, int size, unsigned int caller)
{
    if (g_arrayErrorCount < 16) {
        g_arrayErrors[g_arrayErrorCount].index_ = index;
        g_arrayErrors[g_arrayErrorCount].size_ = size;
        g_arrayErrors[g_arrayErrorCount].caller_ = caller;
    }
    g_arrayErrorCount++;
}

ARM ArrayWarning* getArrayError(int index)
{
    return &g_arrayErrors[index];
}

ARM int getArrayErrorCount()
{
    return g_arrayErrorCount;
}

ARM void reportArrayError(int index, int size)
{
#ifdef DQV_NATIVE
    throw std::out_of_range("Game array index " + std::to_string(index) + " / " + std::to_string(size));
#else
    register unsigned int caller = 0;
    asm { mov caller, lr }
    if (g_arrayErrorEnabled != 0) {
        addArrayError(index, size, caller);
        char buf[0x40];
        dss::sprintf_s(buf, sizeof(buf), "ARRAY ERROR %d/%d %08x !!!!", index, size, caller);
        if (g_arrayErrorEnabled == 1) {
            (void)buf;                          // printed in the debug build
        }
    }
#endif
}
