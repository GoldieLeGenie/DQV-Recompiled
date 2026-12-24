#include <nitro/native_g3.h>
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#endif
#pragma ipa file
#define RENDER_OBJECT_TU
#include "main/dss/RenderObjectLiterals.hpp"
#include "main/dss/RenderObject.hpp"
#include "main/dss/PolygonObject.hpp"
#include "main/dss/Billboard.hpp"
#include "main/dss/Sprite2D.hpp"
#include "main/dss/ShadowPolygon.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/object/DSSAObject.hpp"
#include "nitro/g3.hpp"
#include "nitro/fx/fx_trig.h"

ARM inline void RenderObject::draw()
{
}

ARM inline void Position::setScale(dss::Fix32 scale)
{
    scale_.vx = scale;
    scale_.vy = scale;
    scale_.vz = scale;
}

ARM inline void Position::setRotationIdx(const dss::Vector3<unsigned short>& rotation)
{
    rotationIdx_ = rotation;
}

ARM inline void Position::setRotation(const dss::Fix32Vector3& rotation)
{
    rotation_ = rotation;
}

ARM inline void Position::setScale(const dss::Fix32Vector3& scale)
{
    scale_ = scale;
}

ARM inline void Position::setPosition(const dss::Fix32Vector3& position)
{
    position_ = position;
}


#pragma explicit_zero_data on
int renderLiteral_B1x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B2z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B9x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B1y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B9y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B4x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B8y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B1z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B4y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B2x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B5x = 0;
#pragma explicit_zero_data off
int g_backgroundGradientEnable;
#pragma explicit_zero_data on
int renderLiteral_B5y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B7z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B3z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B2y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B4z = 0;
#pragma explicit_zero_data off
int g_shadowDrawMode;
#pragma explicit_zero_data on
int renderLiteral_B3x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B8x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B7y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B9z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B5z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B8z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B3y = 0;
#pragma explicit_zero_data off
int g_subScreenShadeEnable;
#pragma explicit_zero_data on
int renderLiteral_B6x = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B6y = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B6z = 0;
#pragma explicit_zero_data off
#pragma explicit_zero_data on
int renderLiteral_B7x = 0;
#pragma explicit_zero_data off
dss::Vector3<int> g_backgroundGradientBaseColor(renderLiteral_B1x, renderLiteral_B1y, renderLiteral_B1z);
extern const VecFx32 renderTemplate7 = { 0, FX32_ONE, 0 };
dss::Vector3<int> g_backgroundGradientBottomUpLeft(renderLiteral_B2x, renderLiteral_B2y, renderLiteral_B2z);
dss::Vector3<int> g_backgroundGradientBottomUpRight(renderLiteral_B3x, renderLiteral_B3y, renderLiteral_B3z);
dss::Vector3<int> g_backgroundGradientBottomDownLeft(renderLiteral_B4x, renderLiteral_B4y, renderLiteral_B4z);
dss::Vector3<int> g_backgroundGradientBottomDownRight(renderLiteral_B5x, renderLiteral_B5y, renderLiteral_B5z);
dss::Vector3<int> g_backgroundGradientTopUpLeft(renderLiteral_B6x, renderLiteral_B6y, renderLiteral_B6z);
dss::Vector3<int> g_backgroundGradientTopUpRight(renderLiteral_B7x, renderLiteral_B7y, renderLiteral_B7z);
extern const VecFx32 renderTemplate3 = { 0, FX32_ONE, 0 };
extern const VecFx32 renderTemplate4 = { 0, 0, 10 << FX32_SHIFT };
extern const VecFx32 renderTemplate5 = { 0, FX32_ONE, 0 };
extern const VecFx32 renderTemplate6 = { 0, 0, 10 << FX32_SHIFT };
extern const VecFx32 renderTemplate1 = { 10 << FX32_SHIFT, FX32_ONE, FX32_ONE };
extern const VecFx32 renderTemplate0 = { 10 << FX32_SHIFT, FX32_ONE, 10 << FX32_SHIFT };
dss::Vector3<int> g_backgroundGradientTopDownLeft(renderLiteral_B8x, renderLiteral_B8y, renderLiteral_B8z);
dss::Vector3<int> g_backgroundGradientTopDownRight(renderLiteral_B9x, renderLiteral_B9y, renderLiteral_B9z);
extern const VecFx32 renderTemplate2 = { 0, 0, 10 << FX32_SHIFT };
unsigned int gBillboardMatrixCommand[15] = { 0x171012, 1, 2, FX32_ONE, 0, 0, 0, FX32_ONE, 0, 0, 0, FX32_ONE, 0, 0, 0 };
unsigned int gIdentityMatrixCommand[15] = { 0x171012, 1, 2, FX32_ONE, 0, 0, 0, FX32_ONE, 0, 0, 0, FX32_ONE, 0, 0, 0 };

