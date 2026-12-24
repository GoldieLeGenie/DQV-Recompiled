#pragma ipa file
#include "ov000/btl/BattleMonsterMask.hpp"
#include "ov000/status/MonsterParty.hpp"
#include "ov018/btl/BattleMonsterDraw2.hpp"
#include "main/btl/MonsterData.hpp"
#include "main/window/MapPoint.hpp"
#include "main/dss/RenderObject.hpp"
#ifdef DQV_NATIVE
#include "DualScreen.hpp"
#include "ov000/btl/BattleCamera.hpp"
#endif

inline btl::BattleMonster& btl::BattleMonsterDraw2::getMonster(int index) { return monsters_[index]; }

namespace btl {
    static dss::Fix32 scale(1.0f);
}

int btl::BattleMonsterMask::monsterRectTemp[MONSTER_MAX];

THUMB btl::BattleMonsterMask::BattleMonsterMask() : select_(-1)
{
}

THUMB btl::BattleMonsterMask::~BattleMonsterMask()
{
}

THUMB btl::BattleMonsterMask* btl::BattleMonsterMask::getSingleton()
{
    static BattleMonsterMask battleMonsterMask;
    return &battleMonsterMask;
}

THUMB void btl::BattleMonsterMask::initialize()
{
    sprite_.screens_ = 3;
    sprite_.setPolygonID(0x3e);
    sprite_.depth_ = 0;
    sprite_.setAlpha(10);
    sprite_.setPosition(0, 0);
    sprite_.setSize(0x80, 0x80);
    sprite_.enable_ = 0;
    sprite_.setColor(0, 0, 0);
    mask_[0].loadFile("data/mask/en02.tex", 0);
    mask_[0].setAlpha(1);
    mask_[1].loadFile("data/mask/en01.tex", 0);
    mask_[1].setAlpha(1);
    for (int i = 0; i < MASK_MAX; i++) {
        mask_[i].setBothScreens();
        mask_[i].setPolygonID(0x3e);
        mask_[i].setDepth(0);
        mask_[i].setPosition(0, 0);
        mask_[i].setEnabled(0);
    }
    scale_ = 0x1000;
    gMapPointsShown = 1;
}

THUMB void btl::BattleMonsterMask::setup()
{
    select_ = -1;
    int count = status::g_Monster.getCount();
    for (int i = 0; i < count; i++) {
        if (status::g_Monster.getMonsterStatus(i).haveStatusInfo_.drawCtrlId_ != -1) {
            calcTargetPos(i);
        }
    }
}

THUMB void btl::BattleMonsterMask::terminate()
{
    for (int i = 0; i < MASK_MAX; i++) {
        mask_[i].unload();
    }
    gMapPointsShown = 0;
}

THUMB void btl::BattleMonsterMask::execute()
{
}

THUMB void btl::BattleMonsterMask::select(int groupId)
{
    select_ = groupId;
}

THUMB void btl::BattleMonsterMask::draw()
{
#ifdef DQV_NATIVE
    // Zoomed 16:9 battles: the zoom that keeps every monster clear of the
    // windows, from their sizes.
    {
        double fit = 0, extent = 0, across = 0, spanTop = 0, spanBottom = 0;
        bool span = false;
        // Across: the monsters and their name plates stay within the band
        // around the DS bottom screen (the plates are drawn there). Their
        // places, unzoomed, from the last projection, while the camera rests
        // (it pans in attacks).
        const bool resting = !BattleCamera::getSingleton()->isCameraAnimation();
        const double zoomUsed = pc::battlePositionZoom(), shiftUsed = pc::battlePositionShift();
        for (int i = 0; i < status::g_Monster.getCount(); i++) {
            if (!status::g_Monster.getMonsterStatus(i).isBattleEnable()) {
                continue;
            }
            short* rect = MonsterTaiData[status::g_Monster.getMonsterIndex(i)];
            const int h = dss::abs<int>(rect[1] - rect[3]);
            double monsterFit = pc::battleZoomToFit(h, rect[3] / 2);
            const dss::Vector2<int> screen = *getProjectedPointPlace(i);
            if (resting && zoomUsed > 0) {
                const double from = (screen.vx - 128) / zoomUsed;
                const double half = dss::abs<int>(rect[2] - rect[4]) / 2.0;
                const double side = from < 0 ? -from : from;
                // z side + max(z half, plate half) <= the band's half width.
                constexpr double room = 124 + pc::battleBandSide, plateHalf = 36;
                double zoomAcross = side + half > 0 ? room / (side + half) : 4;
                if (zoomAcross * half < plateHalf && side > 0) {
                    zoomAcross = (room - plateHalf) / side;
                }
                across = across == 0 ? zoomAcross : (zoomAcross < across ? zoomAcross : across);
                // Its sprite's top and bottom, unzoomed (y' = zoom y + shift).
                const double feet = (screen.vy - shiftUsed) / zoomUsed, top = feet - rect[1], bottom = feet - rect[3];
                spanTop = !span || top < spanTop ? top : spanTop;
                spanBottom = !span || bottom > spanBottom ? bottom : spanBottom;
                span = true;
            }
            if (h + rect[3] / 2 > extent) {
                extent = h + rect[3] / 2;
            }
            fit = fit == 0 ? monsterFit : (monsterFit < fit ? monsterFit : fit);
        }
        if (fit > 0) {
            pc::setBattleZoomAcross(across);
            pc::setBattleZoomFit(fit); // kept once the monsters are gone (victory)
            pc::setBattleMonsterExtent(extent);
            if (span) {
                pc::setBattleMonsterSpan(spanTop, spanBottom);
            }
        }
    }
#endif
    if (select_ < 0) {
        sprite_.enable_ = 0;
        for (int i = 0; i < MASK_MAX; i++) {
            mask_[i].setEnabled(0);
        }
        return;
    }
    sprite_.enable_ = 1;
    for (int i = 0; i < MASK_MAX; i++) {
        mask_[i].setEnabled(1);
    }
    for (int i = 0; i < status::g_Monster.getCount(); i++) {
        if (status::g_Monster.getMonsterStatus(i).isBattleEnable() && select_ == status::g_Monster.getMonsterGroup(i)) {
            targetPos[i] = getTargetPos(i);
        }
    }
    setupOrtho2DFine();
    for (int j = 0; j < MASK_MAX; j++) {
        for (int i = 0; i < MONSTER_MAX; i++) {
            if (select_ == status::g_Monster.getMonsterGroup(i) && status::g_Monster.getMonsterStatus(i).isBattleEnable()) {
                mask_[j].setPosition(targetPos[i].vx / 2, targetPos[i].vy * 2 / 3);
                mask_[j].setRotation(0);
                mask_[j].draw();
            }
        }
    }
    sprite_.draw();
}

