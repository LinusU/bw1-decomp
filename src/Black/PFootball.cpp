#include "GameTimeConstants.h"
#include "PFootball.h"
#include <limits.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "FootballInfo.h"
#include "FootballPositionInfo.h"
#include "Game3DObject.h"
#include "Landscape.h"
#include "MapCoordsMeters.h"
#include "Rand.h"
#include "Town.h"
#include "Utils.h"
#include "Villager.h"

GPFootballInfo         GPFootballInfo::Infos[FOOTBALL_INFO_LAST];
GPFootballPositionInfo GPFootballPositionInfo::Infos[PFOOTBALL_POSITION_INFO_LAST];
LH3DMesh*              PFootball::Mesh;

MESH_LIST GPFootballInfo::GetMesh() const
{
	return Mesh;
}

GBaseInfo* GPFootballInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = ARRAY_SIZE(Infos);
	return Infos;
}

GBaseInfo* GPFootballPositionInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = ARRAY_SIZE(Infos);
	return Infos;
}

#ifndef VERSION_BW1W100
PPlannedFootball::PPlannedFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
                                   float scale, float percent_built)
	: PlannedMultiMapFixed(coords, info, y_angle, scale)
{
	MyTown.Set(town);
	if (MyTown.Get() != NULL)
	{
		MyTown->AddPlanned(this);
	}
}

void PPlannedFootball::ToBeDeleted(bool32_t delete_now)
{
	if (MyTown.Get() != NULL)
	{
		MyTown->RemovePlanned(this);
	}
	PlannedMultiMapFixed::ToBeDeleted(delete_now);
}

const GPFootballInfo* PPlannedFootball::GetInfo()
{
	return (const GPFootballInfo*)info.Get();
}

MultiMapFixed* PPlannedFootball::CreatePlanned(float percent_built)
{
	PFootball* pitch = PFootball::Create(Pos, GetInfo(), MyTown.Get(), GetAngle(), GetScale(), percent_built);
	if (pitch != NULL)
	{
		PostCreatePlanned(*pitch);
		ToBeDeleted(false);
		return pitch;
	}
	return NULL;
}

PFootball::PFootball(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle, float scale,
                     float percent_built)
	: MultiMapFixed(coords, info, y_angle, scale, percent_built, true)
{
	MyTown = town;
	if (town != NULL)
	{
		town->AddStructureToTown(this);
		State = PFOOTBALL_STATE_WAITING;
	}
	if (Mesh == NULL)
	{
		uint32_t length;
		LHFileLength(PFOOTBALL_MESH_PATH, &length);
		void* data = LH3DMem::Alloc(length);
		LHLoadData(PFOOTBALL_MESH_PATH, data, length, NULL);
		Mesh = LH3DMesh::Create(data, false);
		LH3DMem::Free(data);
	}
}

GPlayer* PFootball::GetPlayer()
{
	return NULL;
}

bool32_t PFootball::IsRepaired()
{
	return GetPercentRepaired() >= 1.0f;
}

bool32_t PFootball::IsBuilt()
{
	if ((FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
	{
		return false;
	}
	return GetPercentBuilt() >= 1.0f;
}

MESH_LIST PFootball::GetMesh() const
{
	return info->GetMesh();
}

uint32_t PFootball::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	return 0;
}

PFootball::~PFootball()
{
	if (MyTown.Get() != NULL)
	{
		MyTown->RemoveStructureFromTown(this);
		State = PFOOTBALL_STATE_INACTIVE;
	}
}

PFootball* PFootball::Create(const MapCoords& coords, const GPFootballInfo* info, Town* town, float y_angle,
                             float scale, float percent_built)
{
	PFootball* pitch = NEW(111) PFootball(coords, info, town, y_angle, scale, percent_built);
	if (pitch != NULL)
	{
		pitch->SetScale(1.0f);
		pitch->CallVirtualFunctionsForCreation(coords);
	}
	return pitch;
}

PlannedMultiMapFixed* PFootball::ConvertToPlanned()
{
	PPlannedFootball* planned =
		NEW(126) PPlannedFootball(Pos, (const GPFootballInfo*)GetInfo(), MyTown.Get(), GetYAngle(), GetScale(), -1.0f);
	if (planned != NULL)
	{
		ToBeDeleted(false);
	}
	return planned;
}

int PFootball::AddPlayer(Villager* villager)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		if (Players[i].Get() == villager)
		{
			return i;
		}
		if (Players[i].Get() == NULL)
		{
			Players[i] = villager;
			return i;
		}
	}
	State = PFOOTBALL_STATE_FULL;
	return PFOOTBALL_POSITION_INFO_NONE_FREE;
}

int PFootball::GetPlayerIndex(Villager* villager)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		if (Players[i].Get() == villager)
		{
			return i;
		}
	}
	return PFOOTBALL_POSITION_INFO_NONE_FREE;
}

MapCoords PFootball::GetPlayerStartPos(Villager* villager)
{
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		if (Players[i].Get() == villager)
		{
			return Pos +
			       MapCoords(GPFootballPositionInfo::Infos[i].XOffset, GPFootballPositionInfo::Infos[i].ZOffset, 0.0f);
		}
	}
	return MapCoords((unsigned short)0, (unsigned short)0);
}

