#include "GameTimeConstants.h"
#include "MapShieldInfo.h"
#include "SpellShield.h"

#include "ColourConstants.h" /* For White */
#include "Creature.h"
#include "Game.h"
#include "GameOSFile.h"
#include "Influence.h"
#include "MagicInfo.h"
#include "MagicShield.h"
#include "MagicShieldInfo.h"
#include "MagicStormAndTornadoInfo.h"
#include "MapShield.h"
#include "PhysicalShield.h"
#include "PhysicsConstantsType.h" /* For PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD */
#include "Player.h"
#include "Reaction.h"
#include "SpellStormAndTornado.h"
#include "Town.h"
#include "Utils.h"

#define SPELL_SHIELD_REACTION_RADIUS_EXTRA      30.0f
#define SPELL_SHIELD_NEAREST_TOWN_DISTANCE      500.0f
#define SPELL_SHIELD_DESTROYED_IMPRESSIVE_SCALE 4.0f

GMapShieldInfo GMapShieldInfo::Infos[MAP_SHIELD_INFO_LAST];

LHListHead<SpellShield> SpellShield::Shields;

// BW1W120 00da07f8
LHListHead<SpellStormAndTornado> SpellStormAndTornado::Storms;

uint32_t MagicShield::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_SHIELD;
}

uint32_t PhysicalShield::GetSaveType()
{
	return GAME_THING_TYPE_PHYSICAL_SHIELD;
}

bool PhysicalShield::GetAlwaysRemainsInPhysicsInternalSystem()
{
	return true;
}

SpellShield* SpellShield::IsSpellShield()
{
	return this;
}

float SpellShield::GetRadius()
{
	return Get2DRadius();
}

float SpellShield::Get2DRadius()
{
	return GetSpellMagnitude();
}

char* SpellShield::GetDebugText()
{
	return "SpellShield:";
}

void SpellShield::CloseDown()
{
	SpellWithObjects::CloseDown();
}

MapShield::MapShield() : spell(NULL), SpellInfo(NULL)
{
	SetToZero();
}

void MapShield::SetToZero()
{
	spell = NULL;
	SpellInfo = NULL;
}

MagicShield::MagicShield() {}

PhysicalShield::PhysicalShield()
{
	SetToZero();
}

bool32_t MapShield::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

bool32_t MapShield::HandShouldFeelWithMeshIntersect()
{
	return false;
}

uint32_t MapShield::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

uint32_t MapShield::GetSaveType()
{
	return GAME_THING_TYPE_NONE;
}

float MapShield::GetTopPos()
{
	return 0.0f;
}

bool MapShield::ShouldPhysicsRaiseObjectUntilNotIntersectingThis(Object* object)
{
	return false;
}

bool32_t MapShield::CanBecomeAPhysicsObject()
{
	return false;
}

char* MapShield::GetDebugText()
{
	return "MapShield";
}

bool32_t MagicShield::Load(GameOSFile& file)
{
	return MapShield::Load(file) != false;
}

bool32_t MagicShield::Save(GameOSFile& file)
{
	return MapShield::Save(file) != false;
}

LH3DObject::ObjectType MagicShield::Get3DType()
{
	return Object::Get3DType();
}

void MagicShield::ProcessShield() {}

void MagicShield::DrawShield() {}

bool32_t MagicShield::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

bool MagicShield::InteractsWithPhysicsObjects()
{
	return false;
}

char* MagicShield::GetDebugText()
{
	return "MagicShield:";
}

LH3DObject::ObjectType PhysicalShield::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

float PhysicalShield::ApplyEffect(EffectValues& values, int param_2)
{
	return Object::ApplyEffect(values, param_2);
}

uint32_t PhysicalShield::DestroyedByEffect(GPlayer* player, float damage)
{
	return Object::DestroyedByEffect(player, damage);
}

void PhysicalShield::Draw() {}

bool PhysicalShield::InteractsWithPhysicsObjects()
{
	return true;
}

PHYSICS_CONSTANTS_TYPE PhysicalShield::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_SPELL_SHIELD;
}

char* PhysicalShield::GetDebugText()
{
	return "PhysicalShield:";
}

void MagicShield::Draw() {}

float SpellStormAndTornado::GetRadius()
{
	return Get2DRadius();
}

float SpellStormAndTornado::Get2DRadius()
{
	return GetSpellMagnitude();
}

char* SpellStormAndTornado::GetDebugText()
{
	return "SpellStormAndTornado:";
}

uint32_t SpellShield::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SHIELD;
}

