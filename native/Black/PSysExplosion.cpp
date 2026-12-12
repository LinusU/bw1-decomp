// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/GJBaseUtils.h>
#include <Black/PSysGlobal.h>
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

struct ExplodedObject
{
	uint8_t field_0x0[0x48];
};

// BW1W120 00d4e308
static GJVector<ExplodedObject> SecondaryExplosions;
// BW1W120 00d4e320
static GJVector<ExplodedObject> Explosions;

// BW1W120 006811d0 BW1M119 inlined
void PSysGlobal::ClearSecondaryExplosions()
{
	SecondaryExplosions.SetSize(0);
}

// BW1W120 00681200 BW1M119 inlined
void PSysGlobal::ClearExplosions()
{
	Explosions.SetSize(0);
}
