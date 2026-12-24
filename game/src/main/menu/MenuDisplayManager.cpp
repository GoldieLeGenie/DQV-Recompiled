#include "main/menu/MenuDisplays.hpp"
#include "main/dss/DisplayManager.hpp"
#include "main/menu/MenuSystem.hpp"

MenuDisplays gMenuDisplays;

THUMB void setupMenuDisplays()
{
    gMenuDisplays.message_.setup(-1);
    gMenuDisplays.yesNo_.setup(0x1d4);
    gMenuDisplays.frames_.setup(0);
    gMenuDisplays.face_.setup(0);
    gMenuDisplays.icon_.setup(0);
    gMenuDisplays.sprite_.setup(0);
    gMenuDisplays.dummy_.setup(0);
    gMenuDisplays.texts_[0].setup(0);
    gMenuDisplays.texts_[1].setup(0x40);
    gMenuDisplays.texts_[2].setup(0x80);
    gMenuDisplays.texts_[3].setup(0xc0);
    gMenuDisplays.windowFrame1_.setup(0);
    gMenuDisplays.windowFrame2_.setup(0);
    gMenuDisplays.arrow_.setup(0);
    gMenuDisplays.hopping_.setup(0);
}

THUMB void disableMenuDisplays()
{
    gMenuDisplays.message_.setEnable(0);
    gMenuDisplays.yesNo_.setEnable(0);
    gMenuDisplays.frames_.setEnable(0);
    gMenuDisplays.face_.setEnable(0);
    gMenuDisplays.icon_.setEnable(0);
    gMenuDisplays.sprite_.setEnable(0);
    gMenuDisplays.dummy_.setEnable(0);
    gMenuDisplays.texts_[0].setEnable(0);
    gMenuDisplays.texts_[1].setEnable(0);
    gMenuDisplays.texts_[2].setEnable(0);
    gMenuDisplays.texts_[3].setEnable(0);
    gMenuDisplays.windowFrame1_.setEnable(0);
    gMenuDisplays.windowFrame2_.setEnable(0);
    gMenuDisplays.arrow_.setEnable(0);
    gMenuDisplays.hopping_.setEnable(0);
}

THUMB void updateMenuDisplays()
{
    OamBuffer* main = getOamBufferAtY(0);
    OamBuffer* sub = getOamBufferAtY(192);
    gMenuDisplays.message_.update(main, sub);
    gMenuDisplays.yesNo_.update(main, sub);
    gMenuDisplays.face_.update(main, sub);
    gMenuDisplays.icon_.update(main, sub);
    gMenuDisplays.sprite_.update(main, sub);
    gMenuDisplays.windowFrame1_.update(main, sub);
    gMenuDisplays.windowFrame2_.update(main, sub);
    gMenuDisplays.arrow_.update(main, sub);
    gMenuDisplays.dummy_.update(main, sub);
    gMenuDisplays.texts_[0].update(main, sub);
    gMenuDisplays.texts_[1].update(main, sub);
    gMenuDisplays.texts_[2].update(main, sub);
    gMenuDisplays.texts_[3].update(main, sub);
    gMenuDisplays.frames_.update(main, sub);
    gMenuDisplays.hopping_.update(main, sub);
}

THUMB void executeMenuDisplays()
{
    OamBuffer* main = getOamBufferAtY(0);
    OamBuffer* sub = getOamBufferAtY(192);
    gMenuDisplays.message_.execute(main, sub);
    gMenuDisplays.yesNo_.execute(main, sub);
    gMenuDisplays.face_.execute(main, sub);
    gMenuDisplays.icon_.execute(main, sub);
    gMenuDisplays.sprite_.execute(main, sub);
    gMenuDisplays.windowFrame1_.execute(main, sub);
    gMenuDisplays.windowFrame2_.execute(main, sub);
    gMenuDisplays.arrow_.execute(main, sub);
    gMenuDisplays.dummy_.execute(main, sub);
    gMenuDisplays.texts_[0].execute(main, sub);
    gMenuDisplays.texts_[1].execute(main, sub);
    gMenuDisplays.texts_[2].execute(main, sub);
    gMenuDisplays.texts_[3].execute(main, sub);
    gMenuDisplays.frames_.execute(main, sub);
    gMenuDisplays.hopping_.execute(main, sub);
}

THUMB void drawMenuDisplays()
{
    OamBuffer* main = getOamBufferAtY(0);
    OamBuffer* sub = getOamBufferAtY(192);
    gMenuDisplays.face_.draw(main, sub);
    gMenuDisplays.icon_.draw(main, sub);
    gMenuDisplays.sprite_.draw(main, sub);
    gMenuDisplays.dummy_.draw(main, sub);
    gMenuDisplays.message_.draw(main, sub);
    gMenuDisplays.yesNo_.draw(main, sub);
    gMenuDisplays.windowFrame1_.draw(main, sub);
    gMenuDisplays.windowFrame2_.draw(main, sub);
    gMenuDisplays.texts_[0].draw(main, sub);
    gMenuDisplays.texts_[1].draw(main, sub);
    gMenuDisplays.texts_[2].draw(main, sub);
    gMenuDisplays.texts_[3].draw(main, sub);
    gMenuDisplays.yesNo_.postDraw(main, sub);
    gMenuDisplays.frames_.draw(main, sub);
    gMenuDisplays.arrow_.draw(main, sub);
    gMenuDisplays.hopping_.draw(main, sub);
    moveMenuDisplays();
    disableMenuDisplays();
}

THUMB void moveMenuDisplays()
{
    gMenuDisplays.face_.updateMove();
    gMenuDisplays.icon_.updateMove();
    gMenuDisplays.sprite_.updateMove();
    gMenuDisplays.dummy_.updateMove();
    gMenuDisplays.message_.updateMove();
    gMenuDisplays.yesNo_.updateMove();
    gMenuDisplays.windowFrame1_.updateMove();
    gMenuDisplays.windowFrame2_.updateMove();
    gMenuDisplays.texts_[0].updateMove();
    gMenuDisplays.texts_[1].updateMove();
    gMenuDisplays.texts_[2].updateMove();
    gMenuDisplays.texts_[3].updateMove();
    gMenuDisplays.frames_.updateMove();
    gMenuDisplays.arrow_.updateMove();
    gMenuDisplays.hopping_.updateMove();
}

THUMB void resetMenuDisplays()
{
    gMenuDisplays.face_.reset();
    gMenuDisplays.icon_.reset();
    gMenuDisplays.sprite_.reset();
    gMenuDisplays.dummy_.reset();
    gMenuDisplays.frames_.reset();
    gMenuDisplays.texts_[0].reset();
    gMenuDisplays.texts_[1].reset();
    gMenuDisplays.texts_[2].reset();
    gMenuDisplays.texts_[3].reset();
    gMenuDisplays.windowFrame1_.reset();
    gMenuDisplays.windowFrame2_.reset();
    gMenuDisplays.arrow_.reset();
    gMenuDisplays.hopping_.reset();
}
