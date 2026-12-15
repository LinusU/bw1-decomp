#ifndef BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H
#define BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <chlasm/Enum.h> /* For enum TRIBE_TYPE */

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For operator new(size_t, const char*, uint32_t) */

#include "GJBaseUtils.h"  /* For GJDoubleLinkList */
#include "HandGlowType.h" /* For enum HAND_GLOW_TYPE */
#include "PSysBase.h"     /* For struct PSysBase */

// Forward Declares

class Base;
struct HandFX;
class LH3DCreature;
class LH3DGJAnimVolFX;
struct LH3DMesh;
class LH3DObject;
struct LH3DMaterial;
struct LH3DTexture;
class PowerSpinRunner;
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

class PHandFX;

class PSysHandFX
{
public:
	// Static methods

	// BW1W120 0068c9d0 BW1M119 01417a90
	static HandFX* CreateHandFX();
	// BW1W120 0068def0 BW1M119 014166a0
	static void CreateTribalPowerColumn(TRIBE_TYPE type, const LHPoint& param_2, uint32_t param_3);
	// BW1W120 0068de90 BW1M119 01416770
	static float GetPUPulseDuration();
	// BW1W120 0068dea0 BW1M119 014167c0
	static float GetPUPulseDelay();
};

// A band of power that circles the hand of the player, in the list of the permanent ones or of the temporary ones.
class PHandFX__Band : public PSysBase
{
public:
	PHandFX__Band* Previous; /* 0x14 */
	PHandFX__Band* Next;
	LH3DObject*    Object; /* 0x1c */
	float          Angle;  /* 0x20 */
	float          Age;
	float          Delay;
	float          Duration;
	uint8_t        StartAlpha; /* 0x30 */
	uint8_t        EndAlpha;
	uint32_t       StartColour; /* 0x34 */
	uint32_t       EndColour;
	bool           Attached; /* 0x3c */
	long           Index;    /* 0x40 */
	bool           Finished; /* 0x44 */
	uint8_t        field_0x45;
	bool           Reversed; /* 0x46 */

	// Override methods

	// BW1W120 0068cac0 BW1M119 inlined
	virtual ~PHandFX__Band();

	// Constructors

	// BW1W120 0068ca30 BW1M119 014178a0
	PHandFX__Band(LH3DMesh* mesh, long index, float delay, bool attached, float duration, uint8_t start_alpha,
	              uint8_t end_alpha, bool reversed, uint32_t start_colour, uint32_t end_colour);

	// Non-virtual methods

	// BW1W120 0068d6d0 BW1M119 01416b50
	void Draw(PHandFX* fx, float time, const LHMatrix& hand);
};

class PHandFX : public PSysHandFX
{
public:
	LH3DMesh*                       BandMesh; /* 0x4 */
	PowerSpinRunner*                TribalPowerRing;
	float                           BandScale; /* 0xc */
	float                           field_0x10;
	float                           BandSpinSpeed; /* 0x14 */
	float                           BandHeight;
	float                           BandSpacing;        /* 0x1c */
	uint8_t                         ChargeEndAlphaWeak; /* 0x20 */
	uint8_t                         ChargeStartAlphaWeak;
	uint8_t                         ChargeEndAlphaFull;
	uint8_t                         ChargeStartAlphaFull;
	float                           ChargeDurationWeak; /* 0x24 */
	float                           ChargeDurationFull;
	float                           ChargeIntervalWeak; /* 0x2c */
	float                           ChargeIntervalFull;
	uint8_t                         TempBandEndAlpha; /* 0x34 */
	uint8_t                         TempBandStartAlpha;
	uint8_t                         PermBandEndAlpha;
	uint8_t                         PermBandStartAlpha;
	float                           BandDuration; /* 0x38 */
	float                           BandStartDistance;
	float                           BandStartScale; /* 0x40 */
	GJDoubleLinkList<PHandFX__Band> PermBands;      /* 0x44 */
	GJDoubleLinkList<PHandFX__Band> Bands;          /* 0x4c */
	float                           HandGlowAmount; /* 0x54 */
	float                           GlowScroll;
	float                           GlowScrollSpeed; /* 0x5c */
	uint8_t                         GlowFrameCount;
	LH3DTexture*                    GlowTexture; /* 0x64 */
	LH3DMaterial*                   GlowMaterial;
	float                           ChargeTimer; /* 0x6c */
	bool                            WasCharging; /* 0x70 */
	bool                            IsCharging;

	// Override methods

	// BW1W120 0068d060 BW1M119 014174a0
	virtual void RemoveAllPermBands();
	// BW1W120 0068ce90 BW1M119 01417500
	virtual void DoRemoveFromHandVisual();
	// BW1W120 0068de20 BW1M119 01416800
	virtual void AddSpellToHandVisuals(bool charging);
	// BW1W120 0068dda0 BW1M119 01416960
	virtual void SetPULevel(long level, bool charging);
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
	// BW1W120 0068cc70 BW1M119 inlined
	void LoadBandMesh();
	// BW1W120 0068ccc0 BW1M119 inlined
	void AddPermBand(float delay);
	// BW1W120 0068cd30 BW1M119 inlined
	void AddTempBand(float delay);
	// BW1W120 0068cda0 BW1M119 inlined
	void AddChargeBand(float fraction);
	// BW1W120 0068d000 BW1M119 inlined
	void RemovePermBand();
};

#endif /* BW1_DECOMP_P_SYS_HAND_FX_INCLUDED_H */
