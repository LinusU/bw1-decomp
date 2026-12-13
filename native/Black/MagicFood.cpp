// Native implementation of the magic food pile and of the factory for magic resource piles, which upstream has not
// decompiled yet.
#include <Black/MagicFood.h>
#include <Black/MagicWood.h>

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/MapCoords.h>
#include <Black/PotInfo.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

static const float MAGIC_FOOD_SCALE = 0.4f;

// BW1W120 005fa950 BW1M119 013b4160
MagicFood::MagicFood() : Player(NULL) {}

// BW1W120 005fa9f0 BW1M119 013b4030
MagicFood::MagicFood(const MapCoords& coords, GPlayer* player, uint32_t resource, MultiMapFixed* parent,
                     bool32_t create_reaction)
	: PileFood(coords, &GPotInfo::GetInfo()[POT_INFO_MAGIC_FOOD], resource, parent, NULL, create_reaction, 0.0f, 1.0f),
	  Player(NULL)
{
	Player = player != NULL ? player : GGame::g_game->MyPlayer();
	SetScale(MAGIC_FOOD_SCALE);
}

// BW1W120 005fa9c0 BW1M119 013b3fa0
MagicFood::~MagicFood() {}

// BW1W120 005faab0 BW1M119 013b3ef0
void MagicFood::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	PileFood::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetCastDynamicShadow(false);
		Game3dObject->SetShadowOnTexture(false);
	}
}

// BW1W120 005fa8b0 BW1M119 013b41d0
Pot* MagicResource::Create(const MapCoords& coords, GPlayer* player, RESOURCE_TYPE type, unsigned long amount,
                           MultiMapFixed* parent)
{
	Pot* pot = NULL;
	if (type == RESOURCE_TYPE_FOOD)
	{
		pot = NEW(22) MagicFood(coords, player, amount, parent, true);
	}
	else if (type == RESOURCE_TYPE_WOOD)
	{
		pot = NEW(25) MagicWood(coords, player, amount, parent, true);
	}
	if (pot != NULL)
	{
		pot->CallVirtualFunctionsForCreation(coords);
	}
	return pot;
}
