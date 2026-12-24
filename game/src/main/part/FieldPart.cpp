#include <nitro/native_g3.h>
#include "main/part/FieldPart.hpp"
#include "main/debug/DebugDisplay.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/Pad.hpp"
#include "main/dss/RenderObject.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/OverlaySlot.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/global/Global.hpp"
#include "nitro/gx.h"
#include "nitro/gx.hpp"
#include "ov005/fld/FieldSystem.hpp"
#include "ov005/fld/FieldWindowSystem.hpp"
#include <nitro/os/interrupt.h>

fld::FieldPart g_FieldPart;

ARM void fld::FieldPart::initialize()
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
    loadOverlay(DQV_OVERLAY_ID(5));
    ov005_entry();
    loadWindowOverlay(1);
    ov019_entry();
    FieldSystem::getSingleton()->initialize();
    FieldWindowSystem::getSingleton()->initialize();
    g_Global.fadeIn(30);
    initDebugDisplay();
}

ARM void fld::FieldPart::terminate()
{
    FieldWindowSystem::getSingleton()->terminate();
    FieldSystem::getSingleton()->terminate();
    unloadWindowOverlay();
    unloadOverlay(DQV_OVERLAY_ID(5));
    dss::g_Pad.setMaskL(0);
    g_VramTransferManager.onPartTerminate();
}

ARM void fld::FieldPart::onExecutePart()
{
    FieldSystem::getSingleton()->execute();
    FieldWindowSystem::getSingleton()->execute();
}

ARM void fld::FieldPart::onDrawPart()
{
    FieldSystem::getSingleton()->draw();
    FieldWindowSystem::getSingleton()->draw();
}

ARM void fld::FieldPart::onWindowPart()
{
}

ARM void fld::FieldPart::onDebugPart()
{
    updateDebugDisplay();
}

ARM void fld::FieldPart::onSwapBuffersPart()
{
    BOOL enable = OS_DisableIME();
    G3_WRITE(0x50, 1);
    OS_RestoreIME(enable);
}
