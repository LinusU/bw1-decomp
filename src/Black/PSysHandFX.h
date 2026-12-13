#ifndef BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H
#define BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum TRIBE_TYPE */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "GJBaseUtils.h" /* For GJDoubleLinkList */
#include "HandGlowType.h" /* For enum HAND_GLOW_TYPE */
#include "PSysBase.h"     /* For struct PSysBase */

// Forward Declares

class Base;
struct HandFX;
class LH3DCreature;
class LH3DGJAnimVolFX;
struct LH3DMesh;
class LH3DObject;
struct LHMatrix;
struct LHPoint;

class HandGlow
{
public:
	float            Power; /* 0x0 */
	float            Scale;
	float            Time;
	LH3DObject*      Object; /* 0xc */
	LH3DGJAnimVolFX* VolFX;

	// Static methods

	static HandGlow* Create() { return NEW(62) HandGlow(); }

	// Constructors

	// BW1W120 0068e070 BW1M119 01416210
	HandGlow();

	// Destructor

	// BW1W120 0068e0f0 BW1M119 01416150
	~HandGlow();

	// Non-virtual methods

	// BW1W120 0068e120 BW1M119 01415fa0
	void DrawAt(const LHMatrix& matrix, float scale);
	// BW1W120 0068e200 BW1M119 01415f70
	void SetScale(float scale);
	// BW1W120 0068e1f0 BW1M119 inlined
	void SetPower(float power) { Power = power; }
	// BW1W120 0068e210 BW1M119 inlined
	float GetPower() { return Power; }
	// BW1W120 0068e220 BW1M119 inlined
	float GetScale() { return Scale; }
};
static_assert(sizeof(HandGlow) == 0x14, "Data type is of wrong size");

struct HandGlows
{
	HandGlow* Glows[HAND_GLOW_TYPE_LAST];

	// BW1W120 0068e280 BW1M119 inlined
	HandGlows()
	{
		for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
		{
			Glows[type] = NULL;
		}
	}

	// BW1W120 0068e230 BW1M119 01415f00
	static HandGlows* Create();
	// BW1W120 0068e260 BW1M119 01415e00
	void Release();
	// BW1W120 0068e2a0 BW1M119 inlined
	void DeleteAll();
	// BW1W120 0068e2d0 BW1M119 inlined
	void Stop(HAND_GLOW_TYPE type);
	// BW1W120 0068e300 BW1M119 01415cd0
	void Start(HAND_GLOW_TYPE type);
	// BW1W120 0068e340 BW1M119 01415af0
	void SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time);
	// BW1W120 0068e3a0 BW1M119 01415a60
	void GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power);
	// BW1W120 0068e3f0 BW1M119 01415990
	bool IsAnyActive();
	// BW1W120 0068e430 BW1M119 01415510
	void Draw(LH3DCreature* creature);
};

class PSysHandFX
{
public:
	// Static methods

	// BW1W120 0068c9d0 BW1M119 01417a90
	static HandFX* CreateHandFX();
	// BW1W120 0068def0 BW1M119 014166a0
	static void CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& param_2, uint32_t param_3);
};

// A band of power that circles the hand of the player, in the list of the permanent ones or of the temporary ones.
class PHandFX__Band : public PSysBase
{
public:
	PHandFX__Band* Previous; /* 0x14 */
	PHandFX__Band* Next;
	LH3DObject*    Object; /* 0x1c */
	uint8_t        field_0x20[0x28];

	// Override methods

	// BW1W120 0068cac0 BW1M119 inlined
	virtual ~PHandFX__Band();
};

class PHandFX : public PSysHandFX
{
public:
	LH3DMesh* BandMesh; /* 0x4 */
	uint32_t  field_0x8;
	float     field_0xc;
	float     field_0x10;
	float     field_0x14;
	float     field_0x18;
	float     field_0x1c;
	uint8_t   field_0x20;
	uint8_t   field_0x21;
	uint8_t   field_0x22;
	uint8_t   field_0x23;
	float     field_0x24;
	float     field_0x28;
	float     field_0x2c;
	float     field_0x30;
	uint8_t   field_0x34;
	uint8_t   field_0x35;
	uint8_t   field_0x36;
	uint8_t   field_0x37;
	float     field_0x38;
	float     field_0x3c;
	float     field_0x40;
	GJDoubleLinkList<PHandFX__Band> PermBands; /* 0x44 */
	GJDoubleLinkList<PHandFX__Band> Bands;     /* 0x4c */
	uint32_t  field_0x54;
	uint32_t  field_0x58;
	float     field_0x5c;
	uint8_t   field_0x60;
	uint32_t  field_0x64;
	uint32_t  field_0x68;
	uint32_t  field_0x6c;
	uint8_t   field_0x70;
	uint8_t   field_0x71;

	// Override methods

	// BW1W120 0068d060 BW1M119 014174a0
	virtual void RemoveAllPermBands();
	// BW1W120 0068ce90 BW1M119 01417500
	virtual void DoRemoveFromHandVisual();
	// BW1W120 0068de20 BW1M119 01416800
	virtual void AddSpellToHandVisuals(bool param_1);
	// BW1W120 0068dda0 BW1M119 01416960
	virtual void SetPULevel(uint32_t param_1, bool param_2);
	// BW1W120 0068dd60 BW1M119 0101e350
	virtual void DrawHandFX();
	// BW1W120 0068ccb0 BW1M119 01417640
	virtual uint32_t GetPULevel();
	// BW1W120 0068df20 BW1M119 01416510
	virtual void StartTribalPowerRing(TRIBE_TYPE tribe);
	// BW1W120 0068dfa0 BW1M119 01416480
	virtual void StopTribalPowerRing();
	// BW1W120 0068dfc0 BW1M119 01416310
	virtual void ReleaseOrCreateTribalPowerRing(TRIBE_TYPE tribe);
	// BW1W120 0068ca10 BW1M119 014179e0
	virtual void Release();

	// Constructors

	// BW1W120 0068cb10 BW1M119 01417680
	PHandFX();

	// Destructor

	// BW1W120 0068cbc0 BW1M119 inlined
	~PHandFX();

	// Non-virtual methods

	// BW1W120 0068d0c0 BW1M119 0107cc90
	void Draw(float time);
};

#endif /* BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H */
