#include <nitro/native_g3.h>
#include "main/part/CeremonyPart.hpp"
#include "main/debug/DebugDisplay.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/Pad.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/dss/OverlaySlot.hpp"
#include "main/dss/RenderObject.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/global/Global.hpp"
#include "nitro/gx.h"
#include "nitro/gx.hpp"
#include "ov004/ceremony/CeremonySystem.hpp"
#include <nitro/os/interrupt.h>

ceremony::CeremonyPart g_CeremonyPart;

ARM void ceremony::CeremonyPart::initialize()
{
    func_02075360();
    func_0207534c();
    GX_ResetBankForTex();
    GX_ResetBankForSubObj();
    GX_ResetBankForSubBg();
    GX_SetBankForTex(GX_VRAM_AB);
    g_VramTransferManager.initVramManagers(0x40000, 0x4000);
    changeDisplayPlugin(&dss::g_DISPLAYPLUGIN_DOUBLE3D);
    setBackgroundGradientEnable(0);
    loadOverlay(DQV_OVERLAY_ID(4));
    ov004_entry();
    loadOverlay(DQV_OVERLAY_ID(19));
    ov019_entry();
    CeremonySystem::getSingleton()->initialize();
    g_Global.fadeIn(30);
    initDebugDisplay();
}

ARM void ceremony::CeremonyPart::terminate()
{
    CeremonySystem::getSingleton()->terminate();
    unloadOverlay(DQV_OVERLAY_ID(4));
    unloadOverlay(DQV_OVERLAY_ID(19));
    dss::g_Pad.setMaskL(0);
    g_VramTransferManager.onPartTerminate();
}

ARM void ceremony::CeremonyPart::onExecutePart()
{
    CeremonySystem::getSingleton()->execute();
}

ARM void ceremony::CeremonyPart::onDrawPart()
{
    CeremonySystem::getSingleton()->draw();
}

ARM void ceremony::CeremonyPart::onWindowPart()
{
}

ARM void ceremony::CeremonyPart::onDebugPart()
{
    updateDebugDisplay();
}

ARM void ceremony::CeremonyPart::onSwapBuffersPart()
{
    BOOL enable = OS_DisableIME();
    G3_WRITE(0x50, 1);
    OS_RestoreIME(enable);
}
