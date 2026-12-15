#include "GameTimeConstants.h"
#include "Map.h"
#include "Game.h"
#include "Citadel.h"
#include "GameArea.h"
#include "Object.h"
#include "ObjectInfo.h"
#include "Player.h"
#include "Town.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHLib/ver5.0/LHCollide.h>

void MapCell::SetFirstObjectMobile(Object* object)
{
	FirstObjectMobile = object;
}

void MapCell::SetFirstObjectFixed(Object* object)
{
	FirstObjectFixed = object;
}

// BW1W120 00601080 BW1M119 015697d0
GMap::GMap()
{
	for (int z = 0; z < 0x200; z++)
	{
		for (int x = 0; x < 0x200; x++)
		{
			cells[z][x].FirstObjectMobile = NULL;
			cells[z][x].FirstObjectFixed = NULL;
		}
	}
	Areas.Clear();
	Dirty = 1;
}

// BW1W120 006010c0 BW1M119 01568da0
GMap::~GMap()
{
	// Delete the game areas, then everything still standing on the map.
	GameArea* area = Areas.head;
	while (area != NULL)
	{
		GameArea* next_area = area->next.Get();
		delete area;
		area = next_area;
	}
	Areas.Clear();

	for (int z = 0; z < 0x200; z++)
	{
		for (int x = 0; x < 0x200; x++)
		{
			MapCell& cell = cells[z][x];
			while (cell.FirstObjectMobile != NULL)
				cell.FirstObjectMobile->ToBeDeleted(false);
			while (cell.FirstObjectFixed != NULL)
				cell.FirstObjectFixed->ToBeDeleted(false);
		}
	}
}

// BW1W120 006013d0 BW1M119 01562a20
void GMap::Clean()
{
	for (uint32_t z = 0; z < CellExtentZx[0]; z++)
	{
		for (uint32_t x = 0; x < CellExtentZx[1]; x++)
			ToMap(x, z)->Clean();
	}
}

// BW1W120 006014c0 BW1M119 011c6cb0
bool32_t GMap::Init(unsigned long x_size, unsigned long z_size, unsigned long flags)
{
	CellExtentZx[0] = x_size;
	field_0x14[0] = x_size;
	field_0x40 = flags;
	BlockSize[0] = 0x2000;
	BlockSize[1] = 0x2000;
	BlockSize[2] = 0x2000;
	field_0x14[3] = 0x10000;
	field_0x14[2] = 0x10000;
	field_0x14[4] = 0x10000;
	CellExtentZx[1] = z_size;
	field_0x14[1] = z_size;
	BlocksPerCell = 8;
	field_0x38 = 0x10;
	return 1;
}

// BW1W120 00601770 BW1M119 0155b960
void GMap::Dump() {}

// BW1W120 00601380 BW1M119 0156aec0
void MapCell::Clean()
{
	SetFirstObjectFixed(NULL);
	SetFirstObjectMobile(NULL);
}

// Whether objects of this type live on the fixed list of their cell rather than the mobile one.
// BW1W120 00601510 BW1M119 0100cb60
bool32_t MapCell::DoesObjectTypeCountAsFixed(OBJECT_TYPE type)
{
	switch (type)
	{
	case OBJECT_TYPE_ABODE:
	case OBJECT_TYPE_FOREST_TREE:
	case OBJECT_TYPE_FIREWALL_SECTION:
	case OBJECT_TYPE_CITADEL:
	case OBJECT_TYPE_TERRAIN:
	case OBJECT_TYPE_WALL_SECTION:
	case OBJECT_TYPE_FAKE_WALL_SECTION:
	case OBJECT_TYPE_BOUNDRY:
	case OBJECT_TYPE_FIELD:
	case OBJECT_TYPE_FEATURE:
	case OBJECT_TYPE_POT:
	case OBJECT_TYPE_FOOTBALL:
	case OBJECT_TYPE_GROUND:
	case OBJECT_TYPE_PRAYER:
	case OBJECT_TYPE_SHOW_NEED:
	case OBJECT_TYPE_PFOOTBALL:
	case OBJECT_TYPE_MOBILE_STATIC:
	case OBJECT_TYPE_DUMMY:
	case OBJECT_TYPE_TOTEM_STATUE:
	case OBJECT_TYPE_BIG_FOREST:
	case OBJECT_TYPE_FISH_FARM:
	case OBJECT_TYPE_REWARD:
	case OBJECT_TYPE_SCRIPT_HIGHLIGHT:
	case OBJECT_TYPE_WATERFALL:
	case OBJECT_TYPE_HELP_ORB:
	case OBJECT_TYPE_LEASH_SELECTOR:
	case OBJECT_TYPE_ONE_OFF_SPELL:
	case OBJECT_TYPE_FURNITURE:
	case OBJECT_TYPE_FLOWERS:
	case OBJECT_TYPE_ARENA_SPELL_ICON:
	case OBJECT_TYPE_MAP_SHIELD:
		return 1;
	default:
		return 0;
	}
}

