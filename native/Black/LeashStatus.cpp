// Native, non-matching implementations of GLeashStatus functions that upstream has not decompiled yet.
#include <Black/GameOSFile.h>
#include <Black/LeashStatus.h>

#include <Black/Creature.h>
#include <Black/Game.h>
#include <Black/Utils.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/Player.h>

#define LEASH_TREE_LENGTH_PER_HEIGHT      6.0f
#define LEASH_TREE_MAX_LENGTH             40.0f
#define LEASH_OBJECT_DISTANCE_SCALE       1.5f
#define LEASH_OBJECT_MIN_LENGTH           180.0f
#define LEASH_OBJECT_MAX_LENGTH           360.0f
#define LEASH_HALF                        0.5f
#define LEASH_FREE_HALF_LENGTH_BASE       22.0f
#define LEASH_FREE_HALF_LENGTH_PER_HEIGHT 0.7f
#define LEASH_FREE_LENGTH_BASE            32.0f
#define LEASH_FREE_LENGTH_PER_HEIGHT      3.0f

// BW1W120 005db940 BW1M119 01382a70
GLeashStatus::~GLeashStatus() {}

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

// BW1W120 005e7230 BW1M119 01382f70
bool32_t GLeashStatus::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Activated);
	file.WriteIt(LeashWorks);
	file.WriteIt(LeashType);
	file.WriteIt(player_number);
	file.WriteIt(AppliedForce);
	file.WritePtr((GameThing*)ObjectAttachedTo);
	file.WriteIt(HalfLeashLength);
	file.WriteIt(LeashLength);
	file.WritePtr((GameThing*)InterfaceStatus);
	file.WriteIt(field_0x34);
	return true;
}

// BW1W120 005e7430 BW1M119 01382c80
bool32_t GLeashStatus::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Activated);
	file.ReadIt(LeashWorks);
	file.ReadIt(LeashType);
	file.ReadIt(player_number);
	file.ReadIt(AppliedForce);
	file.ReadPtr((GameThing**)&ObjectAttachedTo);
	file.ReadIt(HalfLeashLength);
	file.ReadIt(LeashLength);
	file.ReadPtr((GameThing**)&InterfaceStatus);
	file.ReadIt(field_0x34);
	return true;
}

// BW1W120 005e7630 BW1M119 01382c20
GPlayer* GLeashStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(static_cast<uint32_t>(player_number));
}

// BW1W120 005e6980 BW1M119 01384380
void GLeashStatus::CalculateLeashLengthFromCreature(Creature* creature)
{
	if (ObjectAttachedTo != NULL)
	{
		UpdateLeashLengthWhenAttachedToObject(creature, ObjectAttachedTo);
		return;
	}
	float height = creature->GetCreature3D()->GetStandingHeight();
	HalfLeashLength = LEASH_FREE_HALF_LENGTH_PER_HEIGHT * height + LEASH_FREE_HALF_LENGTH_BASE;
	LeashLength = LEASH_FREE_LENGTH_PER_HEIGHT * height + LEASH_FREE_LENGTH_BASE;
}

// BW1W120 005e69e0 BW1M119 inlined
void GLeashStatus::UpdateLeashLengthWhenAttachedToObject(Creature* creature, GameThingWithPos* object)
{
	if (creature == NULL || object == NULL)
	{
		return;
	}
	if (object->IsTree())
	{
		LeashLength = creature->GetHeight() * LEASH_TREE_LENGTH_PER_HEIGHT;
		if (LeashLength > LEASH_TREE_MAX_LENGTH)
		{
			LeashLength = LEASH_TREE_MAX_LENGTH;
		}
		HalfLeashLength = LeashLength * LEASH_HALF;
		return;
	}
	LeashLength = GUtils::GetDistanceInMetres(creature->Pos, object->Pos) * LEASH_OBJECT_DISTANCE_SCALE;
	if (LeashLength < LEASH_OBJECT_MIN_LENGTH)
	{
		LeashLength = LEASH_OBJECT_MIN_LENGTH;
	}
	else if (LeashLength > LEASH_OBJECT_MAX_LENGTH)
	{
		LeashLength = LEASH_OBJECT_MAX_LENGTH;
	}
	HalfLeashLength = LeashLength * LEASH_HALF;
}
