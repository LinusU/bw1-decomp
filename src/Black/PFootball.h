#ifndef BW1_DECOMP_P_FOOTBALL_INCLUDED_H
#define BW1_DECOMP_P_FOOTBALL_INCLUDED_H

#include <assert.h>
#include <stdint.h>

#include "MultiMapFixed.h"
#include "PlannedMultiMapFixed.h"

#define PFOOTBALL_MESH_PATH ".\\data\\football.l3d"

class PBall;
class GPFootballInfo;
class GPlayer;
class LHOSFile;
struct LH3DMesh;
struct MapCoords;
class Town;
class Villager;

enum PFOOTBALL_STATE
{
	PFOOTBALL_STATE_INACTIVE,
	PFOOTBALL_STATE_WAITING,
	PFOOTBALL_STATE_FULL,
	PFOOTBALL_STATE_PLAYING
};

enum PFOOTBALL_BALL_STATE
{
	PFOOTBALL_BALL_STATE_MISSING,
	PFOOTBALL_BALL_STATE_PRESENT,
	PFOOTBALL_BALL_STATE_READY
};

class PPlannedFootball : public PlannedMultiMapFixed
{
public:
	LHPTR<Town> MyTown;

	// BW1W120 00643710 BW1M119 null
	PPlannedFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
	                 float percent_built);
	// BW1W120 00643780 BW1M119 null
	virtual void ToBeDeleted(bool32_t delete_now);
	// BW1W120 006437a0 BW1M119 null
	const GPFootballInfo* GetInfo();
	// BW1W120 006437b0 BW1M119 null
	virtual MultiMapFixed* CreatePlanned(float percent_built);
};

class PFootball : public MultiMapFixed
{
public:
	PFOOTBALL_STATE      State;
	PFOOTBALL_BALL_STATE BallState;
	LHPTR<PBall>         TheBall;
	LHPTR<Town>          MyTown;
	LHPTR<Villager>      Players[PFOOTBALL_POSITION_INFO_LAST];
	uint8_t              field_0xb4[8];

	// BW1W120 00d46d78 BW1M119 null
	static LH3DMesh* Mesh;

	// BW1W120 00643820 BW1M119 null
	PFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
	          float percent_built);
	// BW1W120 006438e0 BW1M119 null
	virtual GPlayer* GetPlayer();
	// BW1W120 006438f0 BW1M119 null
	virtual bool32_t IsRepaired();
	// BW1W120 00643910 BW1M119 null
	virtual bool32_t IsBuilt();
	// BW1W120 00643940 BW1M119 null
	virtual MESH_LIST GetMesh() const;
	// BW1W120 00643950 BW1M119 null
	virtual bool32_t IsPlaytimeStructure() { return true; }
	// BW1W120 00643960 BW1M119 null
	virtual bool32_t IsPlaytimeStarted() { return State == PFOOTBALL_STATE_PLAYING; }
	// BW1W120 00643970 BW1M119 null
	virtual void SetTown(Town* town) { MyTown = town; }
	// BW1W120 00643980 BW1M119 null
	virtual uint32_t SaveObject(LHOSFile& file, const MapCoords* coords);
	// BW1W120 006439c0 BW1M119 null
	virtual ~PFootball();
	// BW1W120 006439f0 BW1M119 null
	static PFootball* Create(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
	                         float scale, float percent_built);
	// BW1W120 00643a60 BW1M119 null
	virtual PlannedMultiMapFixed* ConvertToPlanned();
	// BW1W120 00643ad0 BW1M119 null
	int AddPlayer(Villager* villager);
	// BW1W120 00643b10 BW1M119 null
	int GetPlayerIndex(Villager* villager);
	// BW1W120 00643b30 BW1M119 null
	MapCoords GetPlayerStartPos(Villager* villager);
	// BW1W120 00643bd0 BW1M119 null
	MapCoords GetSpectatorPos();
	// BW1W120 00643c10 BW1M119 null
	bool32_t ReadyToStart();
	// BW1W120 00643c30 BW1M119 null
	bool32_t GetEnemyGoal(Villager* villager, uint32_t* distance, long* angle);
	// BW1W120 00643d10 BW1M119 null
	Villager* GetNearestOpponent(Villager* villager, uint32_t* distance);
	// BW1W120 00643dc0 BW1M119 null
	Villager* GetNearestTeamMate(Villager* villager, uint32_t* distance);
	// BW1W120 00643e70 BW1M119 null
	Villager* GetFurthestOpponent(Villager* villager, uint32_t* distance);
	// BW1W120 00643f20 BW1M119 null
	Villager* GetFurthestTeamMate(Villager* villager, uint32_t* distance);
	// BW1W120 00643fd0 BW1M119 null
	virtual void Draw();
	// BW1W120 00643fe0 BW1M119 null
	void SetBall(PBall* ball);
	// BW1W120 00644000 BW1M119 null
	void RemoveBall();
	// BW1W120 00644010 BW1M119 null
	void BallReady();
	// BW1W120 00644020 BW1M119 null
	void BallNotReady();
	// BW1W120 00644030 BW1M119 null
	virtual void CallVirtualFunctionsForCreation(const MapCoords& coords);
	// BW1W120 006441d0 BW1M119 null
	void Reset();
	// BW1W120 00644200 BW1M119 null
	virtual bool32_t AddPlaytimeVillager(Villager* villager);
};

#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
static_assert(sizeof(PPlannedFootball) == 0x4c, "Data type is of wrong size");
static_assert(sizeof(PFootball) == 0xbc, "Data type is of wrong size");
#endif

#endif
