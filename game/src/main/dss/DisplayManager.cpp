#include <nitro/native_video.h>
#include "main/dss/DisplayManager.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "nitro/g2.hpp"

inline int dss::DisplayPlugin::getType()
{
    return type_;
}

THUMB DisplayManager::DisplayManager()
{
    oam_[0].init();
    oam_[1].init();
    changeDisplayPlugin(NULL);
    setBackdropColor(0);
    setBackdropColor2(0x7c0f);
    g_DisplayManager.capture_ = 0;
    g_DisplayManager.captureStep_ = 0;
    g_DisplayManager.captureX_ = -4;
    g_DisplayManager.captureY_ = -4;
    g_DisplayManager.blendA_ = 10;
    g_DisplayManager.blendB_ = 5;
}

DisplayManager g_DisplayManager;

THUMB void getCaptureOffset(int* x, int* y)
{
    *x = g_DisplayManager.captureX_;
    *y = g_DisplayManager.captureY_;
}

THUMB void setCaptureOffset(int x, int y)
{
    g_DisplayManager.captureX_ = x;
    g_DisplayManager.captureY_ = y;
}

THUMB void resetCaptureOffset()
{
    g_DisplayManager.captureX_ = -4;
    g_DisplayManager.captureY_ = -4;
}

THUMB void changeDisplayPlugin(dss::DisplayPlugin* plugin)
{
    DisplayManager* display = &g_DisplayManager;
    initScreenBuffer(&g_DisplayManager.screen_, g_DisplayManager.screenData_, 32, 48);
    g_DisplayManager.nextPlugin_ = plugin;
    g_DisplayManager.plugin_ = plugin;
    g_DisplayManager.frame_ = 0;
    g_DisplayManager.blendMode_ = 0;
    setDisplayBlendMode(2);
    setBackdropColor(0);
    if (plugin == NULL) {
        return;
    }
    plugin->initialize();
    VIDEO_FILL32(0xc0, 0x07000000, 0x400);
    VIDEO_FILL32(0xc0, 0x07000400, 0x400);
    display->oam_[0].clear();
    display->oam_[1].clear();
}

THUMB void clearOamBuffers()
{
    g_DisplayManager.oam_[0].clear();
    g_DisplayManager.oam_[1].clear();
}

THUMB void updateDisplay()
{
    DisplayManager* display = &g_DisplayManager;
    if (isDisplayTextReady()) {
        int odd = getDisplayFrame() & 1;
        int bg = getTextBgAtY(odd * 192);
        if (bg != -1) {
            requestVramCopy(getBgScreenVramType(bg), 0, display->screenData_[odd], sizeof(display->screenData_[0]));
        }
    }
    if (!(display->frame_ & 1) && display->plugin_ != display->nextPlugin_) {
        if (display->plugin_ != NULL) {
            display->plugin_->finalize();
        }
        setWindow0Enable(0);
        setWindow1Enable(0);
        changeDisplayPlugin(display->nextPlugin_);
    }
    display->plugin_->update(display->frame_);
    display->plugin_->updateDisplayText();
    display->frame_++;
    getBgPaletteBuffer(1)->setColor(0, 0, display->backColor_);
    getBgPaletteBuffer(5)->setColor(0, 0, display->backColor_);
    display->bgPalette_[0].requestTransfer(0xf);
    display->bgPalette_[1].requestTransfer(0x1f);
    display->objPalette_[0].requestTransfer(0xe);
    display->objPalette_[1].requestTransfer(0x1e);
    display->oam_[0].requestTransfer(0x12);
    display->oam_[1].requestTransfer(0x22);
    G2_SetWndOutsidePlane(0x1f, 1);
    int window0 = display->windowEnable_[0];
    int window1 = display->windowEnable_[1];
    if (display->plugin_ == &dss::g_DISPLAYPLUGIN_DOUBLE3D && (getDisplayFrame() & 1) == 1) {
        window0 = 0;
        window1 = 0;
    }
    if (window0 != 0) {
        G2_SetWnd0InsidePlane(display->window_[0].plane_, 1);
        G2_SetWnd0Position(display->window_[0].x_, display->window_[0].y_, display->window_[0].x_ + display->window_[0].w_,
                           display->window_[0].y_ + display->window_[0].h_);
    } else {
        G2_SetWnd0InsidePlane(0x1f, 1);
        G2_SetWnd0Position(0, 0, 0, 0);
    }
    if (window1 != 0) {
        G2_SetWnd1InsidePlane(display->window_[1].plane_, 1);
        G2_SetWnd1Position(display->window_[1].x_, display->window_[1].y_, display->window_[1].x_ + display->window_[1].w_,
                           display->window_[1].y_ + display->window_[1].h_);
    } else {
        G2_SetWnd1InsidePlane(0x1f, 1);
        G2_SetWnd1Position(0, 0, 0, 0);
    }
}

THUMB void requestDisplayPlugin(dss::DisplayPlugin* plugin)
{
    g_DisplayManager.nextPlugin_ = plugin;
}

