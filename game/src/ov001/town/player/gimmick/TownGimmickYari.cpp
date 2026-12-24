#include "ov001/town/player/gimmick/MapGimmickBase.hpp"
#include "ov001/town/TownStageManager.hpp"
#include "main/sound/SoundManager.hpp"

#pragma thumb on

#ifndef DQV_NATIVE
inline void twn::MapGimmickBase::execute()
{
}
#endif

#ifndef DQV_NATIVE
inline bool twn::MapGimmickBase::isEnd()
{
    return true;
}
#endif

void twn::TownGimmickYari::setAnimation(int uid)
{
    TownStageManager::getSingleton()->setMapObjAnimRegist(uid, 1);
    TownStageManager::getSingleton()->setMapObjAnimRegist(uid, 2);
    TownStageManager::getSingleton()->startMapObjAnimRegist(uid);
    SoundManager::playSe(0x1a4, 0);
}
