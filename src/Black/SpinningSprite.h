#ifndef BW1_DECOMP_SPINNING_SPRITE_INCLUDED_H
#define BW1_DECOMP_SPINNING_SPRITE_INCLUDED_H

#include <Lionhead/LH3DLib/development/LHPoint.h>

struct LH3DTexture;
struct LH3DMaterial;
struct LH3DSprite;

#define SPINNING_SPRITE_FRAMES_PER_ROW          4
#define SPINNING_SPRITE_FRAME                   3
#define SPINNING_SPRITE_DEPTH                   10.0f
#define SPINNING_SPRITE_MIN_TURN                0.1f
#define SPINNING_SPRITE_MILLISECONDS_PER_SECOND 1000.0f
#ifdef VERSION_BW1W130
#define SPINNING_SPRITE_TEXTURE_PATH   "data\\Textures\\P5Finger.raw"
#define SPINNING_SPRITE_FINGER_COUNT   5
#define SPINNING_SPRITE_FINGER_SPACING 5
#define SPINNING_SPRITE_FINGER_MARGIN  20.0f
#define SPINNING_SPRITE_FINGER_SIZE    0.3f
#else
#define SPINNING_SPRITE_TEXTURE_PATH "data\\Textures\\GatheringText.raw"
#endif

class SpinningSprite
{
public:
	uint32_t     field_0x0[2];
	float        Angle;
	bool         Active;
	LH3DTexture* Texture;
#ifndef VERSION_BW1W130
	LH3DSprite* Sprite;
#endif
	LH3DMaterial* Material;
	float         StartTime;
	float         TurnLength;
#ifdef VERSION_BW1W130
	LHPoint     CameraPosition;
	LHPoint     CameraFocus;
	LH3DSprite* Fingers[SPINNING_SPRITE_FINGER_COUNT];

	// BW1W120 null BW1M119 null
	static SpinningSprite* Glove;
	void                   CreateFinger(int finger);
	void                   ReleaseFinger(int finger);
#endif

	// BW1W120 0072de30 BW1M119 null
	SpinningSprite();
	// BW1W120 0072de50 BW1M119 null
	~SpinningSprite();
	// BW1W120 0072de70 BW1M119 null
	void Draw();
	// BW1W120 0072dff0 BW1M119 null
	void Init();
	// BW1W120 0072e0a0 BW1M119 null
	void Close();
	// BW1W120 inlined BW1M119 null
	float GetTurns();
};

#ifdef VERSION_BW1W130
static_assert(sizeof(SpinningSprite) == 0x4c, "SpinningSprite size is incorrect");
#endif

#endif
