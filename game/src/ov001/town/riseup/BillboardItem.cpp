#include "main/dss/DssVectorDefault.hpp"
#include "ov001/town/riseup/BillboardItem.hpp"
#include "ov001/town/riseup/TownRiseupExhibit.hpp"
#include "main/dss/MainHeap.hpp"
#include "main/menu/MenuIconData.hpp"
#include "nitro/os.hpp"

#pragma thumb on

inline twn::BillboardCorners::BillboardCorners(const dss::Vector2<dss::Fix16>& v0, const dss::Vector2<dss::Fix16>& v1,
                                                   const dss::Vector2<dss::Fix16>& v2, const dss::Vector2<dss::Fix16>& v3)
{
    v[0] = v0;
    v[1] = v1;
    v[2] = v2;
    v[3] = v3;
}

inline void BillboardTexCoord::set(const dss::Vector2<dss::Fix32>& v0, const dss::Vector2<dss::Fix32>& v1,
                                      const dss::Vector2<dss::Fix32>& v2, const dss::Vector2<dss::Fix32>& v3)
{
    v[0] = v0;
    v[1] = v1;
    v[2] = v2;
    v[3] = v3;
}

inline twn::BillboardQuadTexCoord::BillboardQuadTexCoord(const dss::Vector2<dss::Fix32>& v0, const dss::Vector2<dss::Fix32>& v1,
                                                         const dss::Vector2<dss::Fix32>& v2, const dss::Vector2<dss::Fix32>& v3)
{
    set(v0, v1, v2, v3);
}

static dss::Vector2<dss::Fix16> xyLeftBottom(-0.48f, -0.0f);
static dss::Vector2<dss::Fix16> xyRightBottom(0.48f, -0.0f);
static dss::Vector2<dss::Fix16> xyRightTop(0.48f, 0.96f);
static dss::Vector2<dss::Fix16> xyLeftTop(-0.48f, 0.96f);
static dss::Vector2<dss::Fix32> uvLeftTop(0L, 0L);
static dss::Vector2<dss::Fix32> uvRightTop(32L, 0L);
static dss::Vector2<dss::Fix32> uvRightBottom(32L, 32L);
static dss::Vector2<dss::Fix32> uvLeftBottom(0L, 32L);
// layout stand-in: the original had three unreferenced 4-byte .rodata objects here (dead-stripped at
// link); they only take part in the .data/.bss heapsort order
static const int s_unusedRodata0[1] = { 0 };
static const int s_unusedRodata1[1] = { 0 };
static const int s_unusedRodata2[1] = { 0 };
static twn::BillboardCorners xy(xyLeftBottom, xyRightBottom, xyRightTop, xyLeftTop);
static twn::BillboardQuadTexCoord uv(uvLeftBottom, uvRightBottom, uvRightTop, uvLeftTop);
static const dss::Fix32 scale(1.0f);

BillboardItem::BillboardItem()
{
}

BillboardItem::~BillboardItem()
{
}

void BillboardItem::loadIconTexture(const char* filename)
{
    data_.setup(filename, 0, 0);
    OS_Wait();
    setupBillboard(&xy, &uv, data_.getAddr());
    setScale(scale);
    setPolygonID(0x1f);
    setAlpha(0x1f);
}

void BillboardItem::setItemVertex(const BillboardVertex* vertex)
{
    setVertex(vertex);
}

void BillboardItem::setItemTexCoord(const BillboardTexCoord* texCoord)
{
    setTexCoord(texCoord);
}

void BillboardItem::loadSheetIcon(const char* filename, int index)
{
    unsigned char buf[0x400];
    data_.setup(filename, 0, 0);
    OS_Wait();
    setupBillboard(&xy, &uv, data_.getAddr());
    texture_ = data_.getAddr();
    ((TextureObject*)texture_)->loadToVram(0);
    ((TextureObject*)texture_)->allocVram();
    setVertex(&xy);
    setTexCoord(&uv);
    setAlpha(0x1f);
    RenderObject::texture_ = texture_;
    setScale(scale);
    unsigned char* dst = (unsigned char*)((TextureObject*)texture_)->getTexData();
    void* src = getMenuIconData(0xf0000000, index);
    switch (*(unsigned int*)src & 0xf0) {
    case 0x10:
        func_02070620(src, buf);
        break;
    case 0x20:
        func_02070720(src, buf);
        break;
    case 0x30:
        func_02070818(src, buf);
        break;
    }
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 8; x++) {
            for (int ty = 0; ty < 4; ty++) {
                for (int tx = 0; tx < 8; tx++) {
                    *dst++ = buf[y * 0x100 + ty * 0x40 + x * 8 + tx];
                }
            }
        }
    }
    void* palette = getMenuIconData(0xf0000000, 9999);
    dss::memcpy((void*)((TextureObject*)texture_)->getPlttData(), palette, 0x200);
    ((TextureObject*)texture_)->transferToVram(1);
}

void BillboardItem::draw()
{
    Billboard::draw();
}

void BillboardItem::cleanup()
{
    removeRender();
    releaseTexture();
    data_.cleanup();
}
