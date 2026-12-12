#ifndef BW1_DECOMP_HELP_DUDE_CONTROL_INCLUDED_H
#define BW1_DECOMP_HELP_DUDE_CONTROL_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint8_t */

#include <re_common.h> /* For bool32_t */

#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "HelpDude.h" /* For struct HelpDude */

// Forward Declares

class LH_AudioBank;
class LH_AudioSystem;

#define HELPDUDE_FRONT_POINT_BLEND 0.5f

enum HELPDUDE_ENUM
{
	HELPDUDE_GOOD = 0,
	HELPDUDE_EVIL = 1,
	HELPDUDE_LAST = 2,
};

enum HELPDUDE_POINT
{
	HELPDUDE_POINT_NONE = 0,
	HELPDUDE_POINT_3D = 1,
	HELPDUDE_POINT_2D = 2,
};

struct HelpDudeControl
{
	LH_AudioSystem* AudioSystem;
	HelpDude*       Dudes[HELPDUDE_LAST];
	bool32_t        Visible[HELPDUDE_LAST];
	float           Timer[HELPDUDE_LAST];
	float           PointSideOffset[HELPDUDE_LAST];
	float           PointHeightOffset[HELPDUDE_LAST];
	bool            PointFlyTo[HELPDUDE_LAST];
	int             FrontDude;
	LHPoint         PointPos[HELPDUDE_LAST];
	HELPDUDE_POINT  PointMode[HELPDUDE_LAST];
	LHPoint         LookPos[HELPDUDE_LAST];
	bool32_t        HasLookPos[HELPDUDE_LAST];
	bool32_t        Talking[HELPDUDE_LAST];
	bool32_t        InterruptCough[HELPDUDE_LAST];
	bool32_t        Updated;

	// BW1W120 inlined BW1M119 inlined
	void AddDrawing()
	{
		Updated = true;
		for (int i = 0; i < HELPDUDE_LAST; i++)
		{
			if (Visible[i] && Dudes[i]->PointBlend >= HELPDUDE_FRONT_POINT_BLEND)
			{
				Dudes[i]->AddDrawing();
			}
		}
	}
	// BW1W120 005c2a40 BW1M119 01352670
	int Init(const char* good_file, const char* evil_file, LH_AudioSystem* audio_system);
	// BW1W120 005c2e40 BW1M119 013524f0
	void Uninit();
	// BW1W120 005c2e90 BW1M119 01352390
	LHCoord GetHomePos(HELPDUDE_ENUM dude);
	// BW1W120 005c2e10 BW1M119 010181f0
	static void __stdcall DrawCallbackStub(void* control);
	// BW1W120 005c2e30 BW1M119 01021040
	static void __stdcall DrawTrailCallbackStub(void* control);
	// BW1W120 005c3920 BW1M119 inlined
	void DoDraw();
	// BW1W120 005c3850 BW1M119 01085d50
	void DoDrawTrail();
#ifdef VERSION_BW1WCI
	// BW1WCI 005d8c00 BW1MCI119 01374210
	void Talk(HELPDUDE_ENUM dude, unsigned long text, int delay);
#else
	// BW1W120 005c3660 BW1M119 01351880
	void SetSoundBank(const LH_AudioBank* good_bank, const LH_AudioBank* evil_bank);
	// BW1W120 005c36d0 BW1M119 013517a0
	void Talk(HELPDUDE_ENUM dude, int sample, int dont_interrupt);
#endif
	// BW1W120 005c3750 BW1M119 01351710
	void DontTalk(HELPDUDE_ENUM dude);
	// BW1W120 005c3a30 BW1M119 01018450
	void Update(float time_inc, float fade_speed);
};
static_assert(sizeof(HelpDudeControl) == 0x88, "HelpDudeControl size is incorrect");

#endif /* BW1_DECOMP_HELP_DUDE_CONTROL_INCLUDED_H */
