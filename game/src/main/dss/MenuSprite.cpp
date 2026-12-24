#include "main/dss/Sprite2D.hpp"
#include "main/dss/RenderObject.hpp"
#include "main/dss/TextureObject.hpp"

THUMB MenuSprite::MenuSprite()
{
    texture_ = 0;
}

THUMB MenuSprite::~MenuSprite()
{
}

THUMB void MenuSprite::freeVram()
{
    ((TextureObject*)texture_)->freeVram();
}

THUMB void MenuSprite::transferToVram()
{
    ((TextureObject*)texture_)->transferToVram(0);
}

THUMB void MenuSprite::allocVram()
{
    ((TextureObject*)texture_)->allocVram();
}

THUMB int MenuSprite::getTextureData()
{
    return ((TextureObject*)texture_)->getTexData();
}

THUMB void MenuSprite::loadFile(const char* filename, int a)
{
    data_.setup(filename, a, 0);
    setupTexture();
}

THUMB void MenuSprite::setupTexture()
{
    texture_ = data_.getAddr();
    ((TextureObject*)texture_)->loadToVram(1);
    sprite_.texture_ = texture_;
    sprite_.setPosition(0, 0);
    sprite_.setSize(((TextureObject*)texture_)->getWidth(), ((TextureObject*)texture_)->getHeight());
    sprite_.setTexCoord(0, 0, ((TextureObject*)texture_)->getWidth(), ((TextureObject*)texture_)->getHeight());
}

THUMB void MenuSprite::unload()
{
    ((TextureObject*)texture_)->freeVram();
    data_.cleanup();
    texture_ = 0;
}

THUMB void MenuSprite::attachRender(Render* render)
{
    render_ = render;
    render->addSprite(&sprite_);
}

THUMB void MenuSprite::detachRender()
{
    render_->removeSprite(&sprite_);
    render_ = 0;
}

THUMB int MenuSprite::isLoaded()
{
    if (texture_) {
        return 1;
    }
    return 0;
}

THUMB void MenuSprite::setPosition(int x, int y)
{
    sprite_.setPosition(x, y);
}

THUMB void MenuSprite::setSize(int w, int h)
{
    sprite_.setSize(w, h);
}

THUMB void MenuSprite::setTexCoords(int u0, int v0, int u1, int v1)
{
    sprite_.setTexCoord(u0, v0, u1, v1);
}

THUMB void MenuSprite::setPositionFix32(dss::Fix32 x, dss::Fix32 y)
{
    sprite_.setPositionFix32(x, y);
}

THUMB void MenuSprite::draw()
{
    sprite_.draw();
}

THUMB void MenuSprite::setEnabled(int enable)
{
    sprite_.enable_ = enable;
}

THUMB void MenuSprite::setMainScreen()
{
    sprite_.screens_ = 1;
}

THUMB void MenuSprite::setSubScreen()
{
    sprite_.screens_ = 2;
}

THUMB void MenuSprite::setBothScreens()
{
    sprite_.screens_ = 3;
}

THUMB void MenuSprite::setAlpha(int a)
{
    sprite_.setAlpha((unsigned char)a);
}

THUMB void MenuSprite::setPolygonID(int polygonID)
{
    sprite_.setPolygonID((unsigned char)polygonID);
}

THUMB void MenuSprite::setDepth(int a)
{
    sprite_.depth_ = a;
}

THUMB void MenuSprite::setRotation(int a)
{
    sprite_.rotation_ = a;
}

THUMB void MenuSprite::setColor(unsigned char r, unsigned char g, unsigned char b)
{
    sprite_.setColor(r, g, b);
}

THUMB void MenuSprite::setColor555(int color)
{
    sprite_.setColor(color);
}
