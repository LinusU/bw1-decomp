// Native, non-matching implementations of GMagicHand functions that upstream has not decompiled yet.
#include <Black/MagicHand.h>

#include <Black/FireEffect.h>
#include <Black/InterfaceStatus.h>
#include <Black/Object.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

// BW1W120 005faf00 BW1M119 013b5640
GMagicHand::GMagicHand()
{
	HasObjectInHand = false;
	ObjectInHand = NULL;
}

// BW1W120 005fb040 BW1M119 01077ae0
Object* GMagicHand::GetObjectFromHand() const
{
	return HasObjectInHand ? ObjectInHand : NULL;
}

// BW1W120 005fb0b0 BW1M119 013b5150
bool32_t GMagicHand::RemoveFromHand(Object* object, GInterfaceStatus* status)
{
	if (!HasObjectInHand || ObjectInHand != object)
	{
		return false;
	}
	HasObjectInHand = false;
	object->Flags &= ~GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
	object->InterfaceSetOutMagicHand(status);
	if (object->fire_effect.Get() != NULL)
	{
		object->fire_effect->SetOutMagicHand();
	}
	return true;
}

// BW1W120 005fb130 BW1M119 010963a0
bool32_t GMagicHand::Validate(GInterfaceStatus* status)
{
	if (HasObjectInHand && !ObjectInHand->IsInteractable())
	{
		RemoveFromHand(ObjectInHand, status);
		Validate(status);
		return true;
	}
	return false;
}

// BW1W120 005fb190 BW1M119 010835c0
bool32_t GMagicHand::Process(GInterfaceStatus* status)
{
	bool32_t removed = false;
	if (HasObjectInHand && ObjectInHand != NULL)
	{
		Object*  object = ObjectInHand;
		LHPoint& hand_pos = status->GetHandPos();
		object->Pos = MapCoords(hand_pos.x, hand_pos.z);
		object->Pos.altitude = hand_pos.y - LH3DIsland::GetAltitude(object->Pos);
		if (object->ProcessInHand() != 1 || object->IsAvailable() != 1)
		{
			removed |= Validate(status);
		}
	}
	return removed;
}