ARM Position::Position()
{
    scale_.vx.value = FX32_ONE;
    scale_.vy.value = FX32_ONE;
    scale_.vz.value = FX32_ONE;
}

ARM Position::~Position()
{
}

ARM dss::Fix32Vector3* Position::getPosition()
{
    return &position_;
}

ARM dss::Fix32Vector3* Position::getScale()
{
    return &scale_;
}

ARM RenderObject::RenderObject()
{
    polygonID_ = 0;
    alpha_ = 31;
    enable_ = 1;
}

ARM void RenderObject::applyPolygonAttr()
{
    G3_PolygonAttr(0, 0, 0x80, polygonID_, alpha_, 0x8000);
}

ARM void RenderObject::applyShadowMaskAttr()
{
    G3_PolygonAttr(1, 3, 0x40, 0, 12, 0);
}

ARM void RenderObject::applyShadowDrawAttr()
{
    G3_PolygonAttr(1, 3, 0x80, 1, 12, 0);
}

ARM void RenderObject::setPolygonID(int id)
{
    polygonID_ = id;
}

ARM void RenderObject::setAlpha(int alpha)
{
    alpha_ = alpha;
}

ARM void RenderObject::setRender(Render* render)
{
    render_ = render;
    render->addObject(this);
}

ARM void RenderObject::removeRender()
{
    if (render_ != NULL) {
        render_->removeObject(this);
        render_ = NULL;
    }
}

ARM Render* RenderObject::getRender()
{
    return render_;
}

ARM void PolygonObject::setVertex(const PolygonVertex* vertex)
{
    vertex_ = *vertex;
}

ARM void PolygonObject::setTexCoord(const BillboardTexCoord* texCoord)
{
    texCoord_ = *texCoord;
}

ARM void PolygonObject::draw()
{
    drawQuad();
}

ARM void PolygonObject::drawQuad()
{
    if (!enable_ || alpha_ == 0) {
        return;
    }
    func_020802dc();
    func_02082604();
    G3_PushMtx();
    G3_Translate(position_.vx.value, position_.vy.value, position_.vz.value);
    func_020761a0(FX_SinIdx(rotationIdx_.vy), FX_CosIdx(rotationIdx_.vy));
    G3_Scale(scale_.vx.value, scale_.vy.value, scale_.vz.value);
    G3_MaterialColorDiffAmb(0x7fff, 0x4210, 1);
    G3_MaterialColorSpecEmi(0x4210, 0, 0);
    if (texture_) {
        ((TextureObject*)texture_)->applyTexImageParam();
        ((TextureObject*)texture_)->applyPlttBase();
    } else {
        disableTexture();
    }
    applyPolygonAttr();
    G3_Begin(1);
    for (int i = 0; i < 4; i++) {
        G3_Color(0x7fff);
        G3_TexCoord(texCoord_.v[i].vx.value, texCoord_.v[i].vy.value);
        G3_Vtx(vertex_.v[i].vx.value, vertex_.v[i].vy.value, vertex_.v[i].vz.value);
    }
    G3_End();
    G3_PopMtx(1);
}

