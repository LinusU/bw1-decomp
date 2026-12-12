#ifndef BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H
#define BW1_DECOMP_DISPLAY_GESTURE_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include "GJBaseUtils.h" /* For GJVector */

// Forward Declares

struct LH3DSprite;

#define LOOKING_FOR_COUNT 24

// What the interface looks for in one kind of gesture.
struct LookingForEntry
{
	long Order;
	long SpellSeed;
	long Leash;
	long PowerUp;
};

// What the interface looks for, indexed by gesture type.
struct LookingForArray
{
	LookingForEntry Entries[LOOKING_FOR_COUNT];
};

// One gesture picture in the list of gestures the help system shows.
class DisplayGesture
{
public:
	uint8_t     field_0x0[0x20];
	LH3DSprite* GestureSprite; /* 0x20 */
	LH3DSprite* BackgroundSprite;

	// BW1W120 0068b060 BW1M119 inlined
	~DisplayGesture();

	// BW1W120 0068b480 BW1M119 0140efa0
	void Draw();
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
