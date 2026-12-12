// Native, non-matching implementations of the whale functions that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/GlobalGameLists.h>
#include <Black/Whale.h>

// BW1W120 00775140 BW1M119 01090cd0
void Whale::ProcessAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->Process();
	}
}

// BW1W120 00775120 BW1M119 01091d60
void Whale::PreDrawAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->PreDraw();
	}
}
