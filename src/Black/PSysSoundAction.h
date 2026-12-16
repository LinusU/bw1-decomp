#ifndef BW1_DECOMP_P_SYS_SOUND_ACTION_INCLUDED_H
#define BW1_DECOMP_P_SYS_SOUND_ACTION_INCLUDED_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#define PSYS_SOUND_ACTION_NONE -1

class PSysSoundAction
{
public:
	PSysSoundAction() : Action(PSYS_SOUND_ACTION_NONE), SurfaceType(1), Level(2), Alignment(2), FadeStep(0)
	{
		Looping = 0;
		TravelsAtSpeedOfSound = 0;
		SoftRelease = 0;
		UseSurface = 0;
		Flag4 = 0;
		AtLandAltitude = 0;
	}

#if defined(BW1_NATIVE)
	int32_t Action; // Saved in games as four bytes
#else
	long Action;
#endif
	uint32_t SurfaceType;
	uint32_t Level;
	uint32_t Alignment;
#if defined(BW1_NATIVE)
	int32_t FadeStep;
#else
	long     FadeStep;
#endif
	uint8_t  Looping : 1;
	uint8_t  TravelsAtSpeedOfSound : 1;
	uint8_t  SoftRelease : 1;
	uint8_t  UseSurface : 1;
	uint8_t  Flag4 : 1;
	uint8_t  AtLandAltitude : 1;
};

static_assert(sizeof(PSysSoundAction) == 0x18, "PSysSoundAction size is incorrect");
#if defined(BW1_NATIVE)
_Static_assert(sizeof(PSysSoundAction) == 0x18, "PSysSoundAction size is incorrect");
#endif

#endif /* BW1_DECOMP_P_SYS_SOUND_ACTION_INCLUDED_H */
