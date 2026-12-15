#include "GameTimeConstants.h"
#include "Audio.h"
#include "GameThingWithPos.h"
#include "Global.h"
#include "Landscape.h"
#include "Rand.h"
#include "SoundTag.h"
#include "Camera.h"
#include "Game.h"
#include "GameInfo.h"
#include "Utils.h"
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define SOUND_TAG_THING_ALLOCATION_LINE    194
#define SOUND_TAG_OFFSET_ALLOCATION_LINE   210
#define SOUND_TAG_POSITION_ALLOCATION_LINE 258

// Speed of sound in metres per second, used to hold back a sound until it could have reached the camera.
static const float SOUND_TAG_SPEED_OF_SOUND = 347.0f;

static const float SOUND_TAG_SECONDS_PER_MILLISECOND = 0.001f;

// BW1W120 0071ed60 BW1M119 inlined
static bool IsTagFor(const SoundTag* tag, GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type)
{
	return tag->AttachedThing == thing && tag->Sample == sample && tag->BankIndex == (uint32_t)bank_type;
}

// BW1W120 0071e300 BW1M119 0151c580
SoundTag::SoundTag(GameThingWithPos* thing, const LHPoint& offset, uint32_t sample, bool follow, uint32_t play_type,
                   uint32_t loop_count, int doppler, int positional, AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	GGame::g_game->GameLists.SoundTags.AddToFirst(this);
	LHPoint thing_pos(GUtils::ConvertWholeDistanceToMeters(thing->Pos.x),
	                  LH3DIsland::GetAltitude(thing->Pos) + thing->Pos.altitude,
	                  GUtils::ConvertWholeDistanceToMeters(thing->Pos.z));
	Set(thing, thing_pos, offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay, 0);
}

// BW1W120 0071e3c0 BW1M119 0151c1b0
SoundTag::~SoundTag()
{
	GGame::g_game->GameLists.SoundTags.Remove(this);
}

// BW1W120 0071e3e0 BW1M119 010a2060
SoundTag::SoundTag(const LHPoint& pos, uint32_t sample, bool follow, uint32_t play_type, uint32_t loop_count,
                   int doppler, int positional, AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	GGame::g_game->GameLists.SoundTags.AddToFirst(this);
	LHPoint no_offset(0.0f, 0.0f, 0.0f);
	Set(NULL, pos, no_offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay, 0);
}

// BW1W120 0071e4f0 BW1M119 010a21f0
void SoundTag::Set(GameThingWithPos* thing, const LHPoint& thing_pos, const LHPoint& offset, uint32_t sample,
                   bool follow, uint32_t play_type, uint32_t loop_count, int doppler, int positional,
                   uint32_t bank_index, int delay, int is_atmospheric)
{
	Active = true;
	AttachedThing = thing;
	ThingPos = thing_pos;
	Offset = offset;
	Sample = sample;
	PlayType = play_type;
	LoopCount = loop_count;
	Doppler = doppler;
	Positional = positional;
	BankIndex = bank_index;
	Follow = thing != NULL ? follow : false;
	IsAtmospheric = is_atmospheric;
	Delay = positional != 0 ? delay : 0;
	Age = 0;
}

// BW1W120 0071e5f0 BW1M119 01031110
void SoundTag::ProcessSoundTags()
{
	FOREACH_LH_LIST_HEAD_SAFE(SoundTag, tag, GGame::g_game->GameLists.SoundTags)
	{
		tag->Process();
	}
}


LH_AudioBank* SoundTag::GetBank() const
{
	if (IsAtmospheric)
	{
		return GGlobal::Global.audio->AtmosBanks[BankIndex];
	}
	return GGlobal::Global.audio->GetBank((AUDIO_SFX_BANK_TYPE)BankIndex);
}

// BW1W120 0071e640 BW1M119 0151c060
void SoundTag::SetActive(int active)
{
	if (Active == 1 && active == 0)
	{
		GGlobal::Global.audio->StopPlayingSoundEffect(Sample, (uint32_t)(uintptr_t)this,
		                                              (AUDIO_SFX_BANK_TYPE)BankIndex);
	}
	Active = active;
}

// BW1W120 0071e680 BW1M119 01031190
void SoundTag::Process()
{
	Age++;
	if (AttachedThing == NULL)
	{
		if (Delay != 0)
		{
			CheckDelay();
		}
		else if (!GGlobal::Global.audio->IsSamplePlaying(this, Sample, GetBank()))
		{
			Delete();
		}
		return;
	}
	if (!AttachedThing->IsFunctional())
	{
		ToBeDeleted(0);
		return;
	}
	if (Active == 0)
	{
		return;
	}
	LHPoint pos;
	if (AttachedThing->Get3DSoundPos(&pos) == 1)
	{
		GGlobal::Global.audio->PlaySoundEffect(this, pos, Offset, Sample, Follow, PlayType, LoopCount, Doppler,
		                                       Positional, GetBank());
	}
	else
	{
		ToBeDeleted(0);
	}
}