THUMB void btl::BattleMonsterMask::calcTargetPos(int actorindex)
{
    dss::Fix32 x;
    dss::Fix32 y;
    dss::Fix32Vector3 pos;
    int index = status::g_Monster.getMonsterStatus(actorindex).haveStatusInfo_.drawCtrlId_;
    dss::Fix32Vector3* position = BattleMonsterDraw2::getSingleton().getMonster(index).monsterDraw_.getPosition();
    pos = dss::Fix32Vector3(*position);
    setProjectedPointPos(actorindex, pos);
}

THUMB dss::Vector2<int> btl::BattleMonsterMask::getTargetPos(int actorindex)
{
    dss::Vector2<int> screen;
    int monster;
    if (status::g_Monster.getMonsterStatus(actorindex).haveStatusInfo_.isMosyasExec()) {
        monster = status::g_Monster.getMonsterStatus(actorindex).mosyasMonsterIndex_;
    }
    else {
        monster = status::g_Monster.getMonsterIndex(actorindex);
    }
    short* rect = MonsterTaiData[monster];
    int maskScaleX = dss::abs<int>(rect[1] - rect[3]);
    int maskScaleY = (scale_ * dss::abs<int>(rect[2] - rect[4])).value / 4096;
    maskScaleX = (scale_ * maskScaleX).value / 4096;
    screen = *getProjectedPointScreenPos(actorindex);
    maskScaleY = maskScaleY * 2 / 3;
#ifdef DQV_NATIVE
    // Zoomed 16:9 battles: the light around the target grows with the monster.
    maskScaleX = (int)(maskScaleX * pc::battleSpriteScale() + 0.5);
    maskScaleY = (int)(maskScaleY * pc::battleSpriteScale() + 0.5);
#endif
    screen.vx -= maskScaleY;
    screen.vy -= maskScaleX;
    for (int i = 0; i < MASK_MAX; i++) {
        mask_[i].setSize(maskScaleY, maskScaleX);
    }
    return screen;
}

THUMB int* btl::BattleMonsterMask::getMonsterTouchRect(int actorindex)
{
    int monster;
    if (status::g_Monster.getMonsterStatus(actorindex).haveStatusInfo_.isMosyasExec()) {
        monster = status::g_Monster.getMonsterStatus(actorindex).mosyasMonsterIndex_;
    }
    else {
        monster = status::g_Monster.getMonsterIndex(actorindex);
    }
    short* rect = MonsterTaiData[monster];
    int width = dss::abs<int>(rect[2] - rect[4]);
    int height = dss::abs<int>(rect[1] - rect[3]);
#ifdef DQV_NATIVE
    // Zoomed 16:9 battles draw the monsters larger: their name and touch area
    // follow their size on screen.
    const double spriteScale = pc::battleSpriteScale();
    width = (int)(width * spriteScale + 0.5);
    height = (int)(height * spriteScale + 0.5);
#endif
    dss::Vector2<int> screen = *getProjectedPointScreenPos(actorindex);
    monsterRectTemp[0] = status::g_Monster.getMonsterGroup(actorindex);
    monsterRectTemp[1] = screen.vx - width / 2;
    monsterRectTemp[2] = screen.vy - height - rect[3] / 2;
    monsterRectTemp[3] = screen.vx + width / 2;
    monsterRectTemp[4] = screen.vy;
    return monsterRectTemp;
}
