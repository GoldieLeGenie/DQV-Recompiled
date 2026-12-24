#ifdef DQV_NATIVE
#include "main/achievement/AchievementTriggers.hpp"
#include "main/btl/Encount.hpp"
#include "main/cmn/CommonRuraData.hpp"
#include "main/global/GlobalSystem.hpp"
#include "main/status/BattleResult.hpp"
#include "main/status/GameFlag.hpp"
#include "main/status/PartyStatus.hpp"
#include "main/status/PlayerData.hpp"
#include "main/status/PlayerStatus.hpp"
#include "main/status/StageInfo.hpp"
#include "main/status/StoryStatus.hpp"
#include "main/status/TouchData.hpp"
#include "Achievements.hpp"

namespace {
enum { CHAPTER_CHILD = 1, CHAPTER_TEEN = 2, CHAPTER_ADULT = 3, CHAPTER_ENDING = 5 };
// Characters (kind index).
enum {
    PLAYER_HERO = 1,
    PLAYER_BIANCA_CHILD = 3,
    PLAYER_HARRY = 7,
    PLAYER_SON = 13,
    PLAYER_SABER = 17,
    PLAYER_SLIME = 18,
    PLAYER_HEALSLIME = 21,
    PLAYER_LIQUID_METAL_SLIME = 31,
    PLAYER_REBJORN = 59,
    PLAYER_METAL_SLIME = 75,
    PLAYER_DWIGHT = 82,
    PLAYER_FIRST_MONSTER = 18, // to 87: the monsters met and recruited
    PLAYER_LAST_MONSTER = 87,
};
// Monsters (index).
enum {
    MONSTER_KON = 17,
    MONSTER_KON_2 = 35, // once his barrier is gone
    MONSTER_METAL_SLIME = 45,
    MONSTER_FAUX_DOWAGER = 64,
    MONSTER_LIQUID_METAL_SLIME = 75,
    MONSTER_ROBBIN_HOOD = 76,
    MONSTER_SLON = 82,
    MONSTER_LADJA = 87,
    MONSTER_METAL_KING_SLIME = 162,
    MONSTER_ESTARK = 229,
    MONSTER_NIMZO_LAST_FORM = 232,
    MONSTER_LADJA_LAST = 235, // Mt Zugzwang
    MONSTER_LIVING_STATUE = 245,
};
enum { ENCOUNT_MAGMEN = 155 }; // Mt Magmageddon's guardians
// Items (index).
enum {
    ITEM_METAL_KING_SWORD = 29,
    ITEM_PALLIUM_REGALE = 115,
    ITEM_METAL_KING_SHIELD = 133,
    ITEM_HERMES_HAT = 144,
    ITEM_CIRCLE_OF_FIRE = 158,
    ITEM_CIRCLE_OF_WATER = 159,
    ITEM_FLYING_CARPET = 190,
    ITEM_RAS_MIRROR = 193,
    ITEM_GOLD_ORB = 203,
};
enum { BOOK_PAGES = 202 };

void unlock(int id)
{
    pc::unlockAchievement(pc::achievementIndex(id));
}
bool unlocked(int id)
{
    return pc::achievementUnlocked(pc::achievementIndex(id));
}
void unlockIf(int id, bool earned)
{
    if (earned) {
        unlock(id);
    }
}
bool story(int flag)
{
    return g_AreaFlag.check(flag);
}

// A flag of the story, kept in the adventure log, that earns an achievement.
struct StoryTrigger {
    int flag;
    int id;
};
const StoryTrigger s_story[] = {
    { 863, 162438 }, // Saber named, joins the party
    { 92, 162439 },  // Lots about Locks read
    { 97, 162440 },  // the Herald of Spring
    { 137, 162444 }, // the wagon bought
    { 164, 162447 }, // King Wilbur's key
    { 178, 162450 }, // the Big Book of Beasts bought
    { 200, 162452 }, // Zoom learnt
    { 249, 162458 }, // Queen Cleohatra's helm tried on
    { 267, 162459 }, // the old woman of Mt Batten sharpened the weapon
    { 283, 162460 }, // the Royal Insignia
    { 284, 162461 }, // Sancho sees the Zenithian Sword, the queen is gone
    { 297, 162462 }, // eight years later, back at Gotha
    { 154, 162465 }, // five gold coins for the beggar
    { 359, 162471 }, // the son wears the helm
    { 373, 162474 }, // the magma staff
    { 379, 162475 }, // the hole under the gold orb's pedestal
    { 406, 162476 }, // the orbs switched
    { 440, 162479 }, // the Zenith Dragon is back
    { 422, 162480 }, // the ultimate key
    { 442, 162482 }, // the Zenithian Armour
    { 450, 162485 }, // the Circle of Life
    { 487, 162488 }, // Ladja defeated at Mt Zugzwang
    { 550, 162490 }, // the ending
    { 426, 162492 }, // Hocus Pocus learnt
    { 551, 162498 }, // Estark defeated
    { 552, 162499 }, // in fifteen turns
};

// A message that earns an achievement.
struct MessageTrigger {
    unsigned int message;
    int id;
};
const MessageTrigger s_messages[] = {
    { 25408, 162484 }, // To my dear little sister Maria, I'm afraid my days are numbered.
    { 24351, 162493 }, // Debora: ...Unless you can just flick a switch...
    { 13750, 162497 }, // Old Man Nick Knack: So ye've finally gathered all the souvenirs...
};

// Treasures (chests, drawers, pots...), by the flag that remembers them. The
// gifts and doubles handed over by a script are left out, and so are the
// T 'n' T boards. What a magic or ultimate key locks belongs to adulthood.
struct Range {
    short first;
    short last;
};
const Range s_childDungeons[] = { { 1, 10 }, { 21, 22 }, { 64, 70 }, { 74, 77 }, { 79, 81 }, { 83, 86 }, { 584, 586 }, { 589, 589 } };
const Range s_childTowns[] = { { 27, 27 }, { 168, 174 }, { 177, 177 }, { 179, 179 }, { 183, 185 }, { 188, 188 }, { 263, 263 }, { 281, 284 }, { 293, 293 } };
const Range s_teenDungeons[] = { { 72, 73 }, { 87, 88 }, { 90, 101 }, { 103, 108 }, { 110, 112 }, { 114, 115 }, { 117, 117 }, { 119, 121 },
                                 { 123, 127 }, { 552, 558 }, { 560, 560 }, { 562, 565 }, { 567, 569 } };
const Range s_teenTowns[] = { { 28, 31 }, { 34, 37 }, { 39, 44 }, { 48, 48 }, { 51, 58 }, { 189, 190 }, { 197, 202 }, { 204, 213 }, { 215, 231 },
                              { 234, 240 }, { 243, 244 }, { 246, 252 }, { 266, 267 }, { 270, 271 }, { 275, 276 }, { 296, 296 }, { 303, 310 } };
const Range s_adultDungeons[] = { { 128, 141 }, { 145, 150 }, { 152, 153 }, { 155, 161 }, { 166, 167 }, { 570, 576 }, { 578, 583 }, { 587, 588 }, { 590, 596 } };
const Range s_adultTowns[] = { { 25, 26 }, { 45, 47 }, { 49, 50 }, { 59, 63 }, { 180, 182 }, { 187, 187 }, { 203, 203 }, { 214, 214 }, { 241, 241 },
                               { 253, 262 }, { 268, 269 }, { 272, 274 }, { 277, 280 }, { 597, 599 } };

bool treasure(int flag)
{
    return status::g_StageInfo.getFurnFlag(flag);
}
template <int COUNT> void checkTreasures(int id, const Range (&ranges)[COUNT])
{
    if (unlocked(id)) {
        return;
    }
    for (const Range& range : ranges) {
        for (int flag = range.first; flag <= range.last; flag++) {
            if (!treasure(flag)) {
                return;
            }
        }
    }
    unlock(id);
}

// A character who left keeps their record: the place's flag says whether it is taken.
bool isMember(status::PartyStatusData& party, int ctrl)
{
    return party.playerStatusFlag_[ctrl].check(1) && party.isPlayer(ctrl);
}
template <typename F> void forEachMember(F f)
{
    status::PartyStatusData& party = status::g_Party.partyStatusData_;
    for (int i = 0; i < 10; i++) {
        if (isMember(party, i)) {
            f(party.playerStatus_[i]);
        }
    }
}
int kindOf(status::PlayerStatus& player)
{
    return player.haveStatusInfo_.haveStatus_.playerKindIndex_;
}
bool hasItem(int item)
{
    bool found = status::g_Party.haveItemSack_.isItem(item);
    forEachMember([&](status::PlayerStatus& player) {
        if (player.haveStatusInfo_.haveItem_.isItem(item)) {
            found = true;
        }
    });
    return found;
}
bool inParty(int kind, int level = 0)
{
    bool found = false;
    forEachMember([&](status::PlayerStatus& player) {
        if (kindOf(player) == kind && player.haveStatusInfo_.haveStatus_.level_ >= level) {
            found = true;
        }
    });
    return found;
}
// Three of each kind may be recruited.
bool recruited(int kind)
{
    return status::PlayerDataAll::getFriendMonsterCountInMonster(kind) > 0;
}
// Whether the monster's page of the Big Book of Beasts counts a defeat.
bool defeated(int monster)
{
    const int page = status::g_BattleResult.getMonsterBookIndex(monster);
    return page >= 0 && page < BOOK_PAGES && status::g_BattleResult.result_[page].monsterCount_ > 0;
}

// The Circle rings, set on the statues of Estuary Sanctuary then taken back.
void checkRings()
{
    const int id = 162486;
    const int index = pc::achievementIndex(id);
    if (pc::achievementUnlocked(index)) {
        return;
    }
    const int rings[] = { 478, 479, 480 };
    for (int i = 0; i < 3; i++) {
        if (story(rings[i])) {
            pc::addAchievementProgress(index, 1u << i);
        } else if (pc::achievementProgress(index) & (1u << i)) {
            pc::addAchievementProgress(index, 8u << i);
        }
    }
    unlockIf(id, (pc::achievementProgress(index) & 0x3f) == 0x3f);
}

void checkStory(int chapter)
{
    for (const StoryTrigger& trigger : s_story) {
        unlockIf(trigger.id, story(trigger.flag));
    }
    unlockIf(162435, story(61) && story(117)); // the boulder moved, the bluestone taken
    unlockIf(162437, chapter != CHAPTER_CHILD || hasItem(ITEM_GOLD_ORB));
    unlockIf(162441, chapter != CHAPTER_CHILD);
    unlockIf(162446, story(143) && story(301));
    unlockIf(162448, story(173) || hasItem(ITEM_RAS_MIRROR));
    unlockIf(162453, story(217) || hasItem(ITEM_CIRCLE_OF_FIRE));
    unlockIf(162455, story(220) || hasItem(ITEM_CIRCLE_OF_WATER));
    // The bride: Bianca, Nera or Debora.
    unlockIf(162456, story(235) || story(236) || story(601));
    unlockIf(162468, (story(236) || story(601)) && treasure(232) && treasure(233));
    unlockIf(162462, chapter == CHAPTER_ADULT || chapter == CHAPTER_ENDING);
    bool towers = true;
    for (int flag = 285; flag <= 290; flag++) { // the guards of both towers
        towers = towers && story(flag);
    }
    unlockIf(162466, towers && story(296));
    unlockIf(162483, story(447) && story(448));
    // The Merry Men of Coburg, Stockenbarrel and Precaria, and their chests.
    unlockIf(162494, story(383) && story(464) && story(484) && treasure(33) && treasure(245) && treasure(261));
    bool zoom = story(200);
    for (int place = 1; place < cmn::CommonRuraData::maxRuraFlag; place++) {
        zoom = zoom && story(place);
    }
    unlockIf(162487, zoom);
    checkRings();
}

void checkParty()
{
    unlockIf(162451, inParty(PLAYER_SABER));
    unlockIf(162472, hasItem(ITEM_HERMES_HAT));
    unlockIf(162473, hasItem(ITEM_FLYING_CARPET));
    unlockIf(162481, hasItem(ITEM_PALLIUM_REGALE));
    unlockIf(162495, recruited(PLAYER_DWIGHT));
    unlockIf(162500, recruited(PLAYER_REBJORN));
    if (!unlocked(162513)) {
        int kinds = 0;
        for (int kind = PLAYER_FIRST_MONSTER; kind <= PLAYER_LAST_MONSTER; kind++) {
            kinds += recruited(kind);
        }
        unlockIf(162512, kinds >= 35);
        unlockIf(162513, kinds >= 70);
    }
}

void checkRecords()
{
    unlockIf(162460, defeated(MONSTER_ROBBIN_HOOD));
    unlockIf(162463, defeated(MONSTER_METAL_SLIME));
    unlockIf(162464, defeated(MONSTER_LIQUID_METAL_SLIME));
    unlockIf(162496, defeated(MONSTER_METAL_KING_SLIME));
    if (!unlocked(162511)) {
        int pages = 0;
        for (int page = 0; page < BOOK_PAGES; page++) {
            pages += status::g_BattleResult.result_[page].monsterCount_ > 0;
        }
        unlockIf(162510, pages >= BOOK_PAGES / 2);
        unlockIf(162511, pages == BOOK_PAGES);
    }
    for (const status::TOUCH_RANKING_DATA& record : status::g_TouchData.ranking_) {
        unlockIf(162501, record.stage > 10);
        unlockIf(162502, record.score >= 5000);
    }
    checkTreasures(162442, s_childDungeons);
    checkTreasures(162443, s_childTowns);
    checkTreasures(162469, s_teenDungeons);
    checkTreasures(162470, s_teenTowns);
    checkTreasures(162508, s_adultDungeons);
    checkTreasures(162509, s_adultTowns);
}

// The current battle: who fought outside the wagon, who fell, the MP spent.
unsigned long long s_fighters[2] = {};
unsigned s_aliveBefore = 0;
bool s_someoneFell = false;
bool s_magicSpent = false;
int s_part = -1;
int s_frame = 0;

void startBattle()
{
    s_fighters[0] = s_fighters[1] = 0;
    s_aliveBefore = 0;
    s_someoneFell = false;
    s_magicSpent = false;
}
void watchBattle()
{
    status::PartyStatusData& party = status::g_Party.partyStatusData_;
    for (int ctrl : party.orderOutside_) {
        if (ctrl >= 0 && ctrl < 10 && isMember(party, ctrl)) {
            const int kind = kindOf(party.playerStatus_[ctrl]);
            if (kind < 128) {
                s_fighters[kind / 64] |= 1ull << (kind % 64);
            }
        }
    }
    for (int i = 0; i < 10; i++) {
        if (!isMember(party, i)) {
            continue;
        }
        const unsigned bit = 1u << i;
        if (party.playerStatus_[i].haveStatusInfo_.haveStatus_.baseStatus_.hp_ != 0) {
            s_aliveBefore |= bit;
        } else if (s_aliveBefore & bit) {
            s_someoneFell = true;
        }
    }
}
// Whether exactly these characters fought.
bool onlyFighters(std::initializer_list<int> kinds)
{
    unsigned long long expected[2] = {};
    for (int kind : kinds) {
        expected[kind / 64] |= 1ull << (kind % 64);
    }
    return s_fighters[0] == expected[0] && s_fighters[1] == expected[1];
}
} // namespace

