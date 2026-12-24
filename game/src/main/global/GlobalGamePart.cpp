#include <nitro/native_g3.h>
#include "GameInfo.hpp"
#include "main/global/GlobalGamePart.hpp"
#include "main/global/Global.hpp"
#include "main/dss/DssCore.hpp"
#include "main/dss/Pad.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/Fog.hpp"
#include "main/dss/RenderObject.hpp"
#include "main/dss/SleepControl.hpp"
#include "main/dss/Sprite2D.hpp"
#include "main/dss/VramRequest.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "main/menu/MenuManager.hpp"
#include "main/menu/MenuSystem.hpp"
#include "main/object/DSSAObject.hpp"
#include "main/sound/NnsSound.hpp"
#include "main/text/TextAPI.hpp"
#include "main/window/MapPoint.hpp"
#include "nitro/g3.hpp"
#include "nitro/gx.h"
#include "nitro/os.hpp"
#include <nitro/os/interrupt.h>
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#include "Settings.hpp"
#include "main/cmn/CommonChapterTitle.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/window/ScreenEffectManager.hpp"
#endif

enum FadeResult {
    FADE_RUNNING = 0,
    FADE_END = 1,
};

inline GlobalSpriteFade::GlobalSpriteFade()
{
    sprite_[0].setPosition(0, 0);
    sprite_[0].setSize(256, 192);
    sprite_[0].texture_ = NULL;
    sprite_[0].screens_ = 1;
    sprite_[0].setColor(0, 0, 0);
    sprite_[0].setPolygonID(63);
    sprite_[0].setAlpha(0);
    sprite_[0].depth_ = 0;
    sprite_[1].setPosition(0, 0);
    sprite_[1].setSize(256, 192);
    sprite_[1].texture_ = NULL;
    sprite_[1].screens_ = 2;
    sprite_[1].setColor(0, 0, 0);
    sprite_[1].setAlpha(0);
    sprite_[1].setPolygonID(63);
    sprite_[1].depth_ = 0;
}

static void callDebugStub();
static void updatePolygonOverflow();
static void updateRenderedLines();

int g_GamePartSetupState = 2;
static unsigned int s_swapLine;
static unsigned int s_frameEndLine;
static int s_unk28;
static void (*s_callback)();
static unsigned int s_drawLine;
static unsigned int s_endLine;
static unsigned int s_renderedLines;
static int s_unk14;
static int s_textureSize;
static int s_polygonOverflow;
args::GamePart g_GamePart;
static long long s_taskTick;
static unsigned int s_lineLog[2][16];
static unsigned int s_tickLog[2][16];
GlobalSpriteFade g_GlobalSpriteFade;

ARM void args::GamePart::vf00()
{
    s_taskTick = getTick();
    initMenuSystem();
    TextAPI::Init();
    g_VramTransferManager.vblankTransfer_ = 1;
    initialize();
    g_VramTransferManager.vblankTransfer_ = 0;
    callDebugStub();
    g_NnsSound.update();
    setupMenuSystem();
    TextAPI::start();
    s_taskTick = getTick() - s_taskTick;
}

ARM void args::GamePart::initialize()
{
}

ARM void args::GamePart::vf04()
{
    s_taskTick = getTick();
    g_DebugConsole.clear();
    terminateMenuSystem();
    TextAPI::terminate();
    g_NnsSound.update();
    terminate();
    callDebugStub();
    g_NnsSound.update();
    s_taskTick = getTick() - s_taskTick;
}

ARM void args::GamePart::terminate()
{
}

ARM void args::GamePart::vf08()
{
    func_02075c44();
    func_02075d70();
    dss::g_Pad.update();
    clearOamBuffers();
    updateMenuSystem();
    TextAPI::update();
}

ARM void args::GamePart::vf10()
{
    updateSleep();
    if (GX_GetVCount() > 180) {
        while (GX_GetVCount() > 180) {
        }
    }
    s_swapLine = GX_GetVCount();
    drawMenuSystem();
    TextAPI::draw();
    func_02082604();
    onSwapBuffersPart();
    projectMapPoints();
    updateFog();
    s_drawLine = GX_GetVCount();
    OS_Wait();
    updatePolygonOverflow();
    updateRenderedLines();
    updateScreenCapture();
    s_textureSize = g_VramTransferManager.texSize_;
    g_VramTransferManager.doTransfers();
    s_frameEndLine = GX_GetVCount();
    if (REG_GFX_VTX_RAM_COUNT == 0) {
        updateDisplay();
        flushVramRequests();
    }
    g_GlobalGamePartManager.drawParts();
    s_endLine = GX_GetVCount();
}

