#include "MagicHand.h"
#include "GameOSFile.h"
#include "Player.h"
#include "FireEffect.h"
#include "Game.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Object.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

uint32_t GMagicHand::GetSaveType()
{
	return GAME_THING_TYPE_GMAGIC_HAND_1;
}

char* GMagicHand::GetDebugText()
{
	return "MagicHand:";
}

GMagicHand::~GMagicHand() {}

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

// Draws whatever the hand holds, as long as it is still there to be drawn.
// BW1W120 005faf80 BW1M119 01019fb0
void GMagicHand::DrawContents() const
{
	Object* object = GetObjectFromHand();
	if (object != NULL && object->IsAvailable())
	{
		object->DrawInHand(GGame::g_game->MyInterface()->status);
	}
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

// BW1W120 005fb060 BW1M119 013b5280
Object* GMagicHand::RemoveFromHand(GInterfaceStatus* status)
{
	if (!HasObjectInHand)
	{
		return NULL;
	}
	HasObjectInHand = false;
	Object* object = ObjectInHand;
	object->Flags &= ~GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
	object->InterfaceSetOutMagicHand(status);
	if (object->fire_effect.Get() != NULL)
	{
		object->fire_effect->SetOutMagicHand();
	}
	return object;
}

// BW1W120 005fafc0 BW1M119 013b53f0
bool32_t GMagicHand::AddToHand(Object* object, GInterfaceStatus* status)
{
	if (HasObjectInHand)
	{
		return false;
	}
	ObjectInHand = object;
	HasObjectInHand = true;
	LHPoint& hand_pos = status->GetHandPos();
	object->Pos = MapCoords(hand_pos.x, hand_pos.z);
	object->Flags |= GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE;
	object->SetPlayer(status->GetPlayer());
	return true;
}

// BW1W120 005fb2c0 BW1M119 013b4d60
bool32_t GMagicHand::Save(GameOSFile& file)
{
	CleanUpForSerialisation();
	file.WriteIt(HasObjectInHand);
	file.WritePtrArray((GameThing**)&ObjectInHand, 1);
	return true;
}

// BW1W120 005fb320 BW1M119 013b4c90
bool32_t GMagicHand::Load(GameOSFile& file)
{
	file.ReadIt(HasObjectInHand);
	file.ReadPtrArray((GameThing**)&ObjectInHand);
	return true;
}

// BW1W120 005fb2a0 BW1M119 013b4e50
void GMagicHand::CleanUpForSerialisation()
{
	if (!HasObjectInHand)
	{
		ObjectInHand = NULL;
	}
}
