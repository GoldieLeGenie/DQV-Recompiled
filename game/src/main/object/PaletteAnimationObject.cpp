#include "main/object/PaletteAnimationObject.hpp"
#include "main/dss/VramTransferManager.hpp"

unsigned short g_paletteAnimWork[256];

ARM PaletteAnimation::PaletteAnimation()
{
    frame16_ = 0;
    frame256_ = 0;
}

ARM void PaletteAnimation::setup(void* data)
{
    PaletteAnimationHeader* header = (PaletteAnimationHeader*)data;
    header_ = *header++;
    if (header_.mode_ == 0) {
        frame16_ = (PaletteFrame16*)header;
    } else {
        frame256_ = (PaletteFrame256*)header;
    }
}

ARM int PaletteAnimation::getWait(int frame)
{
    if (header_.mode_ == 0) {
        return frame16_[frame].wait_;
    }
    return frame256_[frame].wait_;
}

ARM unsigned short* PaletteAnimation::getColor(int frame)
{
    if (header_.mode_ == 0) {
        return frame16_[frame].color_;
    }
    return frame256_[frame].color_;
}

ARM int PaletteAnimation::getColorCount()
{
    if (header_.mode_ == 0) {
        return 16;
    }
    return 256;
}

ARM int PaletteAnimation::getFrameCount()
{
    return header_.frameCount_;
}

ARM void PaletteAnimationObject::start()
{
    wait_ = 0;
    frame_ = 0;
    dss::memcpy(g_paletteAnimWork, anim_.getColor(frame_), anim_.getColorCount() * 2);
    g_VramTransferManager.transferToVram(1, g_paletteAnimWork, texture_->getPlttAddr(), texture_->getPlttSize(), 0);
}

ARM void PaletteAnimationObject::execute()
{
    wait_++;
    if (wait_ < anim_.getWait(frame_)) {
        return;
    }
    wait_ = 0;
    frame_++;
    if (frame_ >= anim_.getFrameCount()) {
        frame_ = 0;
    }
    dss::memcpy(g_paletteAnimWork, anim_.getColor(frame_), anim_.getColorCount() * 2);
    g_VramTransferManager.transferToVram(1, g_paletteAnimWork, texture_->getPlttAddr(), texture_->getPlttSize(), 0);
}

ARM void PaletteAnimationObject::startAt(int address, int size)
{
    wait_ = 0;
    frame_ = 0;
    dss::memcpy(g_paletteAnimWork, anim_.getColor(frame_), anim_.getColorCount() * 2);
    g_VramTransferManager.transferToVram(1, g_paletteAnimWork, address, size, 0);
}

ARM void PaletteAnimationObject::executeOnceAt(int address, int size)
{
    wait_++;
    if (wait_ < anim_.getWait(frame_)) {
        return;
    }
    dss::memcpy(g_paletteAnimWork, anim_.getColor(frame_), anim_.getColorCount() * 2);
    g_VramTransferManager.transferToVram(1, g_paletteAnimWork, address, size, 0);
    wait_ = 0;
    frame_++;
}

ARM int PaletteAnimationObject::isEnd()
{
    return frame_ >= anim_.getFrameCount();
}

ARM void PaletteAnimationObject::cleanup()
{
    colorCount_ = 0;
    texture_ = 0;
}
