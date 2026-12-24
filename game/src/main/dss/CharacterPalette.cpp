#include <nitro/native_g3.h>
#include "main/dss/CharacterPalette.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/VramTransferManager.hpp"

ARM CharacterPalette::CharacterPalette()
{
    size_ = 0;
    address_ = 0;
    handle_ = 0;
    enable_ = 0;
}

ARM CharacterPalette::~CharacterPalette()
{
}

ARM void CharacterPalette::loadFromTexture(TextureObject* texture, int flag)
{
    int data = texture->getPlttData();
    int size = texture->getPlttSize();
    dss::memcpy(palette_, (void*)data, size);
    size_ = size;
    handle_ = g_VramTransferManager.allocPlttVram(size);
    address_ = g_VramTransferManager.getPlttVramAddr(handle_);
    transferToVram(flag);
    texFormat_ = texture->texFormat_;
    enable_ = 0;
}

ARM void CharacterPalette::freeVram()
{
    if (handle_ != 0) {
        g_VramTransferManager.freePlttVram(handle_);
        handle_ = 0;
    }
}

ARM void CharacterPalette::transferToVram(int flag)
{
    g_VramTransferManager.transferToVram(1, palette_, address_, size_, flag);
}

ARM void CharacterPalette::applyPlttBase()
{
    if (enable_ == 0) {
        return;
    }
    G3_WRITE(0x2b, (unsigned int)address_ >> (4 - (texFormat_ == 2)));
}
