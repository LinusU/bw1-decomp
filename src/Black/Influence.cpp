#include "GameTimeConstants.h"
#include "Influence.h"
#include "InfluenceInfo.h"
#include <Black/CameraExclusion.h>
#include <Black/Citadel.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/InterfaceStatus.h>
#include <Black/Utils.h>
#include <Black/VirtualInfluence.h>

// Share of the full strength an influence ring has at the far edge of its falloff.
static const double OUTER_FALLOFF_STRENGTH = 0.2;

// Distance in metres of a map unit.
static const float MAP_UNITS_TO_METRES = 10.0f / 65536.0f;

SCRIPT_OBJECT_TYPE InfluenceRing::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_INFLUENCE_RING;
}

// BW1W120 00d17cc0
GInfluenceInfo GInfluenceInfo::Info;

GBaseInfo* GInfluenceInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}

// BW1W120 005cd150 BW1M119 011071f0
GInfluenceInfo::~GInfluenceInfo() {}

// BW1W120 005cd170 BW1M119 010386b0
float Influence::CalculatePlayerInfluence(const MapCoords& coords, GPlayer* player, int unused, INFL_CALC_TYPE type,
                                          bool32_t include_allies)
{
	if (player == NULL)
	{
		return 0.0f;
	}
	if (GGame::g_game->Gathering || player->InfiniteInfluence)
	{
		return 1.0f;
	}
	for (GInterfaceStatus* status = player->GetNextInterfaceStatus(NULL); status != NULL;
	     status = player->GetNextInterfaceStatus(status))
	{
		float virtual_influence = status->influence->GetInterfaceStatusInfluence(coords, type);
		if (virtual_influence != 0.0f)
		{
			return virtual_influence;
		}
	}
	float influence = CalculatePlayerRawInfluence(coords, player, unused);
	if (include_allies && influence <= 0.0f)
	{
		return CalculateAlliedInfluence(coords, player);
	}
	return influence;
}

// BW1W120 005cd230 BW1M119 010461a0
float Influence::CalculatePlayerRawInfluence(const MapCoords& coords, GPlayer* player, int unused)
{
	if (player == NULL)
	{
		return 1.0f;
	}
	if (GGame::g_game->IsMultiplayerGame() && player->GetCitadel() == NULL)
	{
		return 0.0f;
	}
	if (GGame::g_game->Gathering || player->InfiniteInfluence)
	{
		return 1.0f;
	}

	float influence = 0.0f;
	if (player->GetCitadel() != NULL)
	{
		influence = player->GetCitadel()->CalculateInfluence(coords, unused);
	}
	for (Town* town = player->GetNextTown(NULL); town != NULL; town = player->GetNextTown(town))
	{
		influence += town->CalculateInfluence(coords, unused);
	}

	LHPoint position(coords.x * MAP_UNITS_TO_METRES, LH3DIsland::GetAltitude(coords) + coords.altitude,
	                 coords.z * MAP_UNITS_TO_METRES);
	if (!CameraExclusion::InsideInclusion(position, LHPoint(1.0f, 0.0f, 0.0f), NULL, NULL))
	{
		return 0.0f;
	}

	InfluenceRing* next;
	for (InfluenceRing* ring = GGame::g_game->GameLists.InfluenceRingList.Get(); ring != NULL; ring = next)
	{
		next = ring->next.Get();
		Base* attached = ring->GetAttachedBase();
		if (attached != NULL &&
		    (static_cast<GameThingWithPos*>(attached)->Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			continue;
		}
		if (ring->field_0x3c)
		{
			if (ring->GetPlayer() == player && ring->IsInInfluence(coords))
			{
				return 0.0f;
			}
		}
		else
		{
			influence += ring->CalculateInfluence(coords, player, unused);
		}
	}
	return min(max(influence, -1.0f), 1.0f);
}

// BW1W120 005cd400 BW1M119 inlined
float Influence::CalculateAlliedInfluence(const MapCoords& coords, GPlayer* player)
{
	for (GPlayer* ally = player->GetNextAllyPlayer(NULL); ally != NULL; ally = player->GetNextAllyPlayer(ally))
	{
		if (player->CanAllyUseInfluence(ally))
		{
			float influence = CalculatePlayerRawInfluence(coords, ally, 0);
			if (influence > 0.0f)
			{
				return influence;
			}
		}
	}
	return 0.0f;
}

// BW1W120 005cd460 BW1M119 01069830
bool32_t Influence::IsInPlayerRawInfluence(const MapCoords& coords, GPlayer* player)
{
	return CalculatePlayerRawInfluence(coords, player, 0) > 0.0f;
}

// BW1W120 005cd490 BW1M119 010466f0
bool32_t Influence::IsInAntiInfluence(const MapCoords& coords, GPlayer* player)
{
	InfluenceRing* next;
	for (InfluenceRing* ring = GGame::g_game->GameLists.InfluenceRingList.Get(); ring != NULL; ring = next)
	{
		next = ring->next.Get();
		if (ring->GetPlayer() == player && ring->field_0x3c && ring->IsInInfluence(coords))
		{
			return true;
		}
	}
	return false;
}

// BW1W120 005cd560 BW1M119 01043990
float Influence::CalculateInfluenceOnRange(float distance, float radius, int)
{
	float core_radius = GInfluenceInfo::Info.CoreRadiusFraction * radius;
	if (distance <= core_radius)
	{
		return 1.0f;
	}
	float falloff_radius =
		(GInfluenceInfo::Info.FalloffRadiusFraction + GInfluenceInfo::Info.CoreRadiusFraction) * radius;
	if (distance <= falloff_radius)
	{
		float into_falloff = (distance - core_radius) / (falloff_radius - core_radius);
		return (1.0f - into_falloff) * (1.0f - GInfluenceInfo::Info.FalloffStrengthLoss);
	}
	if (distance < radius)
	{
		float beyond_falloff = (distance - falloff_radius) / (radius - falloff_radius);
		return (float)((1.0f - beyond_falloff) * OUTER_FALLOFF_STRENGTH);
	}
	return 0.0f;
}

// BW1W120 005cd630 BW1M119 010674f0
GPlayer* Influence::CalculateMostInfluentialPlayer(const MapCoords& coords, float* influence)
{
	float    best_influence = 0.0f;
	GPlayer* best_player = GGame::g_game->GetNeutralPlayer();
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		float player_influence = CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true);
		if (player_influence > best_influence)
		{
			best_influence = player_influence;
			best_player = player;
		}
	}
	if (influence != NULL)
	{
		*influence = best_influence;
	}
	return best_player;
}

