#include "PSysAtomCore.h"
#include "PSysBaseModifiers.h"
#include "PSysManager.h"
#include "PSysRules.h"

void UR_FollowLocalHand::ModifyAtomCore(AtomCore* core) const
{
	LHPoint handPos;
	core->Collection->Manager->GetCurrentGesturePosn(&handPos);
	core->GlobalToLocal(&handPos);
	core->Velocity = (handPos - core->LocalPos) * PSysManager::OneOverTimeStep;
	core->LocalPos = handPos;
}

void RenderHandScaleFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * ScaleBy;
}

void RenderHandScaleTimesStrengthFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * manager->ProcessInfo.Strength * ScaleBy;
}
