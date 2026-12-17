#ifndef BW1_DECOMP_POWER_SPIN_INCLUDED_H
#define BW1_DECOMP_POWER_SPIN_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For struct LH3DColor */
#include <Lionhead/LH3DLib/development/LHMatrix.h>  /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPoint.h>   /* For struct LHPoint */

#include "DrawingObject.h" /* For struct DrawingObject */

struct LH3DColor;
#define POWER_SPIN_TEXT_LENGTH  66
#define POWER_SPIN_TRAIL_LENGTH 64

struct PowerSpinPos
{
	LHPoint  Position;  /* 0x0 */
	LHPoint  Direction; /* 0xc */
	float    Scale;     /* 0x18 */
	float    Angle;     /* 0x1c */
	uint32_t Alpha;     /* 0x20 */

	// BW1W120 inlined BW1M119 011278a0
	PowerSpinPos() {}
};

class PowerSpin : public DrawingObject
{
public:
	wchar_t      Text[POWER_SPIN_TEXT_LENGTH];   /* 0x4 */
	int          Length;                         /* 0x88 */
	int          AxisX;                          /* 0x8c */
	int          AxisY;                          /* 0x90 */
	float        Spacing;                        /* 0x94 */
	int          Head;                           /* 0x98 */
	int          Count;                          /* 0x9c */
	float        Accumulator;                    /* 0xa0 */
	PowerSpinPos Trail[POWER_SPIN_TRAIL_LENGTH]; /* 0xa4 */
	LH3DColor    Colour;                         /* 0x9a4 */
	LHPoint      Position;                       /* 0x9a8 */

	// BW1W120 0066fcb0 BW1M119 01127140
	virtual void Init(wchar_t* text, const LHPoint& pos, const LHPoint& direction, float scale, float angle, int alpha);
	// BW1W120 0066fd80 BW1M119 01127000
	virtual void Update(const LHPoint& pos, const LHPoint& direction, float scale, float angle, int alpha, float time);
	// BW1W120 0066fe80 BW1M119 011268e0
	virtual void Draw();
};

class PowerSpinRunner : public PowerSpin
{
public:
	PowerSpinRunner* Next;   // 0x9b4; do not allocate this partial type using sizeof
	float            Time;   /* 0x9b8 */
	bool             Held;   /* 0x9bc */
	LHPoint          Target; /* 0x9c0 */
	// BW1W120 0066f800 BW1M119 011277f0
	PowerSpinRunner();
	// BW1W120 0066f730 BW1M119 01127980
	static PowerSpinRunner* Create(wchar_t* text, const LHPoint& position, const LH3DColor& colour, bool held);
	// Descriptive list-head name; destructor unlinks itself.
	// BW1W120 00d4de74
	static PowerSpinRunner* First;
	// Returns this or NULL and may delete itself.
	// BW1W120 0066f890 BW1M119 01127260
	virtual PowerSpinRunner* Update(LHMatrix matrix, float time);
	// BW1W120 0066f840 BW1M119 01127720
	virtual ~PowerSpinRunner();
	// BW1W120 0066f790 BW1M119 011278d0
	virtual void Init(wchar_t* text, const LHPoint& pos);
};

#endif /* BW1_DECOMP_POWER_SPIN_INCLUDED_H */
