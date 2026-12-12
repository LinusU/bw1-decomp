// Native implementation of the list of sounds that particle systems have started.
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
