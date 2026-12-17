#include "GameTimeConstants.h"
#include <math.h> /* For sqrt */
#include "PSysSound.h"
#include "DefensiveSphere.h"
#include "PSysAtomCore.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include "Audio.h"
#include "Camera.h"
#include "Game.h"
#include "GameInfo.h"
#include "Global.h"

#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h> /* For LH_AudioSystem */
#include <Lionhead/LHAudio/ver7.0/LH_SampleInfo.h>  /* For LH_SampleInfo */

uint32_t DefensiveSphere::GetSaveType()
{
	return GAME_THING_TYPE_DEFENSIVE_SPHERE;
}

uint32_t PSysSound::GetSaveType()
{
	return GAME_THING_TYPE_PSYS_SOUND;
}

char* PSysSound::GetDebugText()
{
	return "SpellSound:";
}

char* DefensiveSphere::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

bool32_t PSysSound::Get3DSoundPos(LHPoint* pos)
{
	if (Core != NULL)
	{
		pos->Set(Core->LastDrawPosInfo.Transform.GetPos());
		if (UseGroundHeight)
		{
			pos->y = LH3DIsland::GetAltitude(*pos);
		}
	}
	return true;
}

struct PSysSoundNode
{
	PSysSoundNode* Next;
	PSysSound*     Sound;
};

// BW1W120 00d4ee70
static PSysSoundNode* PSysSoundList = NULL;

// BW1W120 006d0eb0 BW1M119 inlined
void PSysSound::ClearAll()
{
	while (PSysSoundList != NULL)
	{
		PSysSound* sound = PSysSoundList->Sound;
		sound->Core = NULL;
		delete sound;
	}
}

// Sounds are only heard within this distance of the camera.
#define PSYS_SOUND_MAX_DISTANCE 1200.0f
#define PSYS_SOUND_FLAG_PLAYING 0x1
#define PSYS_SOUND_FLAG_DELAYED 0x2
#define PSYS_SOUND_FLAG_LOOPING 0x4

// BW1W120 006d0ea0 BW1M119 inlined
void PSysSound::ProcessAll()
{
	float           seconds = GGameInfo::Info.MillisecondsPerGameTurn * 0.001f;
	GAudio*         audio = GGlobal::Global.audio;
	LH_AudioSystem* audioSystem = audio->AudioSystem;
	PSysSoundNode*  node = PSysSoundList;
	while (node != NULL)
	{
		PSysSound*     sound = node->Sound;
		PSysSoundNode* next = node->Next;
		long*          values = (long*)&sound->Action;
		long           key[SOUND_KEY_LENGTH] = {values[2], values[3], 1, values[1], values[0]};
		if (sound->Core == NULL)
		{
			LH_SampleInfo* info = NULL;
			audioSystem->LHSampleIsPlaying(audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), (unsigned long)sound, &info);
			if (info == NULL)
			{
				if (sound != NULL)
				{
					delete sound;
				}
			}
			else
			{
				if (sound->FadeStep != 0)
				{
					long volume = info->Volume - sound->FadeStep;
					if (volume < 0)
					{
						volume = 0;
					}
					audioSystem->LHSampleSetVolume(info, volume);
				}
				if (!sound->field_0x3c[0])
				{
					audio->SamplePlayAnimEffect(sound, 0.0f, key, (sound->field_0x30 & PSYS_SOUND_FLAG_LOOPING) ? 2 : 1,
					                            audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), true, 0.0f, 0.0f);
					sound->field_0x3c[0] = true;
				}
			}
		}
		else
		{
			bool play = true;
			if (!(sound->field_0x30 & PSYS_SOUND_FLAG_PLAYING))
			{
				play = false;
				if ((sound->field_0x30 & PSYS_SOUND_FLAG_DELAYED) && sound->SoundDelay > 0.0f)
				{
					sound->SoundDelay -= seconds;
					play = sound->SoundDelay < 0.0f;
				}
			}
			if (play)
			{
				LHPoint pos;
				sound->Get3DSoundPos(&pos);
				float distanceSq = GGame::g_game->GetCamera()->GetDistanceSq(pos);
				if (distanceSq < PSYS_SOUND_MAX_DISTANCE * PSYS_SOUND_MAX_DISTANCE)
				{
					audio->SamplePlayAnimEffect(sound, (float)sqrt(distanceSq), key, 0,
					                            audio->GetBank(AUDIO_SFX_BANK_TYPE_SPELL), true, 0.0f, 0.0f);
				}
			}
		}
		node = next;
	}
}

// BW1W120 006d1090 BW1M119 inlined
bool PSysSound::IsPlaying()
{
	if ((field_0x30 & 1) && Core != NULL)
	{
		return true;
	}
	return GGlobal::Global.audio->IsSamplePlaying(this, AUDIO_SFX_BANK_TYPE_SPELL) != 0;
}