ARM void ShadowPolygon::draw()
{
    if (!enable_) {
        return;
    }
    func_020802dc();
    func_02082604();
    G3_PushMtx();
    G3_Translate(position_.vx.value, position_.vy.value, position_.vz.value);
    func_020761a0(FX_SinIdx(rotationIdx_.vy), FX_CosIdx(rotationIdx_.vy));
    G3_Scale(scale_.vx.value, scale_.vy.value, scale_.vz.value);
    disableTexture();
    if (g_shadowDrawMode == 0) {
        G3_MaterialColorDiffAmb(0, 0, 0);
        G3_MaterialColorSpecEmi(0, 0, 0);
        applyShadowMaskAttr();
    } else {
        G3_MaterialColorDiffAmb(0, 0, 1);
        G3_MaterialColorSpecEmi(0, 0, 0);
        applyShadowDrawAttr();
    }
    G3_Begin(1);
    G3_Color(color_.vx | (color_.vy << 5) | (color_.vz << 10));
    for (int i = 0; i < 4; i++) {
        G3_Vtx(vertex_.v[i].vx.value, vertex_.v[i].vy.value, vertex_.v[i].vz.value);
    }
    G3_End();
    G3_PopMtx(1);
}

ARM void ShadowPolygon::drawVolume()
{
    if (!enable_) {
        return;
    }
    func_020802dc();
    func_02082604();
    G3_PushMtx();
    G3_Translate(position_.vx.value, position_.vy.value, position_.vz.value);
    func_020761a0(FX_SinIdx(rotationIdx_.vy), FX_CosIdx(rotationIdx_.vy));
    G3_Scale(scale_.vx.value, scale_.vy.value, scale_.vz.value);
    disableTexture();
    G3_MaterialColorDiffAmb(0, 0, 0);
    G3_MaterialColorSpecEmi(0, 0, 0);
    applyShadowMaskAttr();
    G3_Begin(1);
    G3_Color(color_.vx | (color_.vy << 5) | (color_.vz << 10));
    for (int j = 0; j < 8; j++) {
        for (int i = 0; i < 4; i++) {
            G3_Vtx(volumeVertex_[j].v[i].vx.value, volumeVertex_[j].v[i].vy.value, volumeVertex_[j].v[i].vz.value);
        }
    }
    G3_End();
    G3_MaterialColorDiffAmb(0, 0, 1);
    G3_MaterialColorSpecEmi(0, 0, 0);
    applyShadowDrawAttr();
    G3_Begin(1);
    G3_Color(color_.vx | (color_.vy << 5) | (color_.vz << 10));
    for (int j = 0; j < 8; j++) {
        for (int i = 0; i < 4; i++) {
            G3_Vtx(volumeVertex_[j].v[i].vx.value, volumeVertex_[j].v[i].vy.value, volumeVertex_[j].v[i].vz.value);
        }
    }
    G3_End();
    G3_PopMtx(1);
}

ARM void ShadowPolygon::setVolumeVertex(int index, const PolygonVertex* vertex)
{
    volumeVertex_[index] = *vertex;
}

ARM Billboard::Billboard()
{
    setScale(dss::Fix32(1L));
    color_ = 0x7fff;
}

ARM void Billboard::setVertex(const BillboardVertex* vertex)
{
    vertex_ = *vertex;
}

ARM BillboardVertex* Billboard::getVertex()
{
    return &vertex_;
}

ARM void Billboard::setTexCoord(const BillboardTexCoord* texCoord)
{
    texCoord_ = *texCoord;
}

ARM BillboardTexCoord* Billboard::getTexCoord()
{
    return &texCoord_;
}

ARM void Billboard::setTexCoordOffset(const dss::Vector2<dss::Fix32>* offset)
{
    texCoordOffset_ = *offset;
}

