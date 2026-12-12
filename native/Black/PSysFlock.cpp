// Native implementations of the particle rules that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 00683470 BW1M119 0140a370
UR_Flocking::UR_Flocking(PersistentOwner* owner) : UpdateRule(owner)
{
	F_InvertAccnIdealVel = false;
	K_Damping = 0.0f;
	K_FlockDamping = 0.0f;
	K_NeighbourAccn = 0.0f;
	K_IdealVel = 0.0f;
	AccnType = 0;
	F_InvertAccn = false;
	NeighbourAccnInvert = false;
	LocalScaleFP = NULL;
	IdealVelAccnType = 1;
	K_VelocityMatching = 1.0f;
	K_CentralAttraction = 1.0f;
	K_NeighbourAvoidance = 1.0f;
	NeighbourAccnType = 2;
	F_MaxAccn = 10.0f;
	F_MaxVel = 100.0f;
	GravityForBanking = 10.0f;
	ReducePitchBy = 1.0f;
	ScaleModifier = 1.0f;
	SpriteRotation = true;
}
