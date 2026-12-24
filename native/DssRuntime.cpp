#include <cstring>
#include "NitroVideo.hpp"
#include "NitroGeometry.hpp"
#include "main/dss/DssCore.hpp"
#include <nitro/native_video.h>
#include <array>
#include <vector>
extern "C" {
void GX_Init();
void GX_DispOff();
void GX_SetBankForLcdc(int);
int GX_VBlankIntr(int);
}
int g_mainExArenaEnabled = 0;

// These hooks are empty in the original retail game as well.
void initDebugHook() {}

void updateDebugHook() {}

void debugPrintfStub(const char*, ...) {}

int getTick() {
    return static_cast<int>(func_020885e0());
}

void initSystem(int extendedArena) {
    // Host heaps, files, clock and graphics contexts are established by main.
    (void)pc::activeVideo();
    (void)pc::activeGeometry();
    g_mainExArenaEnabled = extendedArena != 0;
    GX_Init();
    func_020743b4(-1);
    GX_DispOff();
    *VIDEO_REG(u32, 0x04001000) &= ~0x10000u;
    GX_VBlankIntr(1);
    // Keep the original sound initialization; its native backend must exist
    // before this application's startup can be considered operational.
    func_0207b328();
}

void clearVram() {
    auto& video = pc::activeVideo();
    GX_SetBankForLcdc(0x1ff);
    std::vector<std::uint8_t> zero(0xa4000);
    video.write(0x06800000, zero);
    func_02075550();
    std::array<std::uint8_t, 0x800> oam{};
    for (std::size_t i = 0; i < oam.size(); i += 4) {
        oam[i] = 0xc0;
    }
    video.write(0x07000000, oam);
    video.write(0x05000000, {zero.data(), 0x800});
}

// 3D init as in the DQ V DssCore: G3X, then NNS G3D (which resets the global 3D state).
extern "C" void func_020827ac(void);

void resetBgObjVram() {
    func_02075b38();
    func_02075cd8();
    func_020827ac();
    *VIDEO_REG(u32, 0x04000000) &= ~0x3f000000u;
}

void setMainBrightness(int brightness) {
    func_0207438c(VIDEO_REG(u16, 0x0400006c), brightness);
}

void setSubBrightness(int brightness) {
    func_0207438c(VIDEO_REG(u16, 0x0400106c), brightness);
}

// DS Protect (flash cart detection): the PC build always reports a genuine card (0;
// a detection makes every save restart the game and locks the pad: ProtectCheck).
extern "C" int func_02007e74(int) {
    return 0;
}

extern "C" char* func_0207c2d0(const char* str, const char* sub) {
    return const_cast<char*>(std::strstr(str, sub));
}
