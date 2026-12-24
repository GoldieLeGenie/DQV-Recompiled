#pragma ipa file
#include "main/ceremony/CeremonyEndingFinWestern.hpp"
#include "main/dss/DssUtils.hpp"
#include "main/dss/RenderObject.hpp"
#include "main/dss/DisplayManager.hpp"

inline LZDataObject::LZDataObject()
{
}

THUMB ceremony::CeremonyEndingFinWestern::CeremonyEndingFinWestern()
{
}

THUMB ceremony::CeremonyEndingFinWestern::~CeremonyEndingFinWestern()
{
}

THUMB ceremony::CeremonyEndingFinWestern* ceremony::CeremonyEndingFinWestern::getSingleton()
{
    static CeremonyEndingFinWestern s_instance;
    return &s_instance;
}

THUMB void ceremony::CeremonyEndingFinWestern::initialize()
{
    char path[0x80];

    frame_ = 0;
    dss::sprintf_s(path, sizeof(path), "data/ending/fin/fin_000.tex.lz");
    textureData_.setup(path, 0, 1);
    texture_ = (TextureObject*)textureData_.getAddr();
    texture_->loadToVram(1);
    sprite_.texture_ = texture_;
    sprite_.setPosition(0x48, 0x20);
    sprite_.setTexCoord(0, 0, 0x80, 0x60);
    sprite_.setSize(0x80, 0x60);
    sprite_.screens_ = 1;
    enable_ = true;
}

THUMB void ceremony::CeremonyEndingFinWestern::terminate()
{
    frameData_.cleanup();
    texture_->freeVram();
    textureData_.cleanup();
}

THUMB void ceremony::CeremonyEndingFinWestern::execute()
{
    animTheEnd();
}

THUMB void ceremony::CeremonyEndingFinWestern::draw()
{
    RenderObject* sprite;

    setupOrtho2D();
    sprite = &sprite_;
    sprite->draw();
}

THUMB void ceremony::CeremonyEndingFinWestern::animTheEnd()
{
    char path[0x80];

    if (enable_ && (getDisplayFrame() & 1)) {
        if (frameData_.getAddr() != NULL) {
            frameData_.cleanup();
        }
        dss::sprintf_s(path, sizeof(path), "data/ending/fin/fin_%03d.tex.lz", frame_);
        frameData_.setup(path, 0, 1);
        frameAddr_ = frameData_.getAddr();
        dss::memcpy((void*)texture_->getTexData(),
                    (char*)frameAddr_ + ((TextureObject*)frameAddr_)->getTexData(), 0x1800);
        texture_->transferToVram(0);
        if (++frame_ == 0xb5) {
            enable_ = false;
        }
    }
}

THUMB bool ceremony::CeremonyEndingFinWestern::isEnd()
{
    return !enable_;
}