ARM void Billboard::calcDrawVertex()
{
    drawVertex_ = vertex_;
    for (int i = 0; i < 4; i++) {
        drawTexCoord_.v[i].vx = texCoord_.v[i].vx + texCoordOffset_.vx;
        drawTexCoord_.v[i].vy = texCoord_.v[i].vy + texCoordOffset_.vy;
    }
}

ARM void Billboard::setVertexColor(int color)
{
    color_ = color;
}

ARM void Billboard::draw()
{
    if (alpha_ == 0) {
        return;
    }
    G3_PushMtx();
    G3_Translate(position_.vx.value, position_.vy.value, position_.vz.value);
    loadBillboardMatrix();
    G3_Scale(scale_.vx.value, scale_.vx.value, scale_.vx.value);
    if (texture_) {
        ((TextureObject*)texture_)->applyTexImageParam();
        ((TextureObject*)texture_)->applyPlttBase();
    } else {
        disableTexture();
    }
    applyPolygonAttr();
    calcDrawVertex();
    G3_Begin(1);
    G3_Color(color_);
    for (int i = 0; i < 4; i++) {
        G3_TexCoord(drawTexCoord_.v[i].vx.value, drawTexCoord_.v[i].vy.value);
        G3_Vtx(drawVertex_.v[i].vx.value, drawVertex_.v[i].vy.value, 0);
    }
    G3_End();
    G3_PopMtx(1);
}

ARM void loadBillboardMatrix()
{
    unsigned int* trans = &gBillboardMatrixCommand[12];
    MtxFx44 clip;
    func_02082604();
    G3_WRITE(0x00, 0x151110);
    G3_WRITE(0x00, 0);
    while (func_02075e58(&clip) != 0) {
    }
    trans[0] = clip.m[3][0];
    trans[1] = clip.m[3][1];
    trans[2] = clip.m[3][2];
    G3_SEND(gBillboardMatrixCommand, sizeof(gBillboardMatrixCommand));
}

ARM Sprite2D::Sprite2D()
{
    width_ = 0;
    height_ = 0;
    u0_ = 0;
    v0_ = 0;
    u1_ = 0;
    v1_ = 0;
    depth_ = 0;
    rotation_ = 0;
    color0Opaque_ = 0;
    color_ = 0x7fff;
}

ARM void Sprite2D::setPosition(int x, int y)
{
    position_.vx.value = x << FX32_SHIFT;
    position_.vy.value = y << FX32_SHIFT;
}

ARM void Sprite2D::setPositionFix32(dss::Fix32 x, dss::Fix32 y)
{
    position_.vx = x;
    position_.vy = y;
}

ARM void Sprite2D::setSize(int w, int h)
{
    width_ = w;
    height_ = h;
}

ARM void Sprite2D::setTexCoord(int u0, int v0, int u1, int v1)
{
    u0_ = u0;
    v0_ = v0;
    u1_ = u1;
    v1_ = v1;
}

