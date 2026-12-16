#ifndef BW1_DECOMP_G_J_ANIM_VOL_F_X_INCLUDED_H
#define BW1_DECOMP_G_J_ANIM_VOL_F_X_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include "GJBaseUtils.h" /* For class GJDoubleLinkList */
#include "PSysBase.h"   /* For class PSysBase */

// Forward Declares

class GameThing;
class LH3DGJAnimVolFX;
class LH3DObject;

// Keeps an animated volumetric effect running over an object for as long as that object is around.
class GJAnimVolFX : public PSysBase
{
public:
	GJAnimVolFX* Next; /* 0x14 */
	LH3DGJAnimVolFX* VolFX;
	GameThing*       Owner;
	uint32_t         field_0x20;

	// BW1W120 00d4ecd0
	static GJDoubleLinkList<GJAnimVolFX> List;
	// BW1W120 00c0436c
	static long MaterialType;
	// BW1W120 00d4ed34
	static uint8_t Brightness;

	// Override methods

	// BW1W120 0069d2d0 BW1M119 inlined
	virtual ~GJAnimVolFX();

	// BW1W120 0069d220 BW1M119 inlined
	GJAnimVolFX(GameThing* owner, LH3DObject* object);

	// Static methods

	// BW1W120 0069d340 BW1M119 0108f050
	static void ProcessAll();
	// BW1W120 0069d360 BW1M119 01017cf0
	static void DrawAll();
	// BW1W120 0069d380 BW1M119 0142e990
	static void Reset();

	// Non-virtual methods

	// BW1W120 0069d3b0 BW1M119 inlined
	void Process();
	// BW1W120 0069d3d0 BW1M119 inlined
	void Draw();
};

#endif /* BW1_DECOMP_G_J_ANIM_VOL_F_X_INCLUDED_H */
