#include "main/part/BattlePart.hpp"
#include "main/btl/BattleSystemStub.hpp"
#include "main/debug/DebugDisplay.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/Pad.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/OverlaySlot.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/global/Global.hpp"
#include "nitro/gx.h"
#include "nitro/gx.hpp"
#include "nnsys/g3d.hpp"
#include "ov000/btl/BattleSystem.hpp"

btl::BattlePart g_BattlePart;

ARM void btl::BattlePart::initialize()
{
    func_02075360();
    func_0207534c();
    GX_ResetBankForTex();
    GX_ResetBankForSubObj();
    GX_ResetBankForSubBg();
    GX_SetBankForTex(GX_VRAM_ABCD);
    g_VramTransferManager.initVramManagers(0x80000, 0x4000);
    changeDisplayPlugin(&dss::g_DISPLAYPLUGIN_SINGLE3D);
    loadOverlay(DQV_OVERLAY_ID(0));
    ov000_entry();
    loadWindowOverlay(2);
    ov018_entry();
    gMenuOverlaySlot.unload();
    BattleSystem::getSingleton()->initialize();
    BattleSystemStub::getSingleton()->initialize();
    func_02082654(1);
    g_Global.fadeIn(30);
    dss::g_Pad.setMaskL(0);
    initDebugDisplay();
}

ARM void btl::BattlePart::terminate()
{
    dss::g_Pad.setMaskL(0);
    BattleSystemStub::getSingleton()->terminate();
    BattleSystem::getSingleton()->terminate();
    unloadWindowOverlay();
    unloadOverlay(DQV_OVERLAY_ID(0));
    g_VramTransferManager.onPartTerminate();
}

ARM void btl::BattlePart::onExecutePart()
{
    BattleSystem::getSingleton()->execute();
}

ARM void btl::BattlePart::onDrawPart()
{
    BattleSystem::getSingleton()->draw();
}

ARM void btl::BattlePart::onWindowPart()
{
    BattleSystemStub::getSingleton()->execute();
    BattleSystemStub::getSingleton()->draw();
}

ARM void btl::BattlePart::onDebugPart()
{
    updateDebugDisplay();
}
