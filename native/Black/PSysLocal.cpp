// Native implementations of the particle modifiers that follow the player's hand.
#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/GJBaseUtils.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysBaseModifiers.h>
#include <Black/PSysManager.h>
#include <Black/PSysModifiers.h>
#include <Black/PSysRules.h>

// BW1W120 0069a6a0 BW1M119 0142e000
void UR_FollowLocalHand::ModifyAtomCore(AtomCore* core) const
{
	LHPoint handPos;
	core->Collection->Manager->GetCurrentGesturePosn(&handPos);
	core->GlobalToLocal(&handPos);
	core->Velocity = (handPos - core->LocalPos) * PSysManager::OneOverTimeStep;
	core->LocalPos = handPos;
}

// BW1W120 0069a750 BW1M119 0142df90
void RenderHandScaleFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * ScaleBy;
}

// BW1W120 0069a770 BW1M119 0142df10
void RenderHandScaleTimesStrengthFloatProvider::UpdateParams(const PSysManager* manager)
{
	Value = manager->Magnitude * manager->ProcessInfo.Strength * ScaleBy;
}

// BW1W120 0069a790 BW1M119 0142dcc0
void UR_OrientSpriteWithVelocity::ModifyAtomCore(AtomCore* core) const
{
	AtomData* data;
	core->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Velocity.Init(core->Velocity, SmoothFactor);
	}
	data->Velocity.Update(PSysManager::TimeStep, core->Velocity);

	LHPoint smoothed = data->Velocity.Value;
	LHPoint heading(-smoothed.x, -smoothed.y + ProportionDefault, -smoothed.z);
	LH3DTech::g_world_to_camera.TransformVector(heading);
	core->SetAngleY(atan2(-heading.y, heading.x) + HALF_PI_F);
}
