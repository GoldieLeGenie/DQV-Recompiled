#pragma ipa file
#include "main/object/SpriteCharacter.hpp"
#include "main/dss/Archive.hpp"
#include "main/dss/TextureObject.hpp"

#pragma thumb on

dss::BitFlag<unsigned char> SpriteCharacter::allFlag_(SpriteCharacter::FLAG_ANIM);
static TextureObject* s_shadowTexture;
static DataObject s_commonTex;
static int s_shadowDraw = 1;

SpriteCharacter::SpriteCharacter()
{
}

SpriteCharacter::~SpriteCharacter()
{
}

void SpriteCharacter::setup(const char* name, int width, int height, int flag)
{
    data_.setup(name, flag, 0);
    initialize(width, height);
}

void SpriteCharacter::initialize(int width, int height)
{
    textureNum_ = getArchiveFileCount(data_.getAddr());
    for (int i = 0; i < textureNum_; i++) {
        directionTextures_[i] = (TextureObject*)getArchiveFile(data_.getAddr(), i);
    }
    shownTexture_ = directionTextures_[0];
    shownTexture_->loadToVram(1);
    texture_ = shownTexture_;
    Sprite2D::setPosition(0, 0);
    anmIndex_ = 0;
    direction_ = -1;
    dispDirection_ = 0;
    frameWidth_ = width;
    frameHeight_ = height;
    resetFrame();
    shadow_.setup();
    flag_.flag_ |= FLAG_DEFAULT;
}

void SpriteCharacter::cleanup()
{
    shownTexture_->freeVram();
    data_.cleanup();
    shadow_.cleanup();
}

void SpriteCharacter::resetFrame()
{
    setSize(frameWidth_, frameHeight_);
    setTexCoord(0, 0, frameWidth_, frameHeight_);
    screens_ = 1;
}

void SpriteCharacter::setAlpha(int alpha)
{
    RenderObject::setAlpha(alpha);
    shadow_.setAlpha((unsigned char)((unsigned int)alpha >> 1));
}

void SpriteCharacter::draw()
{
    if (flag_.check(FLAG_DISPLAY) == false) {
        return;
    }
    execute();
    Sprite2D::draw();
    if (flag_.check(FLAG_SHADOW)) {
        shadow_.draw();
    }
}

void SpriteCharacter::execute()
{
    if (flag_.check(FLAG_ANIM_NEUTRAL)) {
        if (!(allFlag_.flag_ & FLAG_ANIM)) {
            return;
        }
    } else if (!flag_.check(FLAG_ANIM)) {
        return;
    }
    switch (anmIndex_ / 12) {
    case 0:
        setTexCoord(0, 0, frameWidth_, frameHeight_);
        break;
    case 1:
        setTexCoord(frameWidth_, 0, frameWidth_ * 2, frameHeight_);
        break;
    case 2:
        setTexCoord(frameWidth_ * 2, 0, frameWidth_ * 3, frameHeight_);
        break;
    case 3:
        setTexCoord(frameWidth_, 0, frameWidth_ * 2, frameHeight_);
        break;
    }
    anmIndex_++;
    anmIndex_ = dss::loop<long>(anmIndex_, 0, 0x30);
}

void SpriteCharacter::selectDirectionTexture(int dir)
{
    if (dispDirection_ == dir && !flag_.check(FLAG_RELOAD)) {
        return;
    }
    shownTexture_->transferFrom(directionTextures_[dir], 0);
    dispDirection_ = dir;
}

void SpriteCharacter::reload()
{
    flag_.flag_ |= FLAG_RELOAD;
}

void SpriteCharacter::setPosition(int x, int y)
{
    Sprite2D::setPosition(x - frameWidth_ / 2, y - frameHeight_);
    if (flag_.check(FLAG_STAY)) {
        shadow_.setPosition(x, y);
    }
}

void SpriteCharacter::setPosition(dss::Vector2<int> pos)
{
    Sprite2D::setPosition(pos.vx - frameWidth_ / 2, pos.vy - frameHeight_);
    if (flag_.check(FLAG_STAY)) {
        shadow_.setPosition(pos.vx, pos.vy);
    }
}

void SpriteCharacter::setDirection(unsigned short dir)
{
    if (textureNum_ == 4) {
        direction_ = dir / 2;
        selectDirectionTexture(direction_);
    } else {
        direction_ = dir;
        selectDirectionTexture(direction_);
    }
}

void SpriteCharacter::setDisplayEnable(int flag)
{
    if (flag) {
        flag_.flag_ |= FLAG_DISPLAY;
    } else {
        flag_.flag_ &= ~FLAG_DISPLAY;
    }
}

int SpriteCharacter::isDisplayEnable()
{
    return flag_.check(FLAG_DISPLAY);
}

void SpriteCharacter::setShadowStay(int flag)
{
    if (flag) {
        flag_.flag_ |= FLAG_STAY;
    } else {
        flag_.flag_ &= ~FLAG_STAY;
    }
}

void SpriteCharacter::setAnimFlag(int flag)
{
    if (flag == 1) {
        flag_.flag_ |= FLAG_ANIM;
        flag_.flag_ &= ~FLAG_ANIM_NEUTRAL;
    } else if (flag == 2) {
        flag_.flag_ |= FLAG_ANIM_NEUTRAL;
    } else {
        flag_.flag_ &= ~FLAG_ANIM;
        flag_.flag_ &= ~FLAG_ANIM_NEUTRAL;
    }
}

void SpriteCharacter::setShadowFlag(int flag)
{
    if (flag) {
        flag_.flag_ |= FLAG_SHADOW;
    } else {
        flag_.flag_ &= ~FLAG_SHADOW;
    }
}

void SpriteCharacter::setAllCharaAnim(int flag)
{
    if (flag) {
        allFlag_.flag_ |= FLAG_ANIM;
    } else {
        allFlag_.flag_ &= ~FLAG_ANIM;
    }
}

int SpriteCharacter::getAllCharaAnim()
{
    return (allFlag_.flag_ & FLAG_ANIM) ? true : false;
}

int SpriteCharacter::isAllAnimation()
{
    if (!allFlag_.check(FLAG_ANIM)) {
        return false;
    }
    return true;
}

SpriteShadow::SpriteShadow()
{
}

SpriteShadow::~SpriteShadow()
{
}

void SpriteCharacter::loadShadowTexture()
{
    s_commonTex.setup("data/common.tex", 0, 0);
    s_shadowTexture = (TextureObject*)s_commonTex.getAddr();
    s_shadowTexture->loadToVram(1);
}

void SpriteCharacter::releaseShadowTexture()
{
    s_shadowTexture->freeVram();
    s_commonTex.cleanup();
}

void SpriteCharacter::reloadShadowTexture()
{
    if (s_shadowTexture) {
        s_shadowTexture->transferToVram(0);
    }
}

void SpriteShadow::setup()
{
    texture_ = s_shadowTexture;
    Sprite2D::setPosition(0, 0);
    setSize(0x12, 0xc);
    setTexCoord(0, 0, 0x20, 0x20);
    screens_ = 1;
    depth_ = 4;
    setAlpha(15);
}

void SpriteShadow::cleanup()
{
}

void SpriteShadow::draw()
{
    if (s_shadowDraw) {
        Sprite2D::draw();
    }
}

void SpriteShadow::setPosition(int x, int y)
{
    Sprite2D::setPosition(x - 9, y - 8);
}
