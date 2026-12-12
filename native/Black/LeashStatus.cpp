// Native, non-matching implementations of GLeashStatus functions that upstream has not decompiled yet.
#include <Black/LeashStatus.h>

#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/Player.h>

// BW1W120 inlined BW1M119 inlined
GLeashStatus::GLeashStatus()
{
	SetToZero();
}

// BW1W120 005e6940 BW1M119 01384450
void GLeashStatus::SetToZero()
{
	Activated = false;
	LeashWorks = true;
	LeashType = (LEASH_TYPE)2;
	AppliedForce = 0;
	ObjectAttachedTo = NULL;
	HalfLeashLength = 0;
	LeashLength = 0;
	InterfaceStatus = NULL;
	field_0x34 = 0;
}

// BW1W120 005e6b90 BW1M119 01070940
void GLeashStatus::Validate()
{
	if (ObjectAttachedTo != NULL && !ObjectAttachedTo->IsAvailable())
	{
		ObjectAttachedTo = NULL;
		InterfaceStatus->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
	}
}

// BW1W120 005e7660 BW1M119 01382b40
void GLeashStatus::ResolveLoadForCreature()
{
	GPlayer* player = GetPlayer();
	if (player != NULL && player->GetCreature() != NULL)
	{
		SetOn(player->GetCreature(), Activated);
	}
}
