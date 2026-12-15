#include "GameTimeConstants.h"
#include "PSysSound.h"
#include "DefensiveSphere.h"
#include "PSysAtomCore.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include "Audio.h"
#include "Global.h"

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

// BW1W120 006d1090 BW1M119 inlined
bool PSysSound::IsPlaying()
{
	if ((field_0x30 & 1) && Core != NULL)
	{
		return true;
	}
	return GGlobal::Global.audio->IsSamplePlaying(this, AUDIO_SFX_BANK_TYPE_SPELL) != 0;
}
