// Native implementation of the magic wood pile that upstream has not decompiled yet.
#include <Black/MagicWood.h>

#include <Black/Game.h>
#include <Black/PotInfo.h>

static const float MAGIC_WOOD_SCALE = 0.7f;

// BW1W120 00600d40 BW1M119 013c25f0
MagicWood::MagicWood() : Player(NULL) {}

// BW1W120 00600e20 BW1M119 013c24d0
MagicWood::MagicWood(const MapCoords& coords, GPlayer* player, uint32_t resource, MultiMapFixed* parent,
                     bool32_t create_reaction)
	: PileWood(coords, &GPotInfo::GetInfo()[POT_INFO_MAGIC_WOOD], resource, parent, NULL, create_reaction, 0.0f, 1.0f),
	  Player(NULL)
{
	Player = player != NULL ? player : GGame::g_game->MyPlayer();
	SetScale(MAGIC_WOOD_SCALE);
}

// BW1W120 00600df0 BW1M119 013c2440
MagicWood::~MagicWood() {}
