// Native implementation of the list of sounds that particle systems have started.
#include <Black/Audio.h>
#include <Black/Global.h>
#include <Black/PSysSound.h>

struct PSysSoundNode
{
	PSysSoundNode* Next;
	PSysSound*     Sound;
};

// BW1W120 00d4ee70
static PSysSoundNode* PSysSoundList = NULL;

// BW1W120 006d0ea0 BW1M119 inlined
void PSysSound::ProcessAll()
{
	if (PSysSoundList != NULL)
		BW1_UNIMPLEMENTED("PSysSound::ProcessAll: starting and refreshing the samples of the listed sounds");
}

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

// BW1W120 006d1090 BW1M119 inlined
bool PSysSound::IsPlaying()
{
	if ((field_0x30 & 1) && Core != NULL)
	{
		return true;
	}
	return GGlobal::Global.audio->IsSamplePlaying(this, AUDIO_SFX_BANK_TYPE_SPELL) != 0;
}