MapCoords PFootball::GetSpectatorPos()
{
	float angle = GAME_FLOAT_RAND(209, TWO_PI);
	return GetNearestEdge(angle, 0.0f);
}

bool32_t PFootball::ReadyToStart()
{
	return State == PFOOTBALL_STATE_FULL && BallState == PFOOTBALL_BALL_STATE_READY;
}

bool32_t PFootball::GetEnemyGoal(Villager* villager, uint32_t* distance, long* angle)
{
	int team = GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Team;
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		if (Players[i].Get() != villager)
		{
			int index = GetPlayerIndex(Players[i].Get());
			if ((index == PFOOTBALL_POSITION_INFO_GOAL_1 || index == PFOOTBALL_POSITION_INFO_GOAL_2) &&
			    team != GPFootballPositionInfo::Infos[index].Team)
			{
				MapCoords goal((unsigned short)GPFootballPositionInfo::Infos[index].XOffset,
				               (unsigned short)GPFootballPositionInfo::Infos[index].ZOffset);
				goal += Pos;
				*distance = GUtils::FastDistance(villager->Pos, goal);
				*angle = GUtils::GetAngleFromXZ(villager->Pos, goal) & GAME_ANGLE_MASK;
				return true;
			}
		}
	}
	return false;
}

Villager* PFootball::GetNearestOpponent(Villager* villager, uint32_t* distance)
{
	Villager* best = NULL;
	uint32_t  bestDistance = UINT_MAX;
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		Villager* other = Players[i].Get();
		if (villager != other && GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Team !=
		                             GPFootballPositionInfo::Infos[GetPlayerIndex(other)].Team)
		{
			uint32_t d = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (d < bestDistance)
			{
				bestDistance = d;
				best = other;
			}
		}
	}
	*distance = bestDistance;
	return best;
}

Villager* PFootball::GetNearestTeamMate(Villager* villager, uint32_t* distance)
{
	Villager* best = NULL;
	uint32_t  bestDistance = UINT_MAX;
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		Villager* other = Players[i].Get();
		if (villager != other && GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Team ==
		                             GPFootballPositionInfo::Infos[GetPlayerIndex(other)].Team)
		{
			uint32_t d = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (d < bestDistance)
			{
				bestDistance = d;
				best = other;
			}
		}
	}
	*distance = bestDistance;
	return best;
}

Villager* PFootball::GetFurthestOpponent(Villager* villager, uint32_t* distance)
{
	Villager* best = NULL;
	uint32_t  bestDistance = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		Villager* other = Players[i].Get();
		if (villager != other && GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Team !=
		                             GPFootballPositionInfo::Infos[GetPlayerIndex(other)].Team)
		{
			uint32_t d = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (d > bestDistance)
			{
				bestDistance = d;
				best = other;
			}
		}
	}
	*distance = bestDistance;
	return best;
}

Villager* PFootball::GetFurthestTeamMate(Villager* villager, uint32_t* distance)
{
	Villager* best = NULL;
	uint32_t  bestDistance = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		Villager* other = Players[i].Get();
		if (villager != other && GPFootballPositionInfo::Infos[GetPlayerIndex(villager)].Team ==
		                             GPFootballPositionInfo::Infos[GetPlayerIndex(other)].Team)
		{
			uint32_t d = GUtils::FastDistance(villager->Pos, Players[i]->Pos);
			if (d > bestDistance)
			{
				bestDistance = d;
				best = other;
			}
		}
	}
	*distance = bestDistance;
	return best;
}

void PFootball::Draw()
{
	MultiMapFixed::Draw();
}

void PFootball::SetBall(PBall* ball)
{
	TheBall = ball;
	BallState = PFOOTBALL_BALL_STATE_PRESENT;
}

void PFootball::RemoveBall()
{
	TheBall.Clear();
	BallState = PFOOTBALL_BALL_STATE_MISSING;
}

void PFootball::BallReady()
{
	BallState = PFOOTBALL_BALL_STATE_READY;
}

void PFootball::BallNotReady()
{
	BallState = PFOOTBALL_BALL_STATE_PRESENT;
}

void PFootball::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(Mesh, NULL, NULL);
	float       scale = GetScale();
	float       yAngle = GetYAngle();
	LH3DObject* object = Game3dObject;
	{
		LHPoint point;
		GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
		point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(coords, (unsigned long*)&object->color,
		                                                      (unsigned long*)&object->specular);
		object->LH3DObject::SetPosition(point, yAngle, scale);
	}
	Game3dObject->SetShadowOnTexture(true);
	AllocateMultiChild();
	if (!IsInMagicHand() && !IsUnavailableOrFlying())
	{
		InsertMapObject();
	}
}

void PFootball::Reset()
{
	State = PFOOTBALL_STATE_WAITING;
	BallState = PFOOTBALL_BALL_STATE_MISSING;
	for (uint32_t i = 0; i < ARRAY_SIZE(Players); ++i)
	{
		Players[i].Clear();
	}
}

bool32_t PFootball::AddPlaytimeVillager(Villager* villager)
{
	return villager->CheckPlaytimeAvailableToPlayPFootball();
}
#endif