// Starts a delayed sound once it has had time to travel from its source to the camera.
// BW1W120 0071e760 BW1M119 0151be30
void SoundTag::CheckDelay()
{
	float seconds = (float)Age * (float)GGameInfo::Info.MillisecondsPerGameTurn * SOUND_TAG_SECONDS_PER_MILLISECOND;
	float camera_distance_sq = GGame::g_game->GetCamera()->GetDistanceSq(ThingPos);
	float max_distance = GGlobal::Global.audio->GetGSFXSampleMaxDistance(Sample, GetBank());
	float travelled = SOUND_TAG_SPEED_OF_SOUND * seconds;
	if (travelled * travelled < camera_distance_sq)
	{
		return;
	}
	if (camera_distance_sq < max_distance * max_distance && Active != 0)
	{
		GGlobal::Global.audio->PlaySoundEffect(this, ThingPos, Sample, PlayType, LoopCount, Doppler, Positional,
		                                       GetBank());
	}
	Delay = 0;
}

// BW1W120 0071e8c0 BW1M119 0151bbf0
SoundTag* SoundTag::Create(GameThingWithPos* thing, const LHPoint& offset, unsigned long sample, bool follow,
                           unsigned long play_type, unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	return NEW(SOUND_TAG_OFFSET_ALLOCATION_LINE)
		SoundTag(thing, offset, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
}

// BW1W120 0071ea40 BW1M119 0109dc20
SoundTag* SoundTag::Create(const LHPoint& pos, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	SoundTag* tag = NEW(SOUND_TAG_POSITION_ALLOCATION_LINE)
		SoundTag(pos, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
	if (tag != NULL && (!positional || delay == 0))
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[bank_type];
		options.SampleNumber = sample;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.LoopCount = loop_count;
		options.PlayType = (LH_SAMPLE_PLAY_TYPE)play_type;
		options.AttachedObject = tag;
		options.Positional = positional;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	return tag;
}

// BW1W120 0071ebe0 BW1M119 0151b7f0
void SoundTag::Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type)
{
	FOREACH_LH_LIST_HEAD_SAFE(SoundTag, tag, GGame::g_game->GameLists.SoundTags)
	{
		if (IsTagFor(tag, thing, sample, bank_type))
		{
			tag->ToBeDeleted(0);
		}
	}
}

// BW1W120 0071ec30 BW1M119 null
void SoundTag::Remove(GameThingWithPos* thing, unsigned long sample, AUDIO_SFX_BANK_TYPE bank_type,
                      bool32_t stop_playing)
{
	FOREACH_LH_LIST_HEAD_SAFE(SoundTag, tag, GGame::g_game->GameLists.SoundTags)
	{
		if (IsTagFor(tag, thing, sample, bank_type))
		{
			if (stop_playing)
			{
				GGlobal::Global.audio->StopPlayingSoundEffect(sample, (uint32_t)(uintptr_t)tag,
				                                              (AUDIO_SFX_BANK_TYPE)tag->BankIndex);
			}
			tag->ToBeDeleted(0);
		}
	}
}


bool32_t SoundTag::Get3DSoundPos(LHPoint* pos)
{
	if (AttachedThing != NULL)
	{
		return AttachedThing->Get3DSoundPos(pos);
	}
	return true;
}

void SoundTag::ToBeDeleted(bool32_t delete_now)
{
	if (!CreateSoundTagForDeadObject())
	{
		Delete();
	}
}

bool32_t SoundTag::CreateSoundTagForDeadObject()
{
	AttachedThing = NULL;
	if (GGlobal::Global.audio->IsSampleLooped(this, Sample, GetBank()) &&
	    GGlobal::Global.audio->IsSamplePlaying(this, Sample, GetBank()))
	{
		GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, Sample, GetBank());
		return true;
	}
	return false;
}

LH_SAMPLE SoundTag::GetRandomSample(LH_SAMPLE first, unsigned long count)
{
	return (LH_SAMPLE)(first + GRand::LocalRand(count));
}

SoundTag* SoundTag::Create(const MapCoords& coords, unsigned long sample, bool follow, unsigned long play_type,
                           unsigned long loop_count, bool32_t doppler, bool32_t positional,
                           AUDIO_SFX_BANK_TYPE bank_type, int delay)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, pos);
	return Create(pos, sample, follow, play_type, loop_count, doppler, positional, bank_type, delay);
}
