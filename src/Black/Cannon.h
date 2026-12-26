#ifndef BW1_DECOMP_CANNON_INCLUDED_H
#define BW1_DECOMP_CANNON_INCLUDED_H

#ifdef VERSION_BW1WCI

#include <assert.h>
#include <stdint.h>

#include <Lionhead/LH3DLib/development/LHPoint.h>
#include <Lionhead/LHLib/ver5.0/LHLinkedList.h>
#include <Lionhead/LHLib/ver5.0/LHListNode.h>

#include "MultiMapFixed.h"

class CannonAmmo;
struct CannonTarget;
class GMobileStaticInfo;
struct LH3DMaterial;
struct LH3DSprite;
struct LH3DTexture;
class MobileStatic;

#define CANNON_SCRIPT_SCALE      0.5f
#define CANNON_BARREL_OFFSET     2.0f
#define CANNON_BARREL_HEIGHT     4.2f
#define CANNON_SHOT_SCALE        0.5f
#define CANNON_SHOT_MIN_DISTANCE 1.0f
#define CANNON_TARGET_SPRITES    2
#define CANNON_TARGET_COLUMNS    2
#define CANNON_TARGET_FRAME      3
#define CANNON_TARGET_RADIUS     5.0f
#define CANNON_TARGET_CYCLE      3000
#define CANNON_TARGET_FADE       250.0f
#define CANNON_TARGET_GROWTH     3.0f
#define CANNON_TARGET_MIN_SCALE  0.0001f
#define CANNON_CROSS_RADIUS      2.0f

#define WATER_DROP_TEXTURE_PATH "data\\textures\\waterdrop.raw"
#define WATER_DROP_COUNT        256
#define WATER_DROP_COLUMNS      4
#define WATER_DROP_GRAVITY      9.8f
#define WATER_DROP_BOUNCE       -0.5f
#define WATER_DROP_ALPHA_RATE   64.0f

class Cannon : public MultiMapFixed
{
public:
	Game3DObject*               Barrel;
	MapCoords                   BarrelPos;
	float                       BarrelAngle;
	float                       BarrelPitch;
	GMobileStaticInfo*          AmmoInfo;
	CannonTarget*               Target;
	LHListNode<Cannon>          next;
	LHLinkedList<MobileStatic*> Ammo;
	uint32_t                    LastBurstTurn;
	uint32_t                    ShotsFired;

	// BW1WCI 008f3f30 BW1MCI119 null
	static const float MaxBarrelAngle;
	// BW1WCI 008f3f34 BW1MCI119 null
	static const float ShotPitchSpeed;
	// BW1WCI 008f3f38 BW1MCI119 null
	static const uint32_t ShotsPerBurst;
	// BW1WCI 008f3f3c BW1MCI119 null
	static const uint32_t ReloadTurns;

	// BW1WCI 0046a3d0 BW1MCI119 0162d660
	Cannon();
	// BW1WCI 0046a4a0 BW1MCI119 0162d370
	Cannon(const MapCoords& coords, const GMultiMapFixedInfo* info, GMobileStaticInfo* ammo_info, float y_angle,
	       float scale);
	// BW1WCI 0046a600 BW1MCI119 0162d1e0
	virtual ~Cannon();
	// BW1WCI 0046a410 BW1MCI119 0162d840
	virtual MESH_LIST GetMesh() const { return info->GetMesh(); }
	// BW1WCI 0046a420 BW1MCI119 0162d8a0
	virtual bool InteractsWithPhysicsObjects() { return false; }
	// BW1WCI 0046a430 BW1MCI119 0162d8f0
	virtual bool32_t CanBecomeAPhysicsObject() { return false; }
	// BW1WCI 0046a440 BW1MCI119 0162d930
	virtual bool IsCannon() { return true; }
	// BW1WCI 0046a450 BW1MCI119 0162d960
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CANNON; }
	// BW1WCI 0046a460 BW1MCI119 0162d9a0
	virtual char* GetDebugText() { return "Cannon:"; }
	// BW1WCI 0046a690 BW1MCI119 0162d0c0
	static Cannon* Create(const MapCoords& coords, const GMultiMapFixedInfo* info, GMobileStaticInfo* ammo_info,
	                      float y_angle, float scale);
	// BW1WCI 0046a6f0 BW1MCI119 0162ce50
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1WCI 0046a980 BW1MCI119 0162cbf0
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1WCI 0046aa10 BW1MCI119 0162ca40
	virtual uint32_t Process();
	// BW1WCI 0046aaf0 BW1MCI119 0162c880
	void Fire();
	// BW1WCI 0046ab90 BW1MCI119 0162c760
	LHPoint GetShotVelocity();
	// BW1WCI 0046ac00 BW1MCI119 0162c5d0
	CannonAmmo* CreateShot();
	// BW1WCI 0046acd0 BW1MCI119 0162c520
	void SetOrientation(float angle, float pitch);
	// BW1WCI 0046ad60 BW1MCI119 0162bfb0
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 0046af70 BW1MCI119 0162bbc0
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 0046b180 BW1MCI119 0162b9e0
	virtual void ResolveLoad();
	// BW1WCI 0046b260 BW1MCI119 null
	static void DrawTargetCross(LHPoint& point);
	// BW1WCI 0046b440 BW1MCI119 0162b440
	virtual void Draw();
	// BW1WCI 0046b830 BW1MCI119 0162b3c0
	float GetBarrelYAngle();
	// BW1WCI 0046b850 BW1MCI119 0162b300
	MapCoords GetBarrelPos();
};
static_assert(sizeof(Cannon) == 0xb0, "Data type is of wrong size");

struct CannonTarget
{
	LH3DSprite* Sprites;
	int         Time;

	// BW1WCI 00cd46dc BW1MCI119 null
	static LH3DMaterial* Material;

	// BW1WCI inlined BW1MCI119 inlined
	CannonTarget();
	// BW1WCI inlined BW1MCI119 inlined
	~CannonTarget();
	// BW1WCI inlined BW1MCI119 inlined
	void Draw(const LHPoint& pos);
};

struct WaterDrop
{
	LHPoint     Pos;
	LHPoint     Velocity;
	float       Life;
	float       Size;
	int         Type;
	LH3DSprite* Sprite;

	// BW1WCI 00cd1ed0 BW1MCI119 null
	static WaterDrop Drops[WATER_DROP_COUNT];
	// BW1WCI 00cd46d4 BW1MCI119 null
	static LH3DMaterial* Material;
	// BW1WCI 00cd46d8 BW1MCI119 null
	static LH3DTexture* Texture;

	// BW1WCI inlined BW1MCI119 0162d7f0
	WaterDrop()
	{
		Life = 0.0f;
		Sprite = NULL;
		Type = 0;
	}
	// BW1WCI 0046bdd0 BW1MCI119 0162a710
	~WaterDrop();
	// BW1WCI inlined BW1MCI119 0162d6f0
	static WaterDrop* Getwd() { return Drops; }
	// BW1WCI 0046ba70 BW1MCI119 inlined
	static void Create(LHPoint pos, LHPoint velocity, float spread, float size, float life, int type);
	// BW1WCI 0046bdf0 BW1MCI119 0162a4d0
	void Draw();
	// BW1WCI 0046bf60 BW1MCI119 0162a3b0
	void Update(float time);
};
static_assert(sizeof(WaterDrop) == 0x28, "Data type is of wrong size");

#endif

#endif /* BW1_DECOMP_CANNON_INCLUDED_H */