ARM void Sprite2D::draw()
{
    if (!enable_ || !alpha_) {
        return;
    }
#ifdef DQV_NATIVE
    if (pc::spritesOnBothScreens()) {
        if (!(screens_ & 3)) {
            return;
        }
    } else
#endif
    if (getDisplayFrame() & 1) {
        if (!(screens_ & 1)) {
            return;
        }
    } else if (!(screens_ & 2)) {
        return;
    }
#ifdef DQV_NATIVE
    // Wide field: sprites of the top screen only (the map information) belong
    // to its inset, not to the field drawn over the whole canvas.
    const unsigned previousLayer = pc::drawLayer();
    if (pc::wideFieldFrame() && (screens_ & 3) == 2) {
        pc::setDrawLayer(1);
    }
#endif
    G3_PushMtx();
    if (texture_) {
        if (color0Opaque_ == 0) {
            ((TextureObject*)texture_)->applyTexImageParam();
            ((TextureObject*)texture_)->applyPlttBase();
        } else {
            ((TextureObject*)texture_)->applyTexImageParamOpaque();
            ((TextureObject*)texture_)->applyPlttBase();
        }
    } else {
        disableTexture();
    }
    G3_PolygonAttr(0, 0, 0xc0, polygonID_, alpha_, 0x8000);
    G3_Identity();
    G3_Color(color_);
    G3_Translate(position_.vx.value, position_.vy.value, (depth_ - 0x400) << FX32_SHIFT);
    G3_Translate(width_ * FX32_ONE / 2, height_ * FX32_ONE / 2, 0);
    func_020761dc(FX_SinIdx(rotation_), FX_CosIdx(rotation_));
    G3_Translate(width_ * -FX32_ONE / 2, height_ * -FX32_ONE / 2, 0);
    G3_Scale(width_ << FX32_SHIFT, height_ << FX32_SHIFT, FX32_ONE);
    fx32 u0 = u0_ << FX32_SHIFT;
    fx32 u1 = u1_ << FX32_SHIFT;
    fx32 v0 = v0_ << FX32_SHIFT;
    fx32 v1 = v1_ << FX32_SHIFT;
    G3_Begin(1);
    G3_TexCoord(u0, v1);
    G3_Vtx(0, FX32_ONE, 0);
    G3_TexCoord(u1, v1);
    G3_Vtx(FX32_ONE, FX32_ONE, 0);
    G3_TexCoord(u1, v0);
    G3_Vtx(FX32_ONE, 0, 0);
    G3_TexCoord(u0, v0);
    G3_Vtx(0, 0, 0);
    G3_End();
    G3_PopMtx(1);
#ifdef DQV_NATIVE
    pc::setDrawLayer(previousLayer);
#endif
}

// Never called
ARM void unusedLoadIdentityCamera()
{
    VecFx32 camPos = renderTemplate0;
    VecFx32 camUp = renderTemplate1;
    VecFx32 target = { 0, 0, 0 };
    func_02076118(&camPos, &camUp, &target, 1, NULL);
    G3_SEND(gIdentityMatrixCommand, sizeof(gIdentityMatrixCommand));
}

ARM void setupOrtho2D()
{
    func_02082604();
    G3_Viewport(0, 0, 255, 191);
    func_020760b4(0, 192 << FX32_SHIFT, 0, 256 << FX32_SHIFT, -1024 << FX32_SHIFT, 1024 << FX32_SHIFT, FX32_ONE, 1, NULL);
    G3_StoreMtx(0);
    G3_MtxMode(1);
    VecFx32 camPos = renderTemplate2;
    VecFx32 camUp = renderTemplate3;
    VecFx32 target = { 0, 0, 0 };
    func_02076118(&camPos, &camUp, &target, 1, NULL);
}

ARM void setupOrtho2DFine()
{
    G3_Viewport(0, 0, 255, 191);
    func_020760b4(0, 192 << FX32_SHIFT, 0, 256 << FX32_SHIFT, -1024 << FX32_SHIFT, 1024 << FX32_SHIFT, 0x40, 1, NULL);
    G3_StoreMtx(0);
    G3_MtxMode(1);
    VecFx32 camPos = renderTemplate4;
    VecFx32 camUp = renderTemplate5;
    VecFx32 target = { 0, 0, 0 };
    func_02076118(&camPos, &camUp, &target, 1, NULL);
}

ARM void setupOrtho2DBackground()
{
    G3_Viewport(0, 0, 255, 191);
    func_020760b4(0, 192 << FX32_SHIFT, 0, 256 << FX32_SHIFT, -1024 << FX32_SHIFT, 1024 << FX32_SHIFT, 1024 << FX32_SHIFT, 1, NULL);
    G3_StoreMtx(0);
    G3_MtxMode(1);
    VecFx32 camPos = renderTemplate6;
    VecFx32 camUp = renderTemplate7;
    VecFx32 target = { 0, 0, 0 };
    func_02076118(&camPos, &camUp, &target, 1, NULL);
}

