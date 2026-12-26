#ifndef BW1_DECOMP_CANNON_AMMO_INCLUDED_H
#define BW1_DECOMP_CANNON_AMMO_INCLUDED_H

#ifdef VERSION_BW1WCI

#include "MobileStatic.h"

#define CANNON_AMMO_IMPACT_DROPS  4
#define CANNON_AMMO_IMPACT_SPREAD 8.0f
#define CANNON_AMMO_IMPACT_SIZE   0.5f
#define CANNON_AMMO_IMPACT_LIFE   1.0f
#define CANNON_AMMO_IMPACT_FRAME  1
#define CANNON_AMMO_TRAIL_SPREAD  4.0f
#define CANNON_AMMO_TRAIL_SIZE    0.3f
#define CANNON_AMMO_TRAIL_LIFE    2.0f
#define CANNON_AMMO_TRAIL_FRAME   0

class CannonAmmo : public MobileStatic
{
public:
	int     LastDrawTime;
	LHPoint LastDrawPos;

	// BW1WCI 0046b890 BW1MCI119 0162b280
	CannonAmmo();
	// BW1WCI 0046b8e0 BW1MCI119 0162a2f0
	virtual bool32_t IsCannonAmmo() const { return true; }
	// BW1WCI 0046b8f0 BW1MCI119 0162a330
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CANNON_AMMO; }
	// BW1WCI 0046b900 BW1MCI119 0162a370
	virtual char* GetDebugText() { return "CannonAmmo:"; }

	// BW1WCI 0046b940 BW1MCI119 0162b1f0
	CannonAmmo(const MapCoords& coords, const GMobileStaticInfo* info, float y_angle, float scale);
	// BW1WCI 0046b980 BW1MCI119 0162b0d0
	static CannonAmmo* Create(const MapCoords& coords, const GMobileStaticInfo* info, float y_angle, float scale);
	// BW1WCI 0046b9e0 BW1MCI119 0162b040
	virtual ~CannonAmmo();
	// BW1WCI 0046b9f0 BW1MCI119 0162add0
	virtual void ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage);
	// BW1WCI 0046bbb0 BW1MCI119 0162ad80
	virtual PHYSICS_CONSTANTS_TYPE GetPhysicsConstantsType();
	// BW1WCI 0046bbc0 BW1MCI119 0162a7b0
	virtual void DrawOutOfMap(bool selectable);
};
static_assert(sizeof(CannonAmmo) == 0x98, "Data type is of wrong size");

#endif

#endif /* BW1_DECOMP_CANNON_AMMO_INCLUDED_H */
