// Native, non-matching implementations of the MagicFireBall functions that upstream has not decompiled yet.
#include <Black/MagicFireBall.h>

#include <Black/Game.h>

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

// Only the empty case is native so far; making fire balls known to the hand's collision traps.
// BW1W120 00682950 BW1M119 01017bf0
void MagicFireBall::DrawCollisions()
{
	if (GGame::g_game->GameLists.MagicFireBalls.head != NULL)
	{
		bw1_trap_missing_function("MagicFireBall::DrawCollisions drawing of fire ball collisions [BW1W120 00682950]");
	}
}
