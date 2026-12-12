// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 0067e090 BW1M119 01401d20
UR_Explosion::UR_Explosion(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	MaxObjectsToDelete = 20;
	MaxObjectsToExplode = 20;
	BeamDelay = 0.0f;
	InitialDelay = 3.5f;
	MaxDistance = 100.0f;
	BlastSpeed = 10.0f;
	SpreadSpeed = 10.0f;
	TimeToDoEventsFor = 5.0f;
	SmokeDelay = 3.0f;
}