SpellShield::~SpellShield() {}

SpellShield::SpellShield() : StruckReaction(NULL), ShieldReaction(NULL), NearestTown(NULL)
{
	Shields.AddToFirst(this);
}

SpellShield::SpellShield(MAGIC_TYPE type, GameThing* creator)
	: SpellWithObjects(type, creator), StruckReaction(NULL), ShieldReaction(NULL), NearestTown(NULL)
{
	Shields.AddToFirst(this);
}

void SpellShield::ToBeDeleted(int delete_now)
{
	Shields.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	ShieldReaction = NULL;
	SpellWithObjects::ToBeDeleted(delete_now);
	InfluenceRings.ToBeDeletedAll();
}

int SpellShield::InitWithPos(GameThing* spell_creator, const MapCoords& pos, SpellCastData* data,
                             const PSysProcessInfo& info)
{
	GMagicShieldInfo* shieldInfo = static_cast<GMagicShieldInfo*>(GetMagicInfo());
	float             radius = data->Radius;
	if (shieldInfo->MaxRadius <= radius)
	{
		radius = shieldInfo->MaxRadius;
	}
	if (shieldInfo->MinRadius >= radius)
	{
		radius = shieldInfo->MinRadius;
	}
	data->Radius = radius;

	int result = Spell::InitWithPos(spell_creator, pos, data, info);
	ShieldReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD, GetPlayer(), false);
	ShieldReaction->Radius = radius + SPELL_SHIELD_REACTION_RADIUS_EXTRA;
	radius = GetSpellMagnitude();
	NearestTown = pos.GetNearestTown(SPELL_SHIELD_NEAREST_TOWN_DISTANCE);

	for (GPlayer* player = GGame::g_game->GetNextActivePlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextActivePlayer(player))
	{
		if (player != GetPlayer())
		{
			InfluenceRing* ring = InfluenceRing::Create(pos, player, radius, true);
			if (ring != NULL)
			{
				InfluenceRings.Add(ring);
			}
		}
	}

	MapShield* shield = MapShield::Create(pos, this, radius);
	if (shield != NULL)
	{
		Objects.Add(shield);
	}
	return result;
}

uint32_t SpellShield::Process()
{
	if (StruckReaction != NULL && StruckReaction->IsAvailable() != true)
	{
		StruckReaction = NULL;
	}
	return SpellWithObjects::Process();
}

void SpellShield::UpdateStruckReaction()
{
	if (StruckReaction == NULL)
	{
		StruckReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_STRUCK, GetPlayer(), false);
		return;
	}
	StruckReaction->GameTurnStarted = GGame::g_game->data.GameTurn;
}

void SpellShield::SetUpDestroyedReaction()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_SHIELD);
	ShieldReaction = NULL;
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_DESTROYED, GetPlayer(), false);
}

float SpellShield::CalculateCostToMaintain()
{
	GMagicShieldInfo* shieldInfo = static_cast<GMagicShieldInfo*>(GetMagicInfo());
	float             ratio = GetSpellMagnitude() / shieldInfo->CostRadius;
	return Spell::CalculateCostToMaintain() * (ratio * ratio);
}

GMagicInfo* SpellShield::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

bool SpellShield::IsThingShieldedFromReactionInitiator(GameThingWithPos* thing, GameThingWithPos* initiator)
{
	for (MapShield* shield = GGame::g_game->GameLists.MapShields.head; shield != NULL; shield = shield->next)
	{
		float distance = GUtils::GetDistanceInMetres(shield->Pos, thing->Pos);
		if (distance < shield->GetRadius() && !shield->IsPointDefinietlyWithinShieldVolume(initiator->Pos))
		{
			return true;
		}
	}
	return false;
}

Spell* SpellShield::IsPointInAShield(const MapCoords& pos, SHIELD_TYPE type)
{
	for (SpellShield* shield = Shields.head; shield != NULL; shield = shield->next)
	{
		if (shield->IsAvailable() != true)
		{
			continue;
		}
		int shieldType = 0;
		if (shield->magic_type == MAGIC_TYPE_SHIELD)
		{
			shieldType = SHIELD_TYPE_MAGIC;
		}
		else if (shield->magic_type == MAGIC_TYPE_PHYSICAL_SHIELD)
		{
			shieldType = SHIELD_TYPE_PHYSICAL;
		}
		if ((shieldType | type) == 0)
		{
			continue;
		}
		if (shield->GetRadius() > GUtils::GetDistanceInMetres(shield->StartPos, pos))
		{
			return shield;
		}
	}
	return NULL;
}

