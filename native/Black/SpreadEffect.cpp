// Native implementation of the fire effect functions that upstream has not decompiled yet.
#include <Black/FireEffect.h>

#include <Black/Camera.h>
#include <Black/Game.h>
#include <Black/GameOSFile.h>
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
uint8_t FireEffect::CurrentProcessSlot;
// BW1W120 00da09e5 BW1M119 inlined
uint8_t FireEffect::NextProcessSlot;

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

// BW1W120 00730b00 BW1M119 01154180
bool32_t FireEffect::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Charing);
	file.WriteSafe(CurrentProcessSlot);
	file.WriteSafe(ProcessSlot);
	file.WriteSafe(NextProcessSlot);
	file.WriteIt(Temperature);
	file.WriteIt(PreviousTemperature);
	file.WritePtr(BurningObject);
	file.WritePtr(Source);
	file.WritePtr(Player);
	file.WritePtr(FireReaction);
	file.WriteSafe(Flags);
	file.WritePtr(NextCaused);
	file.WritePtr(FirstCaused);
	if (file.WriteSafe(Firemen))
	{
		file.WriteSafe(CurrentProcessSlot);
		file.WriteSafe(NextProcessSlot);
	}
	return true;
}

// BW1W120 00730df0 BW1M119 01153cc0
bool32_t FireEffect::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Charing);
	file.ReadSafe(CurrentProcessSlot);
	file.ReadSafe(ProcessSlot);
	file.ReadSafe(NextProcessSlot);
	file.ReadIt(Temperature);
	file.ReadIt(PreviousTemperature);
	file.ReadPtr((GameThing**)&BurningObject);
	file.ReadPtr((GameThing**)&Source);
	file.ReadPtr((GameThing**)&Player);
	file.ReadPtr((GameThing**)&FireReaction);
	file.ReadSafe(Flags);
	file.ReadPtr((GameThing**)&NextCaused);
	file.ReadPtr((GameThing**)&FirstCaused);
	if (file.ReadSafe(Firemen))
	{
		file.ReadSafe(CurrentProcessSlot);
		file.ReadSafe(NextProcessSlot);
	}
	return true;
}

// BW1W120 007310d0 BW1M119 01153c70
void FireEffect::ResolveLoad()
{
	CreateSprites();
}