THUMB int isDisplayTextReady()
{
    DisplayManager* display = &g_DisplayManager;
    if (display->text_.type_ == 0) {
        return 0;
    }
    return display->plugin_ == display->nextPlugin_;
}

THUMB int getDisplayFrame()
{
    return g_DisplayManager.frame_;
}

THUMB void setBackdropColor(unsigned short color)
{
    g_DisplayManager.backColor_ = color;
}

THUMB void setBackdropColor2(unsigned short value)
{
    g_DisplayManager.backColor2_ = value;
}

THUMB void setDisplayBlendMode(int mode)
{
    DisplayManager* display = &g_DisplayManager;
    *VIDEO_REG(volatile unsigned short, 0x04000050) = 0;
    *VIDEO_REG(volatile unsigned short, 0x04001050) = 0;
    if (display->blendMode_ == 1) {
        mode = 1;
    }
    int eva = display->blendA_;
    int evb = display->blendB_;
    switch (mode) {
    case 0:
        break;
    case 1:
        func_02075aa0(VIDEO_REG(unsigned int, 0x04001050), 0x3d, -8);
        break;
    case 2:
        _G2_SetBlend(VIDEO_REG(unsigned int, 0x04000050), 5, 0x3b, eva, evb);
        _G2_SetBlend(VIDEO_REG(unsigned int, 0x04001050), 5, 0x3b, eva, evb);
        break;
    case 3:
        _G2_SetBlend(VIDEO_REG(unsigned int, 0x04000050), 1, 0x3e, eva, evb);
        _G2_SetBlend(VIDEO_REG(unsigned int, 0x04001050), 1, 0x3e, eva, evb);
        break;
    }
}

THUMB PaletteBuffer* getBgPaletteBuffer(int bg)
{
    DisplayManager* display = &g_DisplayManager;
    switch (bg) {
    case 0:
        return &display->bgPalette_[0];
    case 1:
        return &display->bgPalette_[0];
    case 2:
        return &display->bgPalette_[0];
    case 3:
        return &display->bgPalette_[0];
    case 4:
        return &display->bgPalette_[1];
    case 5:
        return &display->bgPalette_[1];
    case 6:
        return &display->bgPalette_[1];
    case 7:
        return &display->bgPalette_[1];
    }
    return NULL;
}

THUMB PaletteBuffer* getObjPaletteBuffer(int screen)
{
    DisplayManager* display = &g_DisplayManager;
    switch (screen) {
    case 0:
        return &display->objPalette_[0];
    case 1:
        return &display->objPalette_[1];
    }
    return NULL;
}

THUMB OamBuffer* getOamBuffer(int screen)
{
    DisplayManager* display = &g_DisplayManager;
    switch (screen) {
    case 0:
        return &display->oam_[0];
    case 1:
        return &display->oam_[1];
    }
    return NULL;
}

THUMB OamBuffer* getOamBufferAtY(int y)
{
    DisplayManager* display = &g_DisplayManager;
    int screen = 0;
    if (display->plugin_ == NULL) {
        return NULL;
    }
    if (display->nextPlugin_ == NULL) {
        return NULL;
    }
    if (y < 0) {
        return NULL;
    }
    if (y >= 384) {
        return NULL;
    }
    switch (display->text_.type_) {
    case 0:
        return NULL;
    case 1:
        if (y >= 192) {
            screen = 1;
        }
        break;
    case 2:
        if (y < 192) {
            screen = 1;
        }
        break;
    case 3:
        if ((getDisplayFrame() & 1) == 0) {
            if (y >= 192) {
                return NULL;
            }
        } else {
            if (y < 192) {
                return NULL;
            }
        }
        screen = 0;
        break;
    }
    switch (screen) {
    case 0:
        return &display->oam_[0];
    case 1:
        return &display->oam_[1];
    }
    return NULL;
}

THUMB int getTextBgAtY(int y)
{
    DisplayManager* display = &g_DisplayManager;
    int ret = 0;
    if (display->plugin_ == NULL) {
        return -1;
    }
    if (display->nextPlugin_ == NULL) {
        return -1;
    }
    if (y < 0) {
        return -1;
    }
    if (y >= 384) {
        return -1;
    }
    switch (display->text_.type_) {
    case 0:
        ret = -1;
        break;
    case 1:
        ret = y < 192 ? display->text_.screen1_ : display->text_.screen2_;
        break;
    case 2:
        ret = y < 192 ? display->text_.screen2_ : display->text_.screen1_;
        break;
    case 3:
        if ((getDisplayFrame() & 1) == 0) {
            if (y >= 192) {
                return -1;
            }
        } else {
            if (y < 192) {
                return -1;
            }
        }
        ret = display->text_.screen1_;
        break;
    }
    return ret;
}

