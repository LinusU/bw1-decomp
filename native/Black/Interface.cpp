// Native, non-matching implementations of GInterface functions that upstream has not decompiled yet.
#include <float.h>
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>

// BW1W120 005ce130 BW1M119 01363f90
GInterface::GInterface()
{
	Limits.Clear();
	memset(field_0x164, 0, sizeof(field_0x164));
	field_0x194 = 0;
	field_0x1a4 = 0;
	field_0x1a8 = 0;
	interface_collide.object = NULL;
	Collide.object = NULL;
	MessageBuffers.Messages = NULL;
	MessageBuffers.Capacity = 0;
	MessageBuffers.Count = 0;
	MessageBuffers.field_0x10 = 0;
	LastRClickedObject.UniqueId = 0;
	LastRClickedObject.AddressOffset = 0;
	LastRClickedPos.SetToZero();
	status = NEW(100) GInterfaceStatus();
	SetToZero();
}

// BW1W120 005ce4d0 BW1M119 01363950
void GInterface::SetToZero()
{
	flags.Flags = 0;
	flags.ClickFlags = 0;
	status->SetToZero(this);
	HandState.hand_state = HAND_STATE_NORMAL;
	interface_collide.pos.SetToZero();
	interface_collide.PosDistance = FLT_MAX;
	interface_collide.ClearObject();
	interface_collide.ClearBubble();
	interface_collide.ClearLeash();
	Collide.pos.SetToZero();
	Collide.PosDistance = FLT_MAX;
	Collide.ClearObject();
	Collide.ClearBubble();
	Collide.ClearLeash();
	flags.DoubleClicked = 0;
	Limits.Clear();
	memset(&field_0x37c, 0, 8 * sizeof(uint32_t));
	LastRClickedObject.AddressOffset = 0;
	LastRClickedObject.UniqueId = 0;
	LastRClickedPos.SetToZero();
	field_0x3e4 = 0;
	MessageBuffers.Count = 0;
	ActionState = INTERFACE_ACTION_STATE_NORMAL;
	InterfaceActionForceToNormal();
	field_0x4c = 0;
	field_0x364 = 0;
	field_0x360 = 0;
	field_0x36c = 0;
	field_0x371 = false;
	SelectingLeashType = false;
	field_0x378 = 0;
	Leash0x1a0 = NULL;
	Leash0x19c = NULL;
	Leash0x198 = NULL;
	liquid_particle_group = NULL;
	player = NULL;
	StopAllImmersion();
}
