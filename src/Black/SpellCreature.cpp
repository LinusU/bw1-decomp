#include "GameTimeConstants.h"
#include "SpellCreature.h"

#include "ColourConstants.h" /* For White */
#include "Creature.h"
#include "Game.h"
#include "GameOSFile.h"
#include "HandStateGrain.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MagicCreatureSpellInfo.h"
#include "ControlHand.h"

#define SPELL_CREATURE_SEED_RELEASE_AGE        4.0f
#define SPELL_CREATURE_POUR_TIME               4.0f
#define SPELL_CREATURE_POUR_HEIGHT_FRACTION    0.4f
#define SPELL_CREATURE_POUR_ANGLE              1.0f
#define SPELL_CREATURE_ACTIVITY_VALUE          0xff
#define SPELL_CREATURE_SEED_RELEASE_HAND_STATE 0x16

SpellCreature::SpellCreature() : CreatureCastOn(NULL)
{
	ClearPourStarted();
}

uint32_t SpellCreature::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_CREATURE;
}

char* SpellCreature::GetDebugText()
{
	return "SpellCreature:";
}

// BW1W120 00722270 BW1M119 01521f80
SpellCreature::SpellCreature(MAGIC_TYPE type, GameThing* caster) : Spell(type, caster), CreatureCastOn(NULL)
{
	ClearPourStarted();
}


Creature* SpellCreature::GetCreatureCastOn()
{
	return CreatureCastOn;
}

// BW1W120 007222d0 BW1M119 01521d90
int SpellCreature::InitWithObject(GameThing* spell_creator, Object* object, SpellCastData* data,
                                  const PSysProcessInfo& info)
{
	CreatureCastOn = dynamic_cast<Creature*>(object);
	int result = Spell::InitWithObject(spell_creator, object, data, info);
	if (result == 1 && CreatureCastOn != NULL)
	{
		const GMagicCreatureSpellInfo* spellInfo = static_cast<const GMagicCreatureSpellInfo*>(GetMagicInfo());
		if (TimeRemaining > 0.0f)
		{
			TimeRemaining = TimeRemaining * GetTribalPower();
		}
		CreatureCastOn->TryReceiveSpell(spellInfo->SpellType, this, TimeRemaining);
		TimeRemaining = -1.0f;
		return 1;
	}
	return 0;
}

// BW1W120 00722380 BW1M119 01521c60
uint32_t SpellCreature::Process()
{
	uint32_t result = Spell::Process();
	if (CreatureCastOn != NULL)
	{
		if (CreatureCastOn->IsAvailable() != 1)
		{
			CreatureCastOn = NULL;
			CloseDown();
		}
		if (CreatureCastOn != NULL && ClosedDown == 0)
		{
			Spell::MiniMapActivitySet(CreatureCastOn->Pos, SPELL_CREATURE_ACTIVITY_VALUE);
		}
	}
	StartPourIfCastFromHand();
	return result;
}

// The creature being cast on is held in the hand while the spell seed is still there, so it pours out of the hand.
// BW1W120 00722400 BW1M119 01521cb0
void SpellCreature::StartPourIfCastFromHand()
{
	if (PourStarted || CreatureCastOn == NULL || SpellSeedLink == NULL || NetUnsafeIsMyInterfaceCasting() != 1)
	{
		return;
	}
	CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
	if (hand->HeldObject != (Object*)SpellSeedLink)
	{
		return;
	}
	PourStarted = 1;
	HandStateGrain::StartTimedPour(CreatureCastOn, SPELL_CREATURE_POUR_TIME,
	                               CreatureCastOn->GetHeight() * SPELL_CREATURE_POUR_HEIGHT_FRACTION,
	                               SPELL_CREATURE_POUR_ANGLE, POUR_TYPE_ONCE);
}

// BW1W120 00722490 BW1M119 01521a70
uint32_t SpellCreature::ProcessSpellSeed()
{
	if (SpellSeedLink != NULL && Age > SPELL_CREATURE_SEED_RELEASE_AGE)
	{
		GInterfaceStatus* status = GetInterfaceStatus();
		GInterface*       iface = status->GetInterface();
		SpellSeed*        seed = status->GetSpellSeedInMagicHand();
		if (seed == SpellSeedLink)
		{
			iface->ApplyChangesToHand((GAME_RETURNS)SPELL_CREATURE_SEED_RELEASE_HAND_STATE, (Object*)seed, NULL);
		}
	}
	Spell::ProcessSpellSeed();
	return 0;
}


void SpellCreature::CloseDown()
{
	Spell::CoreCloseDown();
}

// BW1W120 00722520 BW1M119 01521870
bool32_t SpellCreature::Load(GameOSFile& file)
{
	if (!Spell::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&CreatureCastOn);
	file.ReadSafe(PourStarted);
	return true;
}

// BW1W120 00722590 BW1M119 01521780
bool32_t SpellCreature::Save(GameOSFile& file)
{
	if (!Spell::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)CreatureCastOn);
	file.WriteSafe(PourStarted);
	return true;
}
