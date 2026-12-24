#include <nitro/native_video.h>
#include "main/dss/Fog.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/DssMath.hpp"
#include "nitro/g3.hpp"

int g_fogEnable;
dss::Fix32 g_fogRate[2];
int g_fogOffset[2];
unsigned int g_fogTable[2][8];

THUMB void initFog()
{
    g_fogEnable = 0;
    func_02075e00(0, 0, 10, 1000);
    for (signed char i = 0; i < 8; i++) {
        g_fogTable[0][i] = packRgba((unsigned char)(i * 16 + 12), (unsigned char)(i * 16 + 8), (unsigned char)(i * 16 + 4), (unsigned char)(i * 16));
    }
    func_02075eb8(g_fogTable[0]);
    *VIDEO_REG(volatile unsigned int, 0x04000358) = 0x1f7fff;
}

THUMB void setFogOffset(int side, int offset)
{
    g_fogOffset[side] = offset;
}

THUMB void setFogRate(int side, dss::Fix32 rate)
{
    for (int i = 0; i < 8; i++) {
        int a = rate.value * (i * 16) >> 12;
        a = dss::clamp<int>(a, 0, 0x7f);
        int b = dss::clamp<int>(a, 0, 0x7f);
        int g = dss::clamp<int>(a, 0, 0x7f);
        int r = dss::clamp<int>(a, 0, 0x7f);
        if (i == 7) {
            r = 0x7f;
        }
        g_fogTable[side][i] = packRgba((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
    }
}

THUMB void setFogColor(int r, int g, int b)
{
    *VIDEO_REG(volatile unsigned int, 0x04000358) = (unsigned short)(r | (g << 5) | (b << 10)) | 0x1f0000;
}

THUMB void setFogEnable(int enable)
{
    g_fogEnable = enable;
    func_02075e00(0, 0, 10, 1000);
}

THUMB void updateFog()
{
    if (g_fogEnable == 0) {
        return;
    }
    if (getDisplayFrame() & 1) {
        func_02075e00(1, 0, 10, g_fogOffset[0]);
        func_02075eb8(g_fogTable[0]);
    } else {
        func_02075e00(1, 0, 10, g_fogOffset[1]);
        func_02075eb8(g_fogTable[1]);
    }
}
