// ov019 (TownMenuInstances.cpp) keeps the weak vtable of the abstract CursorMoveBase and the linker
// merges same-name weak vtables across overlays: the copy of this unit gets its own name (and is dead-stripped)
#define CursorMoveBase CursorMoveBase_ov010
#include "ov018/menu/BattleMenu.hpp"
#undef CursorMoveBase

// global instances of the battle menus
THUMB
BattleMenu_TEST gBattleMenu_TEST;
BattleMenu_ROOT gBattleMenu_ROOT;
BattleMenu_ATTACK gBattleMenu_ATTACK;
BattleMenu_ACTIONMENU gBattleMenu_ACTIONMENU;
BattleMenu_AttackCancel gBattleMenu_AttackCancel;
BattleMenu_MAGIC gBattleMenu_MAGIC;
BattleMenu_MAGIC2ENEMY gBattleMenu_MAGIC2ENEMY;
BattleMenu_MAGIC2PARTY gBattleMenu_MAGIC2PARTY;
BattleMenu_ITEM gBattleMenu_ITEM;
BattleMenu_ITEMUSEEQUIP gBattleMenu_ITEMUSEEQUIP;
BattleMenu_ITEMUSE2ENEMY gBattleMenu_ITEMUSE2ENEMY;
BattleMenu_ITEMUSE2PARTY gBattleMenu_ITEMUSE2PARTY;
BattleMenu_TACTICSMENU gBattleMenu_TACTICSMENU;
BattleMenu_ARRAYMENU gBattleMenu_ARRAYMENU;
BattleMenu_ARRAY_CHANGE gBattleMenu_ARRAY_CHANGE;
BattleMenu_ARRAY_ALL gBattleMenu_ARRAY_ALL;
BattleMenu_NGMESSAGE gBattleMenu_NGMESSAGE;
BattleMenu_FriendSelect gBattleMenu_FriendSelect;
BattleMenu_FRIEND_ENTRANCE gBattleMenu_FRIEND_ENTRANCE;
BattleMenuSub_HISTORY gBattleMenuSub_HISTORY;
BattleMenu_StadiumAbort gBattleMenu_StadiumAbort;
