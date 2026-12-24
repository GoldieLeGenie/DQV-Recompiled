#include "main/part/TownPart.hpp"
#include "main/debug/DebugDisplay.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/dss/DssCore.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/MainHeap.hpp"
#include "main/dss/OverlaySlot.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/global/Global.hpp"
#include "main/sound/NnsSound.hpp"
#include "nitro/gx.h"
#include "nitro/gx.hpp"
#include "nnsys/g3d.hpp"
#include "ov001/town/TownSystem.hpp"
#include "ov001/town/TownWindowSystem.hpp"

static unsigned int s_minFreeSize = 0x100000;
twn::TownPart g_TownPart;

ARM void twn::TownPart::initialize()
{
    func_02075360();
    func_0207534c();
    GX_ResetBankForTex();
    GX_ResetBankForSubObj();
    GX_ResetBankForSubBg();
    GX_SetBankForTex(GX_VRAM_AB);
    g_VramTransferManager.initVramManagers(0x40000, 0x4000);
    changeDisplayPlugin(&dss::g_DISPLAYPLUGIN_DOUBLE3D);
    g_NnsSound.update();
    getTick();
    loadOverlay(DQV_OVERLAY_ID(1));
    ov001_entry();
    loadWindowOverlay(1);
    ov019_entry();
    getTick();
    twn::TownSystem::getSingleton().initialize();
    twn::TownWindowSystem::getSingleton().initialize();
    func_02082654(1);
    g_Global.fadeIn(33);
    if (getAppHeapTotalFreeSize(&g_MainHeap) < s_minFreeSize) {
        s_minFreeSize = getAppHeapTotalFreeSize(&g_MainHeap);
    }
    initDebugDisplay();
}

ARM void twn::TownPart::terminate()
{
    twn::TownWindowSystem::getSingleton().terminate();
    twn::TownSystem::getSingleton().terminate();
    g_NnsSound.update();
    getTick();
    gMenuOverlaySlot.unload();
    unloadWindowOverlay();
    unloadOverlay(DQV_OVERLAY_ID(1));
    g_VramTransferManager.onPartTerminate();
}

ARM void twn::TownPart::onExecutePart()
{
    twn::TownSystem::getSingleton().execute();
}

ARM void twn::TownPart::onDrawPart()
{
    twn::TownSystem::getSingleton().draw();
}

ARM void twn::TownPart::onWindowPart()
{
}

ARM void twn::TownPart::onDebugPart()
{
    twn::TownSystem::getSingleton().debug();
    updateDebugDisplay();
}
