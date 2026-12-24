#include <nitro/native_g3.h>
#include "main/dss/TextureObject.hpp"
#include "main/dss/VramTransferManager.hpp"
#include "nitro/g3.hpp"
#ifdef DQV_NATIVE
#include "GameServices.hpp"
#include <cstdint>
#endif

ARM TextureObject::TextureObject()
{
}

ARM TextureObject::~TextureObject()
{
}

ARM void TextureObject::loadToVram(int flag)
{
    if (flags_ & 1) {
        return;
    }
    flags_ |= 1;
    relocate();
    allocVram();
    if (flag != 0) {
        transferToVram(1);
    } else {
        transferToVram(0);
    }
}

#ifdef DQV_NATIVE
int TextureObject::relocated(int field) const
{
    const unsigned char* header = (const unsigned char*)this;
    return (unsigned int)field >= (unsigned int)(std::uintptr_t)header ? field : (int)(header + field);
}
#endif

ARM void TextureObject::relocate()
{
#ifdef DQV_NATIVE
    // A released texture keeps its addresses (freeVram clears the flag
    // only): set up again, the DS added its address a second time and read
    // far outside the file (the world map's sky castle textures when the field
    // comes back after a battle). Addresses already made point past this
    // header; file offsets are far smaller.
    texData_ = relocated(texData_);
    plttData_ = relocated(plttData_);
#else
    texData_ = (int)((unsigned char*)this + texData_);
    plttData_ = (int)((unsigned char*)this + plttData_);
#endif
#ifndef DQV_NATIVE
    texSize_ = alignUp(texSize_, 0x400);
    plttSize_ = alignUp(plttSize_, 0x20);
#else
    // The DS copies the rounded VRAM allocation size past short texture files
    // (allocVram keeps the rounded allocations). The rounded palette
    // size matters: characters copy every direction's palette with the first
    // one's size (a 16-colour palette after an 8-colour one). Rounded as on
    // the DS, within the bytes the file really holds.
    {
        const unsigned int rounded = alignUp(plttSize_, 0x20);
        const std::size_t available = pc::gameBytesAfter((const void*)plttData_);
        if (rounded > (unsigned int)plttSize_ && available >= rounded) {
            plttSize_ = rounded;
        }
    }
#endif
    if (type_ == 1 || type_ == 2) {
#ifdef DQV_NATIVE
        subTexData_ = relocated(subTexData_);
        subPlttData_ = relocated(subPlttData_);
#else
        subTexData_ = (int)((unsigned char*)this + subTexData_);
        subPlttData_ = (int)((unsigned char*)this + subPlttData_);
#endif
#ifndef DQV_NATIVE
        subTexSize_ = alignUp(subTexSize_, 0x400);
        subPlttSize_ = alignUp(subPlttSize_, 0x20);
#endif
    }
}

ARM unsigned int alignUp(unsigned int value, unsigned int align)
{
    return (value + (align - 1)) & ~(align - 1);
}

ARM void TextureObject::freeVram()
{
    if (!(flags_ & 1)) {
        return;
    }
    flags_ &= ~1;
    if (texVramKey_ != 0) {
        g_VramTransferManager.freeTexVram(texVramKey_);
    }
    if (plttVramKey_ != 0) {
        g_VramTransferManager.freePlttVram(plttVramKey_);
    }
    if (type_ == 1 || type_ == 2) {
        if (subPlttVramKey_ != 0) {
            g_VramTransferManager.freePlttVram(subPlttVramKey_);
        }
    }
}

ARM void TextureObject::allocVram()
{
    flags_ |= 1;
#ifdef DQV_NATIVE
    // Transfer lengths stay exact on the host (relocate); the VRAM
    // allocations keep their DS boundaries.
    texVramKey_ = g_VramTransferManager.allocTexVram(alignUp(texSize_, 0x400));
    plttVramKey_ = g_VramTransferManager.allocPlttVram(alignUp(plttSize_, 0x20));
#else
    texVramKey_ = g_VramTransferManager.allocTexVram(texSize_);
    plttVramKey_ = g_VramTransferManager.allocPlttVram(plttSize_);
#endif
    texAddr_ = g_VramTransferManager.getTexVramAddr(texVramKey_);
    plttAddr_ = g_VramTransferManager.getPlttVramAddr(plttVramKey_);
    if (type_ == 1 || type_ == 2) {
#ifdef DQV_NATIVE
        subPlttVramKey_ = g_VramTransferManager.allocPlttVram(alignUp(subPlttSize_, 0x20));
#else
        subPlttVramKey_ = g_VramTransferManager.allocPlttVram(subPlttSize_);
#endif
        subPlttAddr_ = g_VramTransferManager.getPlttVramAddr(subPlttVramKey_);
    }
}