float SpellShield::GetImpressiveValue(Living* living, Reaction* reaction)
{
	REACTION type = reaction->type;
	if (living->IsVillager(NULL) && living->GetTown() != NULL &&
	    living->GetTown()->LastAttackingPlayer == (GameThing*)GetPlayer() &&
	    (type == REACTION_REACT_TO_MAGIC_SHIELD || type == REACTION_REACT_TO_MAGIC_SHIELD_STRUCK))
	{
		return 0.0f;
	}
	float value = Spell::GetImpressiveValue(living, reaction);
	if (type == REACTION_REACT_TO_MAGIC_SHIELD_DESTROYED)
	{
		value *= SPELL_SHIELD_DESTROYED_IMPRESSIVE_SCALE;
	}
	return value;
}

bool32_t SpellShield::Load(GameOSFile& file)
{
	if (!SpellWithObjects::Load(file))
	{
		return false;
	}
	file.ReadSafe(InfluenceRings);
	file.ReadPtr((GameThing**)&StruckReaction);
	file.ReadPtr((GameThing**)&ShieldReaction);
	return true;
}

bool32_t SpellShield::Save(GameOSFile& file)
{
	if (!SpellWithObjects::Save(file))
	{
		return false;
	}
	file.WriteSafe(InfluenceRings);
	file.WritePtr((GameThing*)StruckReaction);
	file.WritePtr((GameThing*)ShieldReaction);
	return true;
}

bool32_t SpellShield::IsUnder(MapCoords& pos, float extra_distance)
{
	return GUtils::GetDistanceInMetres(pos, SpellCastPos) < GetRadius() - extra_distance;
}

GMapShieldInfo::~GMapShieldInfo() {}

void MapShield::DrawShields()
{
	for (MapShield* shield = GGame::g_game->GameLists.MapShields.head; shield != NULL; shield = shield->next)
	{
		if (shield->IsAvailable())
		{
			shield->DrawShield();
		}
	}
}

void MapShield::ProcessShields()
{
	for (MapShield* shield = GGame::g_game->GameLists.MapShields.head; shield != NULL;)
	{
		MapShield* following = shield->next;
		if (shield->IsAvailable())
		{
			shield->ProcessShield();
		}
		shield = following;
	}
}

void MapShield::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.MapShields.Remove(this);
	Object::ToBeDeleted(delete_now);
}

GPlayer* MapShield::GetPlayer()
{
	return spell != NULL ? spell->GetPlayer() : GameThing::GetPlayer();
}

bool32_t MapShield::CreatureMustAvoid(Creature* creature)
{
	return creature != NULL && !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) &&
	       creature->GetPlayer() != GetPlayer();
}

MESH_LIST MapShield::GetMesh() const
{
	return MSH_S_SHIELDMAGICLOWPOLY;
}

bool32_t MapShield::Load(GameOSFile& file)
{
	if (!SingleMapFixed::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&spell);
	file.ReadInfo((const GBaseInfo**)&SpellInfo);
	return true;
}

bool32_t MapShield::Save(GameOSFile& file)
{
	if (!SingleMapFixed::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)spell);
	file.WriteInfo((const GBaseInfo*)SpellInfo);
	return true;
}

uint32_t SpellStormAndTornado::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_STORM_AND_TORNADO;
}

SpellStormAndTornado::~SpellStormAndTornado() {}

SpellStormAndTornado::SpellStormAndTornado(MAGIC_TYPE type, GameThing* creator)
	: Spell(type, creator), Effect(NULL), PuttingOutFireReaction(NULL)
{
	Storms.AddToFirst(this);
}

void SpellStormAndTornado::ToBeDeleted(int delete_now)
{
	Storms.Remove(this);
	Spell::ToBeDeleted(false);
	if (Effect != NULL)
	{
		delete Effect;
		Effect = NULL;
	}
}

void SpellStormAndTornado::CreatePuttingOutFireReactionAtPosIfNecessary(MapCoords& pos)
{
	for (SpellStormAndTornado* storm = Storms.head; storm != NULL; storm = storm->next)
	{
		if (storm->PuttingOutFireReaction == NULL && storm->GetRadius() > pos.GetDistance(storm->Pos))
		{
			storm->PuttingOutFireReaction = Reaction::CreateReaction(
				storm, REACTION_REACT_TO_MAGIC_WATER_PUTTING_OUT_FIRE, storm->GetPlayer(), true);
			return;
		}
	}
}
