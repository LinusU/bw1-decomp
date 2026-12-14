// Native, non-matching implementations of the SpellStormAndTornado functions that upstream has not decompiled yet.
#include <Black/SpellStormAndTornado.h>

#include <Black/MagicStormAndTornadoInfo.h>
#include <Black/Reaction.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define SPELL_STORM_AND_TORNADO_ALLOCATION_LINE 0x17

LHListHead<SpellStormAndTornado> SpellStormAndTornado::Storms;

SpellStormAndTornado::SpellStormAndTornado() : Effect(NULL), PuttingOutFireReaction(NULL)
{
	Storms.AddToFirst(this);
}

// BW1W120 0072d9c0 BW1M119 01537210
SpellStormAndTornado::SpellStormAndTornado(MAGIC_TYPE type, GameThing* creator)
	: Spell(type, creator), Effect(NULL), PuttingOutFireReaction(NULL)
{
	Storms.AddToFirst(this);
}

// BW1W120 0072d990 BW1M119 01536890
SpellStormAndTornado::~SpellStormAndTornado() {}

// BW1W120 0072d970 BW1M119 01536a50
uint32_t SpellStormAndTornado::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_STORM_AND_TORNADO;
}

// BW1W120 0072da20 BW1M119 01537090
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

// Rain from a storm that reaches the burning object lets the people nearby see the fire being put out. Only the
// first storm that does is given a reaction.
// BW1W120 0072dcc0 BW1M119 01536ae0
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

// BW1W120 005fbab0 BW1M119 013b6a40
Spell* GMagicStormAndTornadoInfo::AllocSpell(GameThing* caster) const
{
	return NEW(SPELL_STORM_AND_TORNADO_ALLOCATION_LINE) SpellStormAndTornado(MagicType, caster);
}