// BW1W120 005cd760 BW1M119 011061e0
InfluenceRing::InfluenceRing(const MapCoords& coords, GPlayer* ring_player, float radius, int anti)
{
	Pos = coords;
	player = ring_player;
	Influence = radius;
	field_0x3c = anti;
	GGame::g_game->GameLists.InfluenceRingList.AddToFirst(this);
}

// BW1W120 005cd800 BW1M119 01105fd0
InfluenceRing::InfluenceRing(GameThingWithPos* thing, GPlayer* ring_player, float radius, int anti)
{
	info.Set(thing);
	Pos = thing->Pos;
	player = ring_player;
	Influence = radius;
	field_0x3c = anti;
	GGame::g_game->GameLists.InfluenceRingList.AddToFirst(this);
}

// BW1W120 005cd8a0 BW1M119 01105da0
void InfluenceRing::ToBeDeleted(int delete_now)
{
	LHListHead<InfluenceRing>& list = GGame::g_game->GameLists.InfluenceRingList;
	if (list.head == this)
	{
		list.head = next.Get();
		list.count--;
		next.Set(NULL);
	}
	else
	{
		for (InfluenceRing* ring = list.head; ring != NULL; ring = ring->next.Get())
		{
			if (ring->next.Get() == this)
			{
				ring->next.Set(next.Get());
				list.count--;
				next.Set(NULL);
				break;
			}
		}
	}
	GameThingWithPos::ToBeDeleted(delete_now);
}

// BW1W120 005cd900 BW1M119 01046830
float InfluenceRing::CalculateInfluence(const MapCoords& coords, GPlayer* player, int unused)
{
	if (GetPlayer() != player || field_0x3c)
	{
		return 0.0f;
	}
	float distance = GUtils::GetDistanceInMetres(Pos, coords);
	return ::Influence::CalculateInfluenceOnRange(distance, Influence, unused);
}

// BW1W120 005cd990 BW1M119 01105bb0
InfluenceRing* InfluenceRing::Create(GameThingWithPos* thing, GPlayer* player, float radius, int anti)
{
	return NEW(0x190) InfluenceRing(thing, player, radius, anti);
}

// BW1W120 005cd9d0 BW1M119 01105ad0
InfluenceRing* InfluenceRing::Create(const MapCoords& coords, GPlayer* player, float radius, int anti)
{
	return NEW(0x19a) InfluenceRing(coords, player, radius, anti);
}

// BW1W120 005cda60 BW1M119 01035970
bool32_t InfluenceRing::IsInInfluence(const MapCoords& coords) const
{
	return GUtils::GetDistanceInMetres(Pos, coords) <= Influence;
}

// BW1W120 005cdb90 BW1M119 0105c050
void InfluenceRing::ProcessRings()
{
	InfluenceRing* next;
	for (InfluenceRing* ring = GGame::g_game->GameLists.InfluenceRingList.Get(); ring != NULL; ring = next)
	{
		next = ring->next.Get();
		ring->Process();
	}
}

// BW1W120 005cdbd0 BW1M119 inlined
Base* InfluenceRing::GetAttachedBase()
{
	if (info.IsClear() || !info.IsValid())
	{
		return NULL;
	}
	return info.GetBase();
}

// BW1W120 005cdc00 BW1M119 010442b0
void InfluenceRing::Process()
{
	if (!info.IsClear())
	{
		return;
	}
	if (info.IsValid())
	{
		Pos = static_cast<GameThingWithPos*>(info.GetBase())->Pos;
	}
	else
	{
		ToBeDeleted(false);
	}
}

// BW1W120 005cdc60 BW1M119 01105280
bool32_t InfluenceRing::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WritePtr(dynamic_cast<GameThingWithPos*>(info.GetBase()));
	file.WritePtr((GameThing*)player.Get());
	file.WriteIt(Influence);
	file.WriteIt(field_0x3c);
	return true;
}

// BW1W120 005cdd40 BW1M119 01105130
bool32_t InfluenceRing::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	GameThing* attached;
	file.ReadPtr(&attached);
	info.Set(attached);
	file.ReadPtr((GameThing**)&player);
	file.ReadIt(Influence);
	file.ReadIt(field_0x3c);
	return true;
}
