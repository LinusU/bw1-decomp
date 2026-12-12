#ifndef BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H
#define BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t, uint8_t */

#include <re_common.h> /* For bool32_t */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "Base.h"      /* For struct Base */
#include "Influence.h" /* For enum INFL_CALC_TYPE */
#include "MapCoords.h" /* For struct MapCoords */

// Forward Declares

class GInterfaceStatus;

class GVirtualInfluence : public Base
{
public:
	MapCoords         InfluencePos;      /* 0x8 */
	MapCoords         ManaPathStart;
	MapCoords         CurrentPos;        /* 0x20 */
	uint32_t          LastInfluenceTurn; /* 0x2c */
	float             Strength;
	float             field_0x34;
	GInterfaceStatus* InterfaceStatus;
	bool              SoundPlaying;
	float             SoundStrength;
	bool32_t          Disabled;
	MapCoords         StatusPos;
	float             field_0x54;
	float             ChantsFactor;
	float             field_0x5c;

	// Override methods

	// BW1W120 0076cd10 BW1M119 01162840
	virtual ~GVirtualInfluence();

	// Constructors

	// BW1W120 0076cca0 BW1M119 011628d0
	GVirtualInfluence(GInterfaceStatus* status);

	// Non-virtual methods

	// BW1W120 0076cd40 BW1M119 01052220
	void Process();
	// BW1W120 0076d330 BW1M119 0104cf50
	float GetInterfaceStatusInfluence(const MapCoords& coords, INFL_CALC_TYPE type);
	// BW1W120 0076d310 BW1M119 inlined
	float GetClampedStrength();
	// BW1W120 0076d420 BW1M119 inlined
	float GetEffectiveRadius();
	// BW1W120 0076d230 BW1M119 01067490
	float GetRadius();
	// BW1W120 0076d240 BW1M119 010698c0
	float GetMaximumDistance();
	// BW1W120 0076d260 BW1M119 010699f0
	float GetMaximumTime();
	// BW1W120 0076d2a0 BW1M119 01064750
	float TakeChants();
	// BW1W120 0076d000 BW1M119 010761e0
	void Draw();
	// BW1W120 0076ced0 BW1M119 01162690
	void StartSound(float strength);
	// BW1W120 0076cf60 BW1M119 inlined
	void StopSound();
	// BW1W120 0076cf90 BW1M119 01162590
	void SetSoundFraction(float fraction);
};

#endif /* BW1_DECOMP_VIRTUAL_INFLUENCE_INCLUDED_H */