ARM void TextureObject::transferToVram(int flag)
{
    g_VramTransferManager.transferToVram(0, (void*)texData_, texAddr_, texSize_, flag);
    g_VramTransferManager.transferToVram(1, (void*)plttData_, plttAddr_, plttSize_, flag);
    if (type_ == 1 || type_ == 2) {
        g_VramTransferManager.transferToVram(1, (void*)subPlttData_, subPlttAddr_, subPlttSize_, flag);
    }
}

ARM void TextureObject::transferFrom(TextureObject* src, int flag)
{
    if (src->flags_ & 1) {
        g_VramTransferManager.transferToVram(0, (void*)texData_, texAddr_, texSize_, flag);
        g_VramTransferManager.transferToVram(1, (void*)plttData_, plttAddr_, plttSize_, flag);
    } else {
        g_VramTransferManager.transferToVram(0, (unsigned char*)src + src->texData_, texAddr_, texSize_, flag);
        g_VramTransferManager.transferToVram(1, (unsigned char*)src + src->plttData_, plttAddr_, plttSize_, flag);
    }
}

ARM int TextureObject::getTexAddr()
{
    return texAddr_;
}

ARM int TextureObject::getTexData()
{
    return texData_;
}

ARM int TextureObject::getPlttAddr()
{
    return plttAddr_;
}

ARM int TextureObject::getPlttData()
{
    return plttData_;
}

ARM int TextureObject::getPlttSize()
{
    return plttSize_;
}

ARM void TextureObject::applyTexImageParam()
{
    G3_TexImageParam(texFormat_, GX_TEXGEN_TEXCOORD, sizeS_, sizeT_, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, texAddr_);
}

ARM void TextureObject::applyTexImageParamOpaque()
{
    G3_TexImageParam(texFormat_, GX_TEXGEN_TEXCOORD, sizeS_, sizeT_, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_USE, texAddr_);
}

ARM void disableTexture()
{
    G3_WRITE(0x2a, 0x60000000);
}

ARM void TextureObject::applyPlttBase()
{
    G3_WRITE(0x2b, (unsigned int)plttAddr_ >> (4 - (texFormat_ == 2)));
}

ARM void TextureObject::applySubTexImageParam()
{
    if (type_ == 1) {
        G3_TexImageParam(GX_TEXFMT_A3I5, GX_TEXGEN_TEXCOORD, sizeS_, sizeT_, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, texAddr_);
    }
    if (type_ == 2) {
        G3_TexImageParam(GX_TEXFMT_A5I3, GX_TEXGEN_TEXCOORD, sizeS_, sizeT_, GX_TEXREPEAT_NONE, GX_TEXFLIP_NONE, GX_TEXPLTTCOLOR0_TRNS, texAddr_);
    }
}

ARM void TextureObject::applySubPlttBase()
{
    if (type_ == 1) {
        G3_WRITE(0x2b, (unsigned int)subPlttAddr_ >> 4);
    }
    if (type_ == 2) {
        G3_WRITE(0x2b, (unsigned int)subPlttAddr_ >> 4);
    }
}

ARM int TextureObject::getWidth()
{
    int width = 0;
    if (sizeS_ == 0) {
        width = 8;
    }
    if (sizeS_ == 1) {
        width = 0x10;
    }
    if (sizeS_ == 2) {
        width = 0x20;
    }
    if (sizeS_ == 3) {
        width = 0x40;
    }
    if (sizeS_ == 4) {
        width = 0x80;
    }
    if (sizeS_ == 5) {
        width = 0x100;
    }
    if (sizeS_ == 6) {
        width = 0x200;
    }
    if (sizeS_ == 7) {
        width = 0x400;
    }
    return width;
}

ARM int TextureObject::getHeight()
{
    int height = 0;
    if (sizeT_ == 0) {
        height = 8;
    }
    if (sizeT_ == 1) {
        height = 0x10;
    }
    if (sizeT_ == 2) {
        height = 0x20;
    }
    if (sizeT_ == 3) {
        height = 0x40;
    }
    if (sizeT_ == 4) {
        height = 0x80;
    }
    if (sizeT_ == 5) {
        height = 0x100;
    }
    if (sizeT_ == 6) {
        height = 0x200;
    }
    if (sizeT_ == 7) {
        height = 0x400;
    }
    return height;
}