void achievement::onMessage(unsigned int messageId)
{
    for (const MessageTrigger& trigger : s_messages) {
        if (trigger.message == messageId) {
            unlock(trigger.id);
        }
    }
}

void achievement::onMagicSpent()
{
    s_magicSpent = true;
}

void achievement::onPurchase(int item)
{
    unlockIf(162503, item == ITEM_METAL_KING_SHIELD);
    unlockIf(162504, item == ITEM_METAL_KING_SWORD);
}

void achievement::onBattleEnd()
{
    if (!status::g_BattleResult.playerVictory_) {
        return;
    }
    watchBattle();
    btl::Encount* encount = btl::Encount::getSingleton();
    const auto fought = [&](int monster) {
        for (int group = 0; group < 4; group++) {
            if (encount->monsterCount_[group] > 0 && encount->monsterIndex_[group] == monster) {
                return true;
            }
        }
        return false;
    };
    const auto level = [](int kind, int most) { return inParty(kind) && !inParty(kind, most + 1); };

    unlockIf(162436, fought(MONSTER_LIVING_STATUE) && !inParty(PLAYER_BIANCA_CHILD));
    unlockIf(162449, fought(MONSTER_FAUX_DOWAGER) && inParty(PLAYER_HARRY, 15));
    unlockIf(162454, encount->tileId_ == ENCOUNT_MAGMEN && !s_someoneFell && !s_magicSpent);
    unlockIf(162467, (fought(MONSTER_KON) || fought(MONSTER_KON_2)) && !s_magicSpent);
    unlockIf(162477, fought(MONSTER_SLON) && onlyFighters({ PLAYER_HERO }) && level(PLAYER_HERO, 35));
    unlockIf(162478, fought(MONSTER_LADJA) && onlyFighters({ PLAYER_HERO }) && level(PLAYER_HERO, 40));
    unlockIf(162489, fought(MONSTER_LADJA_LAST) && onlyFighters({ PLAYER_HERO, PLAYER_SON }));
    if (fought(MONSTER_NIMZO_LAST_FORM)) {
        unlock(162490);
        unlockIf(162491, onlyFighters({ PLAYER_SLIME, PLAYER_HEALSLIME, PLAYER_METAL_SLIME, PLAYER_LIQUID_METAL_SLIME }));
    }
    unlockIf(162498, fought(MONSTER_ESTARK));
}

void achievement::onFrame()
{
    const int part = gGlobalSystem.getCurrentPart();
    if (part != s_part) {
        if (part == dq5::BATTLE_PART) {
            startBattle();
        }
        s_part = part;
    }
    if (part == dq5::BATTLE_PART) {
        watchBattle();
        return;
    }
    // A few times a second, in towns, dungeons and on the world map.
    if (++s_frame % 20 != 0 || (part != dq5::TOWN_PART && part != dq5::FIELD_PART)) {
        return;
    }
    const int chapter = status::g_Story.chapter_;
    if (chapter == CHAPTER_CHILD || chapter == CHAPTER_TEEN || chapter == CHAPTER_ADULT || chapter == CHAPTER_ENDING) {
        checkStory(chapter);
        checkParty();
        checkRecords();
    }
}
#endif
