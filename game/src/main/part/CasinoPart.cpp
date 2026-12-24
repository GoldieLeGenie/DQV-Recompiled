#include "main/part/CasinoPart.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/Pad.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/dss/OverlaySlot.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/global/Global.hpp"
#include "nitro/gx.h"
#include "nitro/gx.hpp"
#include "nitro/os.hpp"
#include "nnsys/g3d.hpp"
#include "ov012/casino/CasinoSystem.hpp"

casino::CasinoPart g_CasinoPart;

THUMB void casino::CasinoPart::initialize()
{
    func_02075360();
    func_0207534c();
    GX_ResetBankForTex();
    GX_ResetBankForSubObj();
    GX_ResetBankForSubBg();
    GX_SetBankForTex(GX_VRAM_AB);
    g_VramTransferManager.initVramManagers(0x40000, 0x4000);
    changeDisplayPlugin(&dss::g_DISPLAYPLUGIN_DOUBLE3D);
    getTick();
    loadOverlay(DQV_OVERLAY_ID(12));
    ov012_entry();
    loadOverlay(DQV_OVERLAY_ID(19));
    ov018_entry();
    CasinoSystem::getSingleton()->initialize();
    func_02082654(1);
    OS_Wait();
    g_Global.fadeIn(30);
}

THUMB void casino::CasinoPart::terminate()
{
    dss::g_Pad.setMaskL(0);
    CasinoSystem::getSingleton()->terminate();
    unloadOverlay(DQV_OVERLAY_ID(12));
    unloadOverlay(DQV_OVERLAY_ID(19));
    g_VramTransferManager.onPartTerminate();
}

THUMB void casino::CasinoPart::onExecutePart()
{
    CasinoSystem::getSingleton()->execute();
}

THUMB void casino::CasinoPart::onDrawPart()
{
    CasinoSystem::getSingleton()->draw();
}

THUMB void casino::CasinoPart::onWindowPart()
{
}

THUMB void casino::CasinoPart::onDebugPart()
{
}
