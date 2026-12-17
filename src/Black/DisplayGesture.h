#ifndef BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H
#define BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum LEASH_TYPE, enum POWER_UP_TYPE, enum SPELL_SEED_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "PSysGesture.h" /* For enum GESTURE_DISPLAY_ORDER */

// Forward Declares

struct LH3DMaterial;
struct LH3DSprite;
class AnimatedGesture;

// One gesture picture in the list of gestures the help system shows: the gesture's shape with a dot running along it,
// and above it the spell seed or leash the gesture is for.
class DisplayGesture
{
public:
	uint32_t         field_0x0;
	uint32_t         field_0x4;
	long             Index;
	GESTURE_TYPE     Type;
	SPELL_SEED_TYPE  SpellSeed;
	LEASH_TYPE       Leash;
	POWER_UP_TYPE    PowerUp;
	AnimatedGesture* Gesture;
	LH3DSprite*      DotSprite;
	LH3DSprite*      GestureSprite;
	LH3DMaterial*    GestureMaterial;
	uint32_t         Colour;
	uint32_t         DotColour;
	long             Order;
	float            Duration;
	float            Phase;
	float            Time;
	LHPoint          TopLeft;
	LHPoint          BottomRight;

	// BW1W120 0068af90 BW1M119 0140fa70
	DisplayGesture();
	// BW1W120 0068b060 BW1M119 inlined
	~DisplayGesture();

	// BW1W120 0068b380 BW1M119 0140f700
	void Init(long index, GESTURE_TYPE type, GESTURE_DISPLAY_ORDER order, SPELL_SEED_TYPE spell_seed,
	          POWER_UP_TYPE power_up, LEASH_TYPE leash);
	// BW1W120 0068b0a0 BW1M119 inlined
	void SetIndex(long index);
	// BW1W120 0068b480 BW1M119 0140efa0
	void Draw();
	// BW1W120 0068b7e0 BW1M119 0140e350
	void DrawSpellSeedOrLeash(SPELL_SEED_TYPE spell_seed, LEASH_TYPE leash);
	// BW1W120 0068a6c0 BW1M119 01410230
	void DrawBackground();
	// BW1W120 0068bfc0 BW1M119 inlined
	void DrawDot(float phase);
	// BW1W120 0068b420 BW1M119 inlined
	void GetScreenPoint(const LHPoint& fraction, LHPoint* point);

	// BW1W120 0068aed0 BW1M119 inlined
	static void GetRectangle(long index, LHPoint* top_left, LHPoint* bottom_right);
};

#endif /* BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H */
