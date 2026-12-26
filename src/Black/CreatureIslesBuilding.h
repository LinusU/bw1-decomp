#ifndef BW1_DECOMP_CREATURE_ISLES_BUILDING_INCLUDED_H
#define BW1_DECOMP_CREATURE_ISLES_BUILDING_INCLUDED_H

#ifdef VERSION_BW1WCI

#include <assert.h>

#include <chlasm/Enum.h>

#include "Feature.h"

#define DOJO_TOTEM_COUNT        18
#define DOJO_TOTEM_RING_RADIUS  65.0f
#define DOJO_TOTEM_RISE_TIME_MS 3000.0f
#define DOJO_TOTEM_START        0.0001f
#define DOJO_TOTEM_HEIGHT       4.0f
#define DOJO_TOTEM_TRAVEL       11.0f
#define DOJO_TOTEM_ROUTE_RADIUS 6.0f
#define DOJO_GATE_HALF_WIDTH    15.32f
#define DOJO_GATE_DISTANCE      94.0f
#define DOJO_FRONT_DISTANCE     110.0f
#define DOJO_FRONT_RADIUS       32.0f
#define DOJO_MIDDLE_DISTANCE    145.8f
#define DOJO_REAR_DISTANCE      185.7f
#define DOJO_BUILDING_RADIUS    46.0f
#define DOJO_EXCLUSION_DISTANCE 155.0f
#define DOJO_EXCLUSION_RADIUS   102.0f
#define DOJO_EXCLUSION_HEIGHT   60.0f

#define STADIUM_EXCLUSION_RADIUS           111.0f
#define STADIUM_EXCLUSION_HEIGHT           80.0f
#define STADIUM_WALL_SEGMENTS              32
#define STADIUM_WALL_RADIUS                30.0f
#define STADIUM_HALF_WIDTH                 120.0f
#define STADIUM_HALF_LENGTH                100.0f
#define STADIUM_CENTRE_Z                   5.0f
#define STADIUM_DIVIDER_SEGMENTS           10
#define STADIUM_DIVIDER_RADIUS             8.0f
#define STADIUM_DIVIDER_STEP               11.0f
#define STADIUM_DIVIDER_START_Z            (-50.0f)
#define STADIUM_ENTRANCE_RADIUS            22.8f
#define CREATURE_ISLES_BUILDING_IMPORTANCE 1000.0f

class GCreatureIslesBuldingsInfo;
struct CameraExclusion;
struct MapCoords;

class CreatureIslesBuilding : public Feature
{
public:
	CreatureIslesBuilding* Next;
	float                  TotemHeight[DOJO_TOTEM_COUNT];
	CameraExclusion*       Exclusion;

	// BW1WCI 00cfa2f8 BW1MCI119 null
	static CreatureIslesBuilding* First;
	// BW1WCI 00cfa2f4 BW1MCI119 null
	static LH3DObject* Totem;
	// BW1WCI 00a4d66c BW1MCI119 null
	static MESH_LIST TotemMeshes[DOJO_TOTEM_COUNT];

	// BW1WCI 004ddb40 BW1MCI119 0162a190
	CreatureIslesBuilding();
	// BW1WCI 004ddb80 BW1MCI119 01628340
	virtual void Draw() {}
	// BW1WCI 004ddb90 BW1MCI119 01628380
	virtual uint32_t GetSaveType() { return GAME_THING_TYPE_CREATURE_ISLES_BUILDING; }
	// BW1WCI 004ddba0 BW1MCI119 016283d0
	virtual char* GetDebugText() { return "CreatureIslesBuilding:"; }
	// BW1WCI 004ddbe0 BW1MCI119 0162a0a0
	CreatureIslesBuilding(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info, float y_angle, float scale);
	// BW1WCI 004ddc40 BW1MCI119 01629fa0
	virtual ~CreatureIslesBuilding();
	// BW1WCI 004ddc80 BW1MCI119 01629e70
	static CreatureIslesBuilding* Create(const MapCoords& coords, const GCreatureIslesBuldingsInfo* info, float y_angle,
	                                     float scale);
	// BW1WCI 004ddce0 BW1MCI119 01629c50
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1WCI 004dde40 BW1MCI119 01629aa0
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* origin);
	// BW1WCI 004ddf40 BW1MCI119 01629a10
	static void DrawAll();
	// BW1WCI 004ddf60 BW1MCI119 016295f0
	virtual void Draw2();
	// BW1WCI 004de230 BW1MCI119 01628ef0
	virtual void AddToRoutePlan(RPHolder* holder, Creature* creature, bool32_t update,
	                            void(__cdecl* add_function)(intptr_t object_id, Point2D position, float radius,
	                                                        bool32_t update));
	// BW1WCI 004de7f0 BW1MCI119 01628c50
	static CREATURE_ISLES_BUILDINGS_INFO GetInfoFromText(char* text);
	// BW1WCI 004de840 BW1MCI119 016289a0
	virtual bool32_t Load(GameOSFile& file);
	// BW1WCI 004de910 BW1MCI119 01628740
	virtual bool32_t Save(GameOSFile& file);
	// BW1WCI 004de9f0 BW1MCI119 01628700
	virtual LH3DObject::ObjectType Get3DType();
	// BW1WCI 004dea00 BW1MCI119 01628640
	bool32_t IsDojo();
	// BW1WCI 004dea40 BW1MCI119 01628580
	bool32_t IsStadium();
	// BW1WCI 004dea80 BW1MCI119 01628510
	virtual void RaiseTotem(long index);
	// BW1WCI 004deab0 BW1MCI119 016284c0
	virtual SCRIPT_OBJECT_TYPE GetScriptObjectType();
	// BW1WCI 004deac0 BW1MCI119 01628420
	virtual void ToBeDeleted(bool32_t delete_now);
};

static_assert(sizeof(CreatureIslesBuilding) == 0xcc, "CreatureIslesBuilding size is incorrect");

#endif

#endif