// Walks the fixed objects of the cell and then its mobile ones for OBJECT_TYPE_ANY, otherwise only the list the type
// lives on.
// BW1W120 006015e0 BW1M119 01014dc0
Object* MapCell::FindTypeOnMap(OBJECT_TYPE type, Object* object) const
{
	if (type == OBJECT_TYPE_ANY)
	{
		if (object == NULL)
		{
			return FirstObjectFixed != NULL ? FirstObjectFixed : FirstObjectMobile;
		}
		Object* next = object->GetMapChild(*this);
		if (next == NULL && DoesObjectTypeCountAsFixed(object->info->type))
		{
			return FirstObjectMobile;
		}
		return next;
	}
	Object* found;
	if (object == NULL)
	{
		found = DoesObjectTypeCountAsFixed(type) ? FirstObjectFixed : FirstObjectMobile;
	}
	else
	{
		found = object->GetMapChild(*this);
	}
	while (found != NULL && found->info->type != type)
	{
		found = found->GetMapChild(*this);
	}
	return found;
}

// BW1W120 00601b80 BW1M119 01056e70
uint32_t MapCell::GetX() const
{
	return (uint32_t)(this - &GGame::g_game->map.cells[0][0]) / GGame::g_game->map.CellExtentZx[0];
}

// BW1W120 00601ba0 BW1M119 01056fe0
uint32_t MapCell::GetZ() const
{
	return (uint32_t)(this - &GGame::g_game->map.cells[0][0]) % GGame::g_game->map.CellExtentZx[0];
}

// BW1W120 00601e00 BW1M119 0102d430
bool32_t MapCell::InBounds() const
{
	uint32_t z = GetZ();
	uint32_t x = GetX();
	return x < GGame::g_game->map.CellExtentZx[1] && z < GGame::g_game->map.CellExtentZx[0];
}

// BW1W120 00601ea0 BW1M119 01301820
bool32_t MapCell::IsFixed()
{
	return FirstObjectFixed != NULL && (FirstObjectFixed->Flags & GAME_THING_WITH_POS_FLAG_FIXED) != 0;
}

// BW1W120 00601bd0 BW1M119 010345f0
int MapCell::Collide()
{
	LandCell* land_cell = LH3DIsland::GetCell(GetX(), GetZ());
	bool32_t  is_water = land_cell == NULL || land_cell->IsWater();
	if (!InBounds())
	{
		return COLLIDE_TYPE_OFF_MAP;
	}
	int result = is_water ? COLLIDE_TYPE_WATER : COLLIDE_TYPE_LAND;
	for (Object* object = FirstObjectFixed; object != NULL; object = object->GetMapChild(*this))
	{
		if (object->info->type == OBJECT_TYPE_FOREST_TREE)
		{
			result |= COLLIDE_TYPE_TREE;
		}
		else if (object->info->type == OBJECT_TYPE_FIELD)
		{
			result |= COLLIDE_TYPE_FIELD;
		}
	}
	return result;
}

// BW1W120 00601bc0 BW1M119 0111edf0
int MapCell::Collide(COLLIDE_TYPE type)
{
	return Collide() & type;
}

// BW1W120 00601ce0 BW1M119 01028fe0
int MapCell::Collide(const MapCoords& coords)
{
	int result = Collide();
	if (result & COLLIDE_TYPE_FIXED)
	{
		result |= CollideWithFixe(coords);
	}
	return result;
}

// Radius of the probe used to test a position against the collide data of the fixed objects in a cell.
#define MAP_CELL_FIXED_COLLIDE_PROBE_RADIUS 0.5f

// BW1W120 00601d10 BW1M119 01506b50
uint32_t MapCell::CollideWithFixe(const MapCoords& coords)
{
	uint32_t        result = Collide();
	LHPoint         point(GUtils::ConvertWholeDistanceToMeters(coords.x), coords.altitude,
	                      GUtils::ConvertWholeDistanceToMeters(coords.z));
	NewCollide::Obj probe(MAP_CELL_FIXED_COLLIDE_PROBE_RADIUS, &point);
	for (Object* object = FirstObjectFixed; object != NULL; object = object->GetMapChild(*this))
	{
		NewCollide* collide = object->GetCollideData();
		if (collide != NULL && collide->obj->Collide(&probe))
		{
			return result | COLLIDE_TYPE_FIXED;
		}
	}
	return result;
}

// Feeds the influence last added to the 3D influence map back into every citadel and town, so that the control map is
// calculated from the same numbers.
// BW1W120 006016d0 BW1M119 0155b770
void GMap::UpdateControlMap()
{
	GPlayer* player = NULL;
	while ((player = GGame::g_game->GetNextPlayer(player)) != NULL)
	{
		Citadel* citadel = player->citadel.Get();
		if (citadel != NULL)
		{
			citadel->UpdateInfluence(citadel->LastAddedInfluence);
		}
		FOREACH_LH_LIST_HEAD(Town, town, player->towns)
		{
			town->UpdateInfluence(town->LastAddedInfluence);
		}
	}
	Dirty = true;
	GGame::g_game->GameFlags &= ~GAME_FLAG_NEEDS_CONTROL_MAP_UPDATE;
}

// BW1W120 00601820 BW1M119 01568560
void GMap::CalculateMapInfluence()
{
	Count0x200044 = 0;
	for (uint32_t row = 0; row < CellExtentZx[1]; row++)
	{
		CalculateMapInfluenceX();
	}
}

// BW1W120 00601850 BW1M119 01090d60
void GMap::CalculateMapInfluenceX()
{
	Count0x200044++;
	if (Count0x200044 >= CellExtentZx[0])
	{
		Count0x200044 = 0;
	}
}