ARM void args::GamePart::vf0c()
{
    int index = (getDisplayFrame() & 1) ? 0 : 1;
    s_tickLog[index][0] = getTick();
    s_lineLog[index][0] = GX_GetVCount();
    executeMenuSystem();
    TextAPI::execute();
    if (canExecutePart()) {
        onExecutePart();
        callDebugStub();
    }
    s_tickLog[index][1] = getTick();
    s_lineLog[index][1] = GX_GetVCount();
#ifdef DQV_NATIVE
    {
        // Towns and dungeons view one scene through the two screens' cameras.
        // Screen transition effects texture each screen with its own capture:
        // they keep the DS presentation.
        const bool effect = window::gScreenEffect.isActivate();
        const bool double3d = g_DisplayManager.plugin_ == &dss::g_DISPLAYPLUGIN_DOUBLE3D;
        const bool single3d = g_DisplayManager.plugin_ == &dss::g_DISPLAYPLUGIN_SINGLE3D;
        const bool town = gGlobalSystem.isCurrentPart(TOWN_PART) != 0;
        const bool field = gGlobalSystem.isCurrentPart(FIELD_PART) != 0;
        const bool battle = gGlobalSystem.isCurrentPart(BATTLE_PART) != 0;
        // A chapter title composes its screen from two frames (the picture and
        // the plaque come on alternate frames): it is shown as its own panel.
        const bool chapterTitle = cmn::CommonChapterTitle::getSingleton().sprite_.isLoaded() != 0;
        const bool unified = pc::dualScreen().unified;
        // The opening and the title (ceremonies) are one scene over both
        // screens too.
        const bool ceremony = gGlobalSystem.isCurrentPart(CEREMONY_PART) != 0;
        pc::setUnifiedFrame(unified && double3d && (town || ceremony) && !effect && !chapterTitle);
        pc::setWideFieldFrame(unified && double3d && field && !effect);
        // Battles never draw screen effects; the player may keep their DS layout.
        pc::setWideBattleFrame(unified && pc::gameSettings().battleLayout != pc::battleDsScreens && single3d && battle);
        // The large layout needs room beside the enlarged battle screen (16:9).
        pc::setLargeBattle(pc::gameSettings().battleLayout == pc::battleLarge && pc::dualScreen().canvasWidth >= 600);
        // Scenes without a world place their screens as panels; the monster
        // book only uses the bottom screen. The opening, the title and the
        // staff roll (ceremonies) are one tall picture over both screens: they
        // keep it whole.
        pc::setPanelLayout(unified && (chapterTitle || (!town && !field && !battle && !ceremony)));
        pc::setPanelFocus(chapterTitle || gGlobalSystem.isCurrentPart(BOOK_PART) ? 1 : -1);
        pc::setStartScreen(gGlobalSystem.isCurrentPart(GAME_START_PART) != 0);
    }
#endif
    onDrawPart();
    s_tickLog[index][2] = getTick();
    s_lineLog[index][2] = GX_GetVCount();
    setupOrtho2DFine();
    g_GlobalSpriteFade.sprite_[0].draw();
    g_GlobalSpriteFade.sprite_[1].draw();
    onWindowPart();
    s_tickLog[index][3] = getTick();
    s_lineLog[index][3] = GX_GetVCount();
    onDebugPart();
    s_tickLog[index][4] = getTick();
    s_lineLog[index][4] = GX_GetVCount();
    g_GlobalGamePartManager.updateParts();
    g_NnsSound.update();
    s_tickLog[index][5] = getTick();
    s_lineLog[index][5] = GX_GetVCount();
    if (s_callback) {
        s_callback();
    }
    while (REG_GFX_STATUS & 0x8000000) {
    }
    s_tickLog[index][6] = getTick();
    s_lineLog[index][6] = GX_GetVCount();
    s_tickLog[index][7] = getTick();
    s_lineLog[index][7] = GX_GetVCount();
    s_tickLog[index][8] = getTick();
    s_lineLog[index][8] = GX_GetVCount();
}

ARM void args::GamePart::onExecutePart()
{
}

ARM void args::GamePart::onDrawPart()
{
}

ARM void args::GamePart::onWindowPart()
{
}

ARM void args::GamePart::onDebugPart()
{
}

ARM static void callDebugStub()
{
    updateDebugHook();
}

ARM static void updatePolygonOverflow()
{
    if (!(REG_DISP3DCNT & 0x1000)) {
        s_polygonOverflow = 0;
        return;
    }
    REG_DISP3DCNT |= 0x1000;
    s_polygonOverflow = 1;
}

ARM static void updateRenderedLines()
{
    s_renderedLines = REG_RDLINES_COUNT;
}

ARM int args::GamePart::canExecutePart()
{
    return MenuManager::isExtraMenu() == 0;
}

ARM void args::GamePart::onSwapBuffersPart()
{
    BOOL enable = OS_DisableIME();
    G3_WRITE(0x50, 3);
    OS_RestoreIME(enable);
}

ARM void setFrameCallback(void (*callback)())
{
    s_callback = callback;
}

ARM int GlobalSpriteFade::isEnd()
{
    return count_ != frames_ ? FADE_RUNNING : FADE_END;
}

ARM void GlobalSpriteFade::draw()
{
}

ARM void GlobalSpriteFade::update()
{
    count_++;
    count_ = dss::clamp<int>(count_, 0, frames_);
    alpha_ = count_ * 31 / frames_;
    switch (state_) {
    case FadeEffector::FADE_NONE:
        break;
    case FadeEffector::FADE_OUT_BLACK:
        alpha_ = 31 - alpha_;
        break;
    case FadeEffector::FADE_OUT_WHITE:
        alpha_ = 31 - alpha_;
        break;
    case 6:
        alpha_ = 31 - alpha_;
        break;
    }
    alpha_ = dss::clamp<int>(alpha_, 0, 31);
    sprite_[0].setAlpha((unsigned char)alpha_);
    sprite_[1].setAlpha((unsigned char)alpha_);
}
