#include "ov001/town/stage/effect/TownSpotlight.hpp"
#include "main/dss/RenderObject.hpp"
#ifdef DQV_NATIVE
#include "main/dss/DisplayManager.hpp"
#include "DualScreen.hpp"
#endif

#pragma thumb on

twn::TownSpotlightLight::TownSpotlightLight() : enable_(false)
{
    x_ = 0;
    y_ = 0;
}

twn::TownSpotlightLight::~TownSpotlightLight()
{
}

void twn::TownSpotlightLight::activate(int index, dss::Fix32Vector3* pos)
{
    index_ = index;
    enable_ = true;
    pos_ = pos;
    size_ = 0x40;
    alpha_ = 1;
}

void twn::TownSpotlightLight::deactivate()
{
    enable_ = false;
    pos_ = 0;
}

void twn::TownSpotlightLight::loadSprites()
{
    sprite_[0].loadFile("data/mask/en02.tex", 0);
    sprite_[1].loadFile("data/mask/en01.tex", 0);
    for (int i = 0; i < 2; i++) {
        sprite_[i].setBothScreens();
        sprite_[i].setPolygonID(0x3e);
        sprite_[i].setDepth(0);
        sprite_[i].setPosition(0, 0);
        sprite_[i].setSize(0, 0);
        sprite_[i].setAlpha(1);
        sprite_[i].setPolygonID(0x3c);
    }
}

void twn::TownSpotlightLight::releaseSprites()
{
    for (int i = 0; i < 2; i++) {
        sprite_[i].unload();
    }
}

void twn::TownSpotlightLight::draw(int screen)
{
#ifdef DQV_NATIVE
    // One picture for both screens: the 2D drawn in a frame shows on that
    // frame's screen (bottom on odd frames), so the circle is drawn on the
    // frames of the screens it falls on (update gives its place in
    // the bottom screen's pixels).
    if (pc::unifiedFrame()) {
        const int y = (getDisplayFrame() & 1) ? y_ : y_ + 192;
        if (enable_ && x_ != -0x8000 && x_ > -size_ && x_ < 256 && y > -size_ && y < 192) {
            sprite_[screen].setPosition(x_ / 2, y * 2 / 3);
            sprite_[screen].setSize(size_ / 2, size_ * 2 / 3);
            sprite_[screen].setAlpha(alpha_);
            sprite_[screen].setColor555(color_);
            sprite_[screen].draw();
        }
        return;
    }
#endif
    if (enable_ && x_ >= 0 && y_ >= 0) {
        sprite_[screen].setPosition(x_ / 2, y_ * 2 / 3);
        sprite_[screen].setSize(size_ / 2, size_ * 2 / 3);
        sprite_[screen].setAlpha(alpha_);
        sprite_[screen].setColor555(color_);
        sprite_[screen].draw();
    }
}

void twn::TownSpotlightLight::update()
{
    if (enable_) {
        setProjectedPointPos(index_, *pos_);
        dss::Vector2<int>* point = getProjectedPointScreenPos(index_);
#ifdef DQV_NATIVE
        // The unified projection spreads the 256x192 view over the whole
        // canvas (DualScreen extendProjection): back to the bottom screen's pixels.
        if (pc::unifiedFrame()) {
            if (point->vx == -1 && point->vy == -1) {
                x_ = -0x8000;
                y_ = -0x8000;
                return;
            }
            const float width = pc::dualScreen().canvasWidth;
            x_ = (int)(point->vx * width / 256 - (width - 256) / 2) - size_ / 2;
            y_ = point->vy * 2 - 192 - size_ * 2 / 3;
            return;
        }
#endif
        x_ = point->vx - size_ / 2;
        y_ = point->vy - size_ * 2 / 3;
    }
}

twn::TownSpotlight::TownSpotlight() : enable_(false)
{
}

twn::TownSpotlight::~TownSpotlight()
{
}

void twn::TownSpotlight::setup()
{
    cleanup();
    blind_.screens_ = 3;
    blind_.setPolygonID(0x3e);
    blind_.depth_ = 0;
    blind_.setAlpha(0x1e);
    blind_.setPosition(0, 0);
    blind_.setSize(0x80, 0x80);
    blind_.setColor(0, 0, 0);
    blind_.setPolygonID(0x3c);
    TownSpotlightLight::loadSprites();
    setup_ = true;
}

void twn::TownSpotlight::setLight(int index, dss::Fix32Vector3* pos)
{
    light_[index].activate(index + 8, pos);
}

void twn::TownSpotlight::clearLight(int index)
{
    light_[index].deactivate();
}

void twn::TownSpotlight::cleanup()
{
    if (setup_) {
        TownSpotlightLight::releaseSprites();
        setup_ = false;
        setEnable(false);
        for (int i = 0; i < LIGHT_MAX; i++) {
            clearLight(i);
        }
    }
}

void twn::TownSpotlight::update()
{
    if (enable_) {
        for (int i = 0; i < LIGHT_MAX; i++) {
            light_[i].update();
        }
    }
}

void twn::TownSpotlight::draw()
{
    if (enable_) {
        setupOrtho2DFine();
        for (int screen = 0; screen < 2; screen++) {
            for (int i = 0; i < LIGHT_MAX; i++) {
                light_[i].draw(screen);
            }
        }
        blind_.draw();
    }
}

void twn::TownSpotlight::setEnable(int enable)
{
    gMapPointsShown = enable;
    enable_ = enable;
}

void twn::TownSpotlight::setBlindAlpha(unsigned char alpha)
{
    blind_.setAlpha(alpha);
}

void twn::TownSpotlight::setBlindColor(int r, int g, int b)
{
    blind_.setColor(r, g, b);
}

MenuSprite twn::TownSpotlightLight::sprite_[2];