ARM void drawBackgroundGradient()
{
    if (g_backgroundGradientEnable == 0) {
        return;
    }
    G3_PushMtx();
    G3_PolygonAttr(0, 0, 0xc0, 0, 31, 0);
    G3_Identity();
    G3_Color(g_backgroundGradientBaseColor.vx | (g_backgroundGradientBaseColor.vy << 5) | (g_backgroundGradientBaseColor.vz << 10));
    G3_Translate(0, 0, 1024 << FX32_SHIFT);
    G3_Scale(256 << FX32_SHIFT, 192 << FX32_SHIFT, FX32_ONE);
    if (getDisplayFrame() & 1) {
        G3_Begin(1);
        G3_Color(g_backgroundGradientBottomDownLeft.vx | (g_backgroundGradientBottomDownLeft.vy << 5) | (g_backgroundGradientBottomDownLeft.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(0, FX32_ONE, 0);
        G3_Color(g_backgroundGradientBottomDownRight.vx | (g_backgroundGradientBottomDownRight.vy << 5) | (g_backgroundGradientBottomDownRight.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(FX32_ONE, FX32_ONE, 0);
        G3_Color(g_backgroundGradientBottomUpRight.vx | (g_backgroundGradientBottomUpRight.vy << 5) | (g_backgroundGradientBottomUpRight.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(FX32_ONE, 0, 0);
        G3_Color(g_backgroundGradientBottomUpLeft.vx | (g_backgroundGradientBottomUpLeft.vy << 5) | (g_backgroundGradientBottomUpLeft.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(0, 0, 0);
        G3_End();
    } else {
        G3_Begin(1);
        G3_Color(g_backgroundGradientTopDownLeft.vx | (g_backgroundGradientTopDownLeft.vy << 5) | (g_backgroundGradientTopDownLeft.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(0, FX32_ONE, 0);
        G3_Color(g_backgroundGradientTopDownRight.vx | (g_backgroundGradientTopDownRight.vy << 5) | (g_backgroundGradientTopDownRight.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(FX32_ONE, FX32_ONE, 0);
        G3_Color(g_backgroundGradientTopUpRight.vx | (g_backgroundGradientTopUpRight.vy << 5) | (g_backgroundGradientTopUpRight.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(FX32_ONE, 0, 0);
        G3_Color(g_backgroundGradientTopUpLeft.vx | (g_backgroundGradientTopUpLeft.vy << 5) | (g_backgroundGradientTopUpLeft.vz << 10));
        G3_TexCoord(0, 0);
        G3_Vtx(0, 0, 0);
        G3_End();
    }
    G3_PopMtx(1);
}

ARM void setBackgroundColor(int r, int g, int b)
{
    g_backgroundGradientBottomUpLeft.vx = r;
    g_backgroundGradientBottomUpLeft.vy = g;
    g_backgroundGradientBottomUpLeft.vz = b;
    g_backgroundGradientBottomUpRight.vx = r;
    g_backgroundGradientBottomUpRight.vy = g;
    g_backgroundGradientBottomUpRight.vz = b;
    g_backgroundGradientBottomDownLeft.vx = r;
    g_backgroundGradientBottomDownLeft.vy = g;
    g_backgroundGradientBottomDownLeft.vz = b;
    g_backgroundGradientBottomDownRight.vx = r;
    g_backgroundGradientBottomDownRight.vy = g;
    g_backgroundGradientBottomDownRight.vz = b;
    g_backgroundGradientTopUpLeft.vx = r;
    g_backgroundGradientTopUpLeft.vy = g;
    g_backgroundGradientTopUpLeft.vz = b;
    g_backgroundGradientTopUpRight.vx = r;
    g_backgroundGradientTopUpRight.vy = g;
    g_backgroundGradientTopUpRight.vz = b;
    g_backgroundGradientTopDownLeft.vx = r;
    g_backgroundGradientTopDownLeft.vy = g;
    g_backgroundGradientTopDownLeft.vz = b;
    g_backgroundGradientTopDownRight.vx = r;
    g_backgroundGradientTopDownRight.vy = g;
    g_backgroundGradientTopDownRight.vz = b;
    g_backgroundGradientEnable = 1;
}

ARM void setBackgroundGradient(unsigned char* bottomUpLeft, unsigned char* bottomUpRight, unsigned char* bottomDownLeft, unsigned char* bottomDownRight,
                          unsigned char* topUpLeft, unsigned char* topUpRight, unsigned char* topDownLeft, unsigned char* topDownRight)
{
    g_backgroundGradientTopUpLeft.vx = topUpLeft[0];
    g_backgroundGradientTopUpLeft.vy = topUpLeft[1];
    g_backgroundGradientTopUpLeft.vz = topUpLeft[2];
    g_backgroundGradientTopUpRight.vx = topUpRight[0];
    g_backgroundGradientTopUpRight.vy = topUpRight[1];
    g_backgroundGradientTopUpRight.vz = topUpRight[2];
    g_backgroundGradientTopDownLeft.vx = topDownLeft[0];
    g_backgroundGradientTopDownLeft.vy = topDownLeft[1];
    g_backgroundGradientTopDownLeft.vz = topDownLeft[2];
    g_backgroundGradientTopDownRight.vx = topDownRight[0];
    g_backgroundGradientTopDownRight.vy = topDownRight[1];
    g_backgroundGradientTopDownRight.vz = topDownRight[2];
    g_backgroundGradientBottomUpLeft.vx = bottomUpLeft[0];
    g_backgroundGradientBottomUpLeft.vy = bottomUpLeft[1];
    g_backgroundGradientBottomUpLeft.vz = bottomUpLeft[2];
    g_backgroundGradientBottomUpRight.vx = bottomUpRight[0];
    g_backgroundGradientBottomUpRight.vy = bottomUpRight[1];
    g_backgroundGradientBottomUpRight.vz = bottomUpRight[2];
    g_backgroundGradientBottomDownLeft.vx = bottomDownLeft[0];
    g_backgroundGradientBottomDownLeft.vy = bottomDownLeft[1];
    g_backgroundGradientBottomDownLeft.vz = bottomDownLeft[2];
    g_backgroundGradientBottomDownRight.vx = bottomDownRight[0];
    g_backgroundGradientBottomDownRight.vy = bottomDownRight[1];
    g_backgroundGradientBottomDownRight.vz = bottomDownRight[2];
    g_backgroundGradientEnable = 1;
}

ARM void setBackgroundGradientEnable(int enable)
{
    g_backgroundGradientEnable = enable;
}

ARM void drawSubScreenShade()
{
    if (g_subScreenShadeEnable == 0) {
        return;
    }
    if (getDisplayFrame() & 1) {
        return;
    }
    setupOrtho2D();
    G3_PushMtx();
    G3_TexImageParam(GX_TEXFMT_NONE, GX_TEXGEN_TEXCOORD, GX_TEXSIZE_S8, GX_TEXSIZE_T8, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, 0);
    G3_PolygonAttr(0, 0, 0xc0, 0, 15, 0);
    G3_Identity();
    G3_Color(0);
    func_0207eca8(0, 0, 0x3ff, 256, 192, 0, 0, 255, 191);
    G3_PopMtx(1);
}

ARM void Sprite2D::setColor(int r, int g, int b)
{
    color_ = r | (g << 5) | (b << 10);
}

ARM void Sprite2D::setColor(int color)
{
    color_ = color;
}



#include "main/dss/DssVectorDefault.hpp"
