// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>
#include <chlasm/SoundAction.h>

// BW1W120 00677e70 BW1M119 013f4d50
UR_CreatureSpell::UR_CreatureSpell(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	SoundCreatureSpell.Action = SOUND_SPELL_CREATURE_WHISPS;
	SoundCreatureSpell.Looping = 1;
	SoundCreatureSpell.SoftRelease = 1;
}
