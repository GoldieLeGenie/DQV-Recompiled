#pragma ipa file
#include "main/window/ScreenEffectManager.hpp"
#include "main/cmn/CommonParticleEmitter.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/dss/DisplayPlugin.hpp"
#include "main/global/GlobalSystem.hpp"
#include "main/menu/MenuOverlay.hpp"
#include "main/object/DSSAObject.hpp"
#include "ov001/town/TownStageManager.hpp"
#include "ov005/fld/FieldStage.hpp"
#include "ov020/ov020_entry.hpp"
#include "nitro/g3.hpp"
#include "nitro/fx/fx_trig.h"

inline bool window::ScreenEffectBase::isActive()
{
    return (flag_ & FLAG_ACTIVE) ? true : false;
}

inline bool window::ScreenEffectBase::isSetup()
{
    return (flag_ & FLAG_SETUP) ? true : false;
}

inline bool window::ScreenEffectBase::isReady()
{
    return (flag_ & FLAG_READY) ? true : false;
}

inline void fld::FieldData::pause(int flag)
{
    pause_ = flag;
}

inline void cmn::CommonParticleEmitter::pause(bool flag)
{
    stop_ = flag;
}

inline void fld::FieldStage::pause(int flag)
{
    fieldData.pause(flag);
    cmn::CommonParticleEmitter::getSingleton()->pause(flag);
}

static dss::Rectangle<dss::Vector3<dss::Fix16> > s_vertex;
static dss::Rectangle<dss::Vector2<dss::Fix32> > s_texCoord;
static dss::Vector3<dss::Fix16> s_leftBottom(-0.5f, -0.375f, -0.0f);
static dss::Vector3<dss::Fix16> s_rightBottom(0.5f, -0.375f, -0.0f);
static dss::Vector3<dss::Fix16> s_rightTop(0.5f, 0.375f, -0.0f);
static dss::Vector3<dss::Fix16> s_leftTop(-0.5f, 0.375f, -0.0f);
static dss::Vector2<dss::Fix32> s_texLeftTop(0L, 0L);
static dss::Vector2<dss::Fix32> s_texRightTop(0x100L, 0L);
static dss::Vector2<dss::Fix32> s_texRightBottom(0x100L, 0xc0L);
static dss::Vector2<dss::Fix32> s_texLeftBottom(0L, 0xc0L);
window::ScreenEffectPanel* gScreenEffectPanels;
short unusedScreenEffectX;      // not linked: unreferenced, only takes part in the data layout
short unusedScreenEffectY;      // not linked: unreferenced, only takes part in the data layout

THUMB window::ScreenEffectBase::ScreenEffectBase()
{
    flag_ = 0;
    scale_.value = 0x8000;
    tilesX_ = 32;
    tilesY_ = 24;
    alpha_ = 30;
    setupWait_ = 0;
    frameCount_ = 0;
    gScreenEffectPanels = NULL;
}

THUMB window::ScreenEffectBase::~ScreenEffectBase()
{
}

THUMB void window::ScreenEffectBase::setup()
{
    ScreenEffectCamera::getSingleton()->initialize();
    dss::g_DISPLAYPLUGIN_DOUBLE3D.SetBlur(16, 0);
    flag_ = 0;
    s_vertex.v[0] = s_leftBottom;
    s_vertex.v[1] = s_rightBottom;
    s_vertex.v[2] = s_rightTop;
    s_vertex.v[3] = s_leftTop;
    s_texCoord.v[0] = s_texLeftBottom;
    s_texCoord.v[1] = s_texRightBottom;
    s_texCoord.v[2] = s_texRightTop;
    s_texCoord.v[3] = s_texLeftTop;
    frameCount_ = 0;
}

