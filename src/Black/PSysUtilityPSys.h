#ifndef BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H
#define BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H

#include <stdint.h> /* For uint8_t */

#include <chlasm/Enum.h> /* For enum RESOURCE_TYPE */

#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint */

#include "PSysGlobal.h" /* For PSysGlobal::PICKUP_TYPE */

// Forward Declares

class PSysInterface;

// The particle systems that outlive the spells which start them: the ones the hand and the game
// world feed all the time.
class PSysUtilityPSys
{
public:
	PSysInterface* LocalGesturePSys; /* 0x0 */
	bool           LocalGestureActive;
	PSysInterface* GesturePSys; /* 0x8 */
	PSysInterface* FirePSys;
	PSysInterface* ExplodeObjectPSys; /* 0x10 */
	PSysInterface* LightningStrikePSys;
	PSysInterface* SpellPointPSys; /* 0x18 */
	PSysInterface* BeliefSpritePSys;
	PSysInterface* SpellSelectionPSys; /* 0x20 */
	bool           SpellSelectionActive;
	PSysInterface* PickupPSys; /* 0x28 */
	PSysInterface* PutdownPSys;
	float          PutdownLifetime; /* 0x30 */
	LHPoint        PutdownPosition;

	// BW1W120 00d4e0e8
	static PSysUtilityPSys* Instance;

	// BW1W120 inlined BW1M119 inlined
	PSysUtilityPSys()
	    : LocalGesturePSys(NULL), LocalGestureActive(false), GesturePSys(NULL), FirePSys(NULL),
	      ExplodeObjectPSys(NULL), LightningStrikePSys(NULL), SpellPointPSys(NULL), BeliefSpritePSys(NULL),
	      SpellSelectionPSys(NULL), SpellSelectionActive(false), PickupPSys(NULL), PutdownPSys(NULL),
	      PutdownLifetime(0.0f), PutdownPosition(0.0f, 0.0f, 0.0f)
	{
	}

	// BW1W120 006722a0 BW1M119 013e69f0
	void InitialiseOneTimeOnly();
	// BW1W120 006722b0 BW1M119 013e69b0
	void CloseOneTimeOnly();
	// BW1W120 00672250 BW1M119 013e6a40
	void Reset();
	// BW1W120 006721b0 BW1M119 inlined
	void GameLoop();
	// BW1W120 00672210 BW1M119 01020780
	void DrawLoop();
	// BW1W120 00671da0 BW1M119 01031320
	void DrawGesturePSys();
	// BW1W120 006715f0 BW1M119 013e70b0
	void CreatePickupPSys(PSysGlobal::PICKUP_TYPE type);
	// BW1W120 006714d0 BW1M119 013e71f0
	void ResetPickupPSys();
	// BW1W120 00671420 BW1M119 013e7280
	void CreatePutdownPSys(RESOURCE_TYPE type, bool poisoned, float scale);
	// BW1W120 00671ad0 BW1M119 0101b4a0
	PSysInterface* GetOrCreateSpellPointPSys();

private:
	PSysInterface* GetOrCreateLocalGesturePSys();
	PSysInterface* GetOrCreateGesturePSys();
	PSysInterface* GetOrCreateFirePSys();
	PSysInterface* GetOrCreateExplodeObjectPSys();
	PSysInterface* GetOrCreateLightningStrikePSys();
	PSysInterface* GetOrCreateBeliefSpritePSys();
	PSysInterface* GetOrCreateSpellSelectionPSys();

	void ResetLocalGesturePSys();
	void ResetGesturePSys();
	void ResetFirePSys();
	void ResetExplodeObjectPSys();
	void ResetLightningStrikePSys();
	void ResetSpellPointPSys();
	void ResetBeliefSpritePSys();
	void ResetSpellSelectionPSys();
	void ResetPutdownPSys();

	void ProcessFirePSys(unsigned long milliseconds);
	void ProcessExplodeObjectPSys();
	void ProcessLightningStrikePSys();
	void ProcessSpellPointPSys();
	void ProcessBeliefSpritePSys();
	void ProcessGesturePSys();
	void ProcessPickupPSys();
	void ProcessPutdownPSys();
};

#endif /* BW1_DECOMP_P_SYS_UTILITY_P_SYS_INCLUDED_H */
