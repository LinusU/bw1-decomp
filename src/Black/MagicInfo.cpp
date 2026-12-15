#include "MagicInfo.h"
#include "MagicEffectInfo.h"
#include "Player.h"
#include "SpellSeedInfo.h"
#include <string.h> /* For _stricmp */

GMagicInfo* GMagicInfo::Infos[MAGIC_TYPE_LAST];

bool32_t GMagicInfo::CanCast(const MapCoords& coords, GameThing* caster) const
{
	return true;
}

const GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo() const
{
	return NULL;
}

GMagicCreatureSpellInfo* GMagicInfo::AsMagicCreatureSpellInfo()
{
	return NULL;
}

// The tribal power a player needs before a spell counts as using it.
#define MAGIC_EFFECT_INFO_MIN_TRIBAL_POWER 1.5f
// Bounds of the multiplier applied to a spell by the casting player's tribal power.
#define MAGIC_EFFECT_INFO_NO_PLAYER_POWER 1.0f
#define MAGIC_EFFECT_INFO_MIN_POWER       0.5f
#define MAGIC_EFFECT_INFO_MAX_POWER       100.0f

// BW1W120 005fb6a0 BW1M119 013b5b30
float GMagicEffectInfo::GetTribalPower(GPlayer* player) const
{
	if (player == NULL)
	{
		return MAGIC_EFFECT_INFO_NO_PLAYER_POWER;
	}
	float power = 1.0f;
	for (int tribe = TRIBE_TYPE_FIRST; tribe < TRIBE_TYPE_LAST; tribe++)
	{
		if (UsesTribalPower[tribe] != 0)
		{
			power *= player->TribalPower[tribe];
		}
	}
	if (power < 0.0f)
	{
		return MAGIC_EFFECT_INFO_MIN_POWER;
	}
	if (power > MAGIC_EFFECT_INFO_MAX_POWER)
	{
		return MAGIC_EFFECT_INFO_MAX_POWER;
	}
	return power > MAGIC_EFFECT_INFO_MIN_POWER ? power : MAGIC_EFFECT_INFO_MIN_POWER;
}

// BW1W120 005fb710 BW1M119 013b5a30
TRIBE_TYPE GMagicEffectInfo::GetTribalPowerTribe(GPlayer* player) const
{
	if (player == NULL)
	{
		return TRIBE_TYPE_NONE;
	}
	for (int tribe = TRIBE_TYPE_FIRST; tribe < TRIBE_TYPE_LAST; tribe++)
	{
		if (UsesTribalPower[tribe] && player->TribalPower[tribe] > MAGIC_EFFECT_INFO_MIN_TRIBAL_POWER)
		{
			return (TRIBE_TYPE)tribe;
		}
	}
	return TRIBE_TYPE_NONE;
}

// BW1W120 005fb680 BW1M119 013b5c30
GMagicEffectInfo* GMagicInfo::GetMagicEffectInfo() const
{
	return &GMagicEffectInfo::Infos[MagicType];
}

// BW1W120 005fb810 BW1M119 013b5720
bool GMagicInfo::IsMaintainedSpell() const
{
	return MagicType == MAGIC_TYPE_FOREST || MagicType == MAGIC_TYPE_SHIELD || MagicType == MAGIC_TYPE_PHYSICAL_SHIELD;
}

// BW1W120 005fb3f0 BW1M119 013b62c0
const char* GMagicInfo::GetMagicInfoText() const
{
	return GetMagicEffectInfo()->name;
}

// BW1W120 005fb3b0 BW1M119 013b6320
MAGIC_TYPE GMagicInfo::GetInfoFromText(const char* text)
{
	for (int type = 0; type < MAGIC_TYPE_LAST; type++)
	{
		if (_stricmp(text, Infos[type]->GetMagicInfoText()) == 0)
		{
			return (MAGIC_TYPE)type;
		}
	}
	return MAGIC_TYPE_LAST;
}

// BW1W120 005fb400 BW1M119 013b6250
GSpellSeedInfo* GMagicInfo::GetSpellSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SpellSeedType];
}

#include <Black/Game.h>
#include <Black/Influence.h>
#include <Black/Spell.h>

// BW1W120 005fb830 BW1M119 013b56b0
float GMagicInfo::GetChantsRequiredToCreate() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

// BW1W120 005fb800 BW1M119 013b5790
float GMagicInfo::GetCreateCost() const
{
	return GetMagicEffectInfo()->CostToCreate;
}

// BW1W120 005fb7b0 BW1M119 013b58b0
float GMagicInfo::GetTimerWhenCreatureCasting() const
{
	return GetMagicEffectInfo()->TimerWhenCreatureCasting;
}

// BW1W120 005fb7e0 BW1M119 013b57f0
bool GMagicInfo::IsCreatureCastsFromAbove() const
{
	return CreatureCastsFromAbove == true;
}

// BW1W120 005fb430 BW1M119 013b6190
bool32_t GMagicInfo::CanCast(Object* object, GameThing* caster) const
{
	return CanCast(object->Pos, caster);
}

// BW1W120 005fb450 BW1M119 013b60c0
Spell* GMagicInfo::AllocSpell(GameThing* caster) const
{
	return NEW(59) Spell(MagicType, caster);
}

// BW1W120 005fb490 BW1M119 013b5f80
int GMagicInfo::Cast(const MapCoords& coords, GameThing* creator, SpellCastData* data, Spell** spell,
                     const PSysProcessInfo& info) const
{
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}
	Spell* newSpell = AllocSpell(creator);
	if (newSpell == NULL)
	{
		*spell = NULL;
		return false;
	}
	int result = newSpell->InitWithPos(creator, coords, data, info);
	if (result != true)
	{
		newSpell->ToBeDeleted(false);
		*spell = NULL;
		return result;
	}
	*spell = newSpell;
	return result;
}

// BW1W120 005fb520 BW1M119 013b5e00
int GMagicInfo::Cast(Object* object, GameThing* creator, SpellCastData* data, Spell** spell,
                     const PSysProcessInfo& info) const
{
	if (!GetSpellSeedInfo()->AppliesToObjects)
	{
		return Cast(object->Pos, creator, data, spell, info);
	}
	if (creator == NULL)
	{
		creator = GGame::g_game->GetNeutralPlayer();
	}
	int    result = false;
	Spell* newSpell = AllocSpell(creator);
	if (newSpell != NULL)
	{
		result = newSpell->InitWithObject(creator, object, data, info);
		if (result != true)
		{
			newSpell->ToBeDeleted(false);
			newSpell = NULL;
		}
	}
	*spell = newSpell;
	return result;
}

// BW1W120 005fb5d0 BW1M119 013b5ca0
bool32_t GMagicInfo::IsCastRuleOKAtPos(const MapCoords& coords, GPlayer* player) const
{
	if (!coords.InBounds())
	{
		return false;
	}
	switch (CastRule)
	{
	case CAST_RULE_ON_LAND:
		return coords.IsLand();
	case CAST_RULE_IN_INFLUENCE:
		return Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
	case CAST_RULE_ON_LAND_IN_INFLUENCE:
		return coords.IsLand() &&
		       Influence::CalculatePlayerInfluence(coords, player, 0, INFL_CALC_TYPE_DEFAULT, true) > 0.0f;
	default:
		return true;
	}
}

// BW1W120 005fb7a0 BW1M119 013b5920
float GMagicInfo::GetTimerWhenPlayerCasting() const
{
	return GetMagicEffectInfo()->TimerWhenPlayerCasting;
}