THUMB bool window::ScreenEffectBase::setupTiles()
{
    if (setupWait_ < 3) {
        setupWait_++;
        return false;
    }
    if (gScreenEffectPanels == NULL) {
        loadWindowOverlay(3);
        gScreenEffectPanels = (ScreenEffectPanel*)ov020_entry();
    }
    setupWait_ = 0;
    requestScreenCapture();
    for (int i = 0; i < tilesX_; i++) {
        for (int j = 0; j < tilesY_; j++) {
            int index = j + i * tilesY_;
            for (int k = 0; k < 4; k++) {
                gScreenEffectPanels[index].vertex[k][0] = s_vertex.v[k].vx.value / tilesX_ + 1;
                gScreenEffectPanels[index].vertex[k][1] = s_vertex.v[k].vy.value / tilesY_ + 1;
                gScreenEffectPanels[index].vertex[k][2] = s_vertex.v[k].vz.value;
            }
            gScreenEffectPanels[index].texCoord[3][0] = (i * 256 << 12) / tilesX_;
            gScreenEffectPanels[index].texCoord[3][1] = (j * 192 << 12) / tilesY_;
            gScreenEffectPanels[index].texCoord[2][0] = ((i + 1) * 256 << 12) / tilesX_ + 0x1000;
            gScreenEffectPanels[index].texCoord[2][1] = (j * 192 << 12) / tilesY_;
            gScreenEffectPanels[index].texCoord[1][0] = ((i + 1) * 256 << 12) / tilesX_ + 0x1000;
            gScreenEffectPanels[index].texCoord[1][1] = ((j * 192 + 192) << 12) / tilesY_ + 0x1000;
            gScreenEffectPanels[index].texCoord[0][0] = (i * 256 << 12) / tilesX_;
            gScreenEffectPanels[index].texCoord[0][1] = ((j * 192 + 192) << 12) / tilesY_ + 0x1000;
            if (gScreenEffectPanels[index].texCoord[2][0] >= 0x100000) {
                gScreenEffectPanels[index].texCoord[2][0] = 0x100000;
                gScreenEffectPanels[index].texCoord[1][0] = 0x100000;
            }
            if (gScreenEffectPanels[index].texCoord[1][1] >= 0xc0000) {
                gScreenEffectPanels[index].texCoord[1][1] = 0xc0000;
                gScreenEffectPanels[index].texCoord[0][1] = 0xc0000;
            }
            gScreenEffectPanels[index].x = i * 0x1000 / tilesX_ - 0x800 + 0x1000 / (tilesX_ * 2);
            gScreenEffectPanels[index].y = 0x600 - j * 0xc00 / tilesY_ - 0xc00 / (tilesY_ * 2);
            gScreenEffectPanels[index].z = 0;
        }
    }
    return true;
}

THUMB void window::ScreenEffectBase::terminate()
{
    gScreenEffectPanels = NULL;
    ScreenEffectCamera::getSingleton()->terminate();
}

THUMB void window::ScreenEffectBase::execute()
{
    if (isSetup() == false && isActive() == false) {
        if (setupTiles()) {
            flag_ |= FLAG_SETUP;
        } else {
            if (gGlobalSystem.isCurrentPart(4)) {
                twn::TownStageManager::getSingleton()->pause(1);
            } else if (gGlobalSystem.isCurrentPart(6)) {
                fld::FieldStage::getSingleton()->pause(1);
            }
            return;
        }
    }
    if (isScreenCaptureDone()) {
        if (isReady() == false) {
            if (frameCount_ >= 2) {
                flag_ |= FLAG_READY;
                frameCount_ = 0;
            } else {
                frameCount_++;
            }
        } else if (!(flag_ & FLAG_ACTIVE)) {
            flag_ |= FLAG_ACTIVE;
        }
    }
}

THUMB void window::ScreenEffectBase::setPolygonParams(int polygonId)
{
    if (getDisplayFrame() & 1) {
        G3_TexImageParam(GX_TEXFMT_DIRECT, GX_TEXGEN_TEXCOORD, GX_TEXSIZE_S256, GX_TEXSIZE_T256, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, 0x20000);
    } else {
        G3_TexImageParam(GX_TEXFMT_DIRECT, GX_TEXGEN_TEXCOORD, GX_TEXSIZE_S256, GX_TEXSIZE_T256, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, 0);
    }
    G3_PolygonAttr(0, 0, 0xc0, polygonId, alpha_, 0);
}

THUMB void window::ScreenEffectBase::draw()
{
    if (isActive() == false) {
        return;
    }
    ScreenEffectCamera::getSingleton()->draw();
    func_020802dc();
    func_02082604();
    for (int i = 0; i < tilesX_; i++) {
        for (int j = 0; j < tilesY_; j++) {
            G3_PushMtx();
            int index = j + i * tilesY_;
            G3_Scale(scale_.value, scale_.value, scale_.value);
            G3_Translate(gScreenEffectPanels[index].x, gScreenEffectPanels[index].y, gScreenEffectPanels[index].z);
            setPolygonParams(24);
            G3_Begin(1);
            for (int k = 0; k < 4; k++) {
                G3_Color(0x7fff);
                G3_TexCoord(gScreenEffectPanels[index].texCoord[k][0], gScreenEffectPanels[index].texCoord[k][1]);
                G3_Vtx(gScreenEffectPanels[index].vertex[k][0], gScreenEffectPanels[index].vertex[k][1], gScreenEffectPanels[index].vertex[k][2]);
            }
            G3_End();
            G3_PopMtx(1);
        }
    }
    frameCount_++;
}

ARM bool window::ScreenEffectBase::isEnd()
{
    return frameCount_ > 60;
}

#pragma thumb on                // the static initializer is Thumb
#include "main/dss/DssVectorDefault.hpp"