THUMB int getTextBackBgAtY(int y)
{
    DisplayManager* display = &g_DisplayManager;
    int ret = 0;
    if (display->plugin_ == NULL) {
        return -1;
    }
    if (display->nextPlugin_ == NULL) {
        return -1;
    }
    if (y < 0) {
        return -1;
    }
    if (y >= 384) {
        return -1;
    }
    switch (display->text_.type_) {
    case 0:
        ret = -1;
        break;
    case 1:
        ret = y < 192 ? display->text_.backScreen1_ : display->text_.backScreen2_;
        break;
    case 2:
        ret = y < 192 ? display->text_.backScreen2_ : display->text_.backScreen1_;
        break;
    case 3:
        if ((getDisplayFrame() & 1) == 0) {
            if (y >= 192) {
                return -1;
            }
        } else {
            if (y < 192) {
                return -1;
            }
        }
        ret = display->text_.backScreen1_;
        break;
    }
    return ret;
}

THUMB void setDisplayTextBgs(int type, int screen1, int screen2, int backScreen1, int backScreen2, int iconEnabled)
{
    g_DisplayManager.text_.type_ = type;
    g_DisplayManager.text_.screen1_ = screen1;
    g_DisplayManager.text_.screen2_ = screen2;
    g_DisplayManager.text_.backScreen1_ = backScreen1;
    g_DisplayManager.text_.backScreen2_ = backScreen2;
    g_DisplayManager.text_.iconEnabled_ = iconEnabled;
}

THUMB int isDisplayIconEnabled()
{
    return g_DisplayManager.text_.iconEnabled_;
}

THUMB ScreenBuffer* getDebugScreenBuffer()
{
    return &g_DisplayManager.screen_;
}

THUMB void setDisplayTextCounter(int counter)
{
    if (g_DisplayManager.plugin_ != NULL) {
        g_DisplayManager.plugin_->setDisplayText(counter);
    }
}

THUMB void setWindow0Enable(int enable)
{
    g_DisplayManager.windowEnable_[0] = enable;
}

THUMB void setWindow1Enable(int enable)
{
    g_DisplayManager.windowEnable_[1] = enable;
}

THUMB void setWindow0(int plane, int x, int y, int w, int h)
{
    g_DisplayManager.window_[0].plane_ = plane;
    g_DisplayManager.window_[0].x_ = x;
    g_DisplayManager.window_[0].y_ = y;
    g_DisplayManager.window_[0].w_ = w;
    g_DisplayManager.window_[0].h_ = h;
}

THUMB void setWindow1(int plane, int x, int y, int w, int h)
{
    g_DisplayManager.window_[1].plane_ = plane;
    g_DisplayManager.window_[1].x_ = x;
    g_DisplayManager.window_[1].y_ = y;
    g_DisplayManager.window_[1].w_ = w;
    g_DisplayManager.window_[1].h_ = h;
}

THUMB int getDisplayPluginType()
{
    if (g_DisplayManager.plugin_ == NULL) {
        return 0;
    }
    return g_DisplayManager.plugin_->getType();
}

THUMB void requestScreenCapture()
{
    g_DisplayManager.capture_ = 1;
    g_DisplayManager.captureStep_ = 0;
    dss::g_DISPLAYPLUGIN_DOUBLE3D.ReqBlurMode(1);
    dss::g_DISPLAYPLUGIN_DOUBLE3D.SetBlur(0, 0x10);
}

THUMB void updateScreenCapture()
{
    DisplayManager* display = &g_DisplayManager;
    if (g_DisplayManager.capture_ == 0) {
        return;
    }
    GX_ResetBankForSubBg();
    GX_ResetBankForSubObj();
    switch (display->captureStep_) {
    case 0:
        g_VramTransferManager.transferToVram(0, VIDEO_LCDC_SOURCE(0x06860000, 0x8000), 0, 0x8000, 0);
        break;
    case 1:
        g_VramTransferManager.transferToVram(0, VIDEO_LCDC_SOURCE(0x06868000, 0x8000), 0x8000, 0x8000, 0);
        break;
    case 2:
        g_VramTransferManager.transferToVram(0, VIDEO_LCDC_SOURCE(0x06870000, 0x8000), 0x10000, 0x8000, 0);
        break;
    case 3:
        g_VramTransferManager.transferToVram(0, VIDEO_LCDC_SOURCE(0x06840000, 0x8000), 0x20000, 0x8000, 0);
        break;
    case 4:
        g_VramTransferManager.transferToVram(0, VIDEO_LCDC_SOURCE(0x06848000, 0x8000), 0x28000, 0x8000, 0);
        break;
    case 5:
        g_VramTransferManager.transferToVram(0, VIDEO_LCDC_SOURCE(0x06850000, 0x8000), 0x30000, 0x8000, 0);
        break;
    }
    if (display->captureStep_ < 6) {
        display->captureStep_++;
    }
    if (display->captureStep_ == 6) {
        display->capture_ = 0;
    }
}

THUMB int isScreenCaptureDone()
{
    return g_DisplayManager.captureStep_ == 6;
}
