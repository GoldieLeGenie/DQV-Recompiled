#pragma once
#ifdef DQV_NATIVE

// What earns the PC version's achievements (native/Achievements.hpp), seen
// from the game: the messages it shows, its battles, its shops and, a few
// times a second, the story and the party's belongings.
namespace achievement {
// A message about to be shown (its id in data/MESS5).
void onMessage(unsigned int messageId);
// A party member spends MP on a battle action.
void onMagicSpent();
// An item is bought, with gold or casino tokens.
void onPurchase(int item);
// The battle ends, before the party returns to the map.
void onBattleEnd();
// Once per game frame, between frames.
void onFrame();
}
#endif
