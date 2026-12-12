// Native implementation of the fire effect functions that upstream has not decompiled yet.
#include <Black/FireEffect.h>

#include <Black/Camera.h>
#include <Black/Game.h>
#include <Black/MapCoords.h>
#include <Black/Utils.h>

// The burn sounds that are audible at the moment, together with the distance of the farthest one from the camera.
struct BurnSoundEntry
{
	FireEffect* Fire;
	float       Distance;
};

struct TBurnSounds
{
	float           MaxDistance;
	BurnSoundEntry* Entries;
	int32_t         Count;

	// BW1W120 inlined BW1M119 01091530
	void FindMaxDist()
	{
		MaxDistance = 0.0f;
		for (int32_t index = 0; index < Count; index++)
		{
			if (!(Entries[index].Distance < MaxDistance))
			{
				MaxDistance = Entries[index].Distance;
			}
		}
	}
};

// BW1W120 00da09c8 BW1M119 inlined
static TBurnSounds BurnSounds;
// BW1W120 00da09e4 BW1M119 inlined
static uint8_t CurrentProcessSlot;

// BW1W120 00730760 BW1M119 01091670
void FireEffect::ProcessList()
{
	CurrentProcessSlot = 0;
	for (int32_t index = 0; index < BurnSounds.Count; index++)
	{
		BurnSoundEntry* entry = &BurnSounds.Entries[index];
		if (entry->Fire != NULL)
		{
			entry->Distance =
				GUtils::GetDistanceInMetres(entry->Fire->GetObjectA()->Pos, GGame::g_game->GetCamera()->Pos);
		}
	}
	BurnSounds.FindMaxDist();
	FOREACH_LH_LIST_HEAD_SAFE(FireEffect, fire, GGame::g_game->GameLists.FireEffects)
	{
		if (!(fire->GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && fire->ProcessSlot == CurrentProcessSlot)
		{
			fire->Process();
		}
	}
	for (int32_t index = 0; index < BurnSounds.Count; index++)
	{
		if (BurnSounds.Entries[index].Fire != NULL)
		{
			BurnSounds.Entries[index].Fire->PlayBurnSound();
		}
	}
}

// BW1W120 007305f0 BW1M119 011557e0
Object* FireEffect::GetObjectA()
{
	return BurningObject;
}

// BW1W120 00730850 BW1M119 inlined
void FireEffect::DebugDraw() {}
