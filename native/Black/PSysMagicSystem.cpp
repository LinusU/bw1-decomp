// Native implementation of the town centre particle system that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysInterface.h>
#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>
#include <Black/PSysProcessInfo.h>
#include <Black/TownCentre.h>

// BW1W120 0069bc10 BW1M119 0142fd70
void TownCentre::CreatePSys()
{
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
	psys = PSysInterface::Create(NULL, PARTICLE_TYPE_TOWN_BELIEF, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f),
	                             1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (psys != NULL)
	{
		psys->AddTarget(this);
	}
	ProcessPSys();
}

// BW1W120 0069bcc0 BW1M119 0102fe40
void TownCentre::ProcessPSys()
{
	if (psys != NULL)
	{
		PSysProcessInfo info;
		psys->Process(info);
	}
}

// BW1W120 0069cda0 BW1M119 0142f170
UR_VolFXOnObject::UR_VolFXOnObject(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	UsePlayerColor = false;
	SetAlphaFromStrength = false;
	MatInd = 2;
	AnimSpeedU = 0.25f;
	AnimSpeedV = 0.16f;
	ZoomProportionMin = 0.1f;
	ZoomProportionMax = 1.0f;
	TextFracU = 0.18f;
	TextFracV = 0.16f;
	Alpha = 207;
}

// BW1W120 0069c8b0 BW1M119 0142f8a0
UR_LightSheetOnObject::UR_LightSheetOnObject(PersistentOwner* owner) : AtomCreateRule(owner)
{
	RadiusFP = NULL;
	DefaultRadius = 20.0f;
	NumAtoms = 1;
}
