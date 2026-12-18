#ifndef BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H
#define BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H

#include <stdint.h> /* For int32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum GESTURE_TYPE, enum LEASH_TYPE, enum POWER_UP_TYPE, enum SPELL_SEED_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "GJBaseUtils.h" /* For GJVector */

// Forward Declares

struct LH3DMaterial;
struct LH3DSprite;
class AnimatedGesture;

#define LOOKING_FOR_COUNT 24

// Why the interface looks for a gesture. The pictures are listed in descending order, so the most urgent is first.
enum GESTURE_DISPLAY_ORDER
{
	GESTURE_DISPLAY_ORDER_NONE = 0,
	GESTURE_DISPLAY_ORDER_LEASH = 2,
	GESTURE_DISPLAY_ORDER_SPELL = 8,
	GESTURE_DISPLAY_ORDER_ALTERNATE_SPELL = 9,
	GESTURE_DISPLAY_ORDER_PREVIOUS_SPELL = 10,
	GESTURE_DISPLAY_ORDER_HAND_EFFECT = 12,
};

// What the interface looks for in one kind of gesture.
struct LookingForEntry
{
#if defined(BW1_NATIVE) // PSysGesture.h declares the same entry with enums
	int32_t Order;
	int32_t SpellSeed;
	int32_t Leash;
	int32_t PowerUp;
#else
	long Order;
	long SpellSeed;
	long Leash;
	long PowerUp;
#endif
};

// What the interface looks for, indexed by gesture type.
struct LookingForArray
{
	LookingForEntry Entries[LOOKING_FOR_COUNT];
};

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

class DisplayGestures
{
public:
	// BW1W120 00c02710
	static float Fade;
	// BW1W120 00c02714
	static float FadeInSpeed;
	// BW1W120 00c02718
	static float FadeOutSpeed;
	// BW1W120 00d4eac8
	static GJVector<DisplayGesture*> Gestures;

	// BW1W120 0068aba0 BW1M119 010887e0
	static void SetLookingFor(const LookingForArray& looking_for);
	// BW1W120 0068add0 BW1M119 inlined
	static void ClearGestures();
	// BW1W120 0068aa60 BW1M119 01017f70
	static void AddDrawingAll();
	// BW1W120 0068aa10 BW1M119 0140ffd0
	static void OnClearMap();
};

#endif /* BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H */
