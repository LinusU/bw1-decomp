// Native, non-matching implementations of the SpellShield functions that upstream has not decompiled yet.
#include <Black/SpellShield.h>

#include <Black/Creature.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
#include <Black/GameThingWithPos.h>
#include <Black/Influence.h>
#include <Black/MagicInfo.h>
#include <Black/MagicShieldInfo.h>
#include <Black/MapShield.h>
#include <Black/Player.h>
#include <Black/Reaction.h>
#include <Black/Town.h>
#include <Black/Utils.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define SPELL_SHIELD_ALLOCATION_LINE            14
#define SPELL_SHIELD_REACTION_RADIUS_EXTRA      30.0f
#define SPELL_SHIELD_NEAREST_TOWN_DISTANCE      500.0f
#define SPELL_SHIELD_DESTROYED_IMPRESSIVE_SCALE 4.0f

LHListHead<SpellShield> SpellShield::Shields;

SpellShield::SpellShield() : StruckReaction(NULL), ShieldReaction(NULL), NearestTown(NULL)
{
	Shields.AddToFirst(this);
}

// BW1W120 0072b4b0 BW1M119 0153c500
SpellShield::SpellShield(MAGIC_TYPE type, GameThing* creator)
	: SpellWithObjects(type, creator), StruckReaction(NULL), ShieldReaction(NULL), NearestTown(NULL)
{
	Shields.AddToFirst(this);
}

// BW1W120 0072b480 BW1M119 0153cd30
SpellShield::~SpellShield() {}

// BW1W120 0072b460 BW1M119 0153ce20
uint32_t SpellShield::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SHIELD;
}

// BW1W120 0072b820 BW1M119 0153ba50
GMagicInfo* SpellShield::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

// The shield spell that has the point under it, if any. A physical shield counts as one for a magical request too.
// BW1W120 0072ba00 BW1M119 0153b560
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

// BW1W120 0072bd20 BW1M119 0153abb0
bool32_t SpellShield::IsUnder(MapCoords& pos, float extra_distance)
{
	return GUtils::GetDistanceInMetres(pos, SpellCastPos) < GetRadius() - extra_distance;
}

// BW1W120 0072b500 BW1M119 0153bfd0
void SpellShield::ToBeDeleted(int delete_now)
{
	Shields.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	ShieldReaction = NULL;
	SpellWithObjects::ToBeDeleted(delete_now);
	InfluenceRings.ToBeDeletedAll();
}

// The shield keeps the radius of the cast within what the spell allows, and keeps everyone else's influence out.
// BW1W120 0072b5f0 BW1M119 0153bd20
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

// BW1W120 0072b750 BW1M119 0153bc90
uint32_t SpellShield::Process()
{
	if (StruckReaction != NULL && StruckReaction->IsAvailable() != true)
	{
		StruckReaction = NULL;
	}
	return SpellWithObjects::Process();
}

// The people nearby notice the shield being struck, for as long as it keeps being struck.
// BW1W120 0072b780 BW1M119 0153bbe0
void SpellShield::UpdateStruckReaction()
{
	if (StruckReaction == NULL)
	{
		StruckReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_STRUCK, GetPlayer(), false);
		return;
	}
	StruckReaction->GameTurnStarted = GGame::g_game->data.GameTurn;
}

// BW1W120 0072b7c0 BW1M119 0153bb40
void SpellShield::SetUpDestroyedReaction()
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_MAGIC_SHIELD);
	ShieldReaction = NULL;
	Reaction::CreateReaction(this, REACTION_REACT_TO_MAGIC_SHIELD_DESTROYED, GetPlayer(), false);
}

// A bigger shield is dearer to keep up, by the square of how much bigger than the standard radius it is.
// BW1W120 0072b7f0 BW1M119 0153baa0
float SpellShield::CalculateCostToMaintain()
{
	GMagicShieldInfo* shieldInfo = static_cast<GMagicShieldInfo*>(GetMagicInfo());
	float             ratio = GetSpellMagnitude() / shieldInfo->CostRadius;
	return Spell::CalculateCostToMaintain() * (ratio * ratio);
}

// Villagers of a town that was attacked by the shield's caster are not impressed by the shield.
// BW1W120 0072ba80 BW1M119 0153b430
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

// BW1W120 0072bb40 BW1M119 0153af90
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

// BW1W120 0072bc40 BW1M119 0153ad10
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

// BW1W120 005fba70 BW1M119 013b6b20
Spell* GMagicShieldInfo::AllocSpell(GameThing* caster) const
{
	return NEW(SPELL_SHIELD_ALLOCATION_LINE) SpellShield(MagicType, caster);
}

// BW1W120 0072c0f0 BW1M119 0153a0c0
void MapShield::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.MapShields.Remove(this);
	Object::ToBeDeleted(delete_now);
}

// BW1W120 0072c150 BW1M119 0153a050
GPlayer* MapShield::GetPlayer()
{
	return spell != NULL ? spell->GetPlayer() : GameThing::GetPlayer();
}

// BW1W120 0072c1b0 BW1M119 01539f50
MESH_LIST MapShield::GetMesh() const
{
	return MSH_S_SHIELDMAGICLOWPOLY;
}

// Creatures steer clear of shields that belong to somebody else.
// BW1W120 0072c170 BW1M119 01539f90
bool32_t MapShield::CreatureMustAvoid(Creature* creature)
{
	return creature != NULL && !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) &&
	       creature->GetPlayer() != GetPlayer();
}

// BW1W120 0072b990 BW1M119 0100f6e0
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

// BW1W120 0072bf80 BW1M119 0108e9c0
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

// BW1W120 0072bf50 BW1M119 01017e70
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
