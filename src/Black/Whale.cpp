#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include "GameTimeConstants.h"
#include "Whale.h"

#include "Game.h"         /* For GGame::g_game */
#include "Game3DObject.h" /* For class Game3DObject */
#include "Landscape.h"    /* For GLandscape */
#include "GlobalGameLists.h"

#include <Lionhead/LH3DLib/development/ExtraBone.h>  /* For struct ExtraBone */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For UpdateClippingPlane */
#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For struct LandCell */
#include <Lionhead/LH3DLib/development/LH3DMath.h>   /* For LH3DMath::GetYAngle */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>   /* For struct LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h>   /* For LH3DTech::GetGameTimeInc */
#include <Lionhead/LH3DLib/development/LHPlane.h>    /* For struct LHPlane */
#include <Lionhead/LH3DLib/development/Water.h>      /* For GWater */
#include <Lionhead/LHLib/ver5.0/LHWin.h>             /* For NEW */
#include <math.h>                                    /* For cos, exp, sin */

#define WHALE_MESH_PACK_INDEX 0x1f
#define WHALE_ANIM_PACK_INDEX 0x81

#define WHALE_UNDERWATER_COLOUR 0xff303070

#define WHALE_RIPPLE_INTERVAL 50

static const float WHALE_RIPPLE_GROWTH = 10.0f;
static const float WHALE_RIPPLE_SIZE = 1.0f;
static const float WHALE_RIPPLE_ASPECT = 0.5f;
static const float WHALE_RIPPLE_AGE_SPEED = 0.5f;
static const long  WHALE_RIPPLE_FRAME = 0x31;
static const long  WHALE_RIPPLE_COLOUR = 0x90ffffff;

static const float WIND_RAIN_CENTRE = 0.5f;
static const float WIND_RAIN_SPREAD = 5.0f;

// BW1W120 00dcb984
static int g_whale_ripple_timer;

static void StartWhaleRipple(const Whale* whale, const LHPoint& blowhole)
{
	if (g_whale_ripple_timer > WHALE_RIPPLE_INTERVAL)
	{
		g_whale_ripple_timer %= WHALE_RIPPLE_INTERVAL;
		for (int i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			GWater::Circle& circle = GWater::g_circle[i];
			if (circle.IsValid())
			{
				continue;
			}
			circle.SetValid(true);
			circle.Pos = LHPoint(blowhole.x, 0.0f, blowhole.z);
			circle.Age = 0;
			circle.Growth = WHALE_RIPPLE_GROWTH;
			circle.Angle = whale->Heading;
			circle.Size = WHALE_RIPPLE_SIZE;
			circle.Aspect = WHALE_RIPPLE_ASPECT;
			circle.AgeSpeed = WHALE_RIPPLE_AGE_SPEED;
			circle.Frame = WHALE_RIPPLE_FRAME;
			circle.Colour = WHALE_RIPPLE_COLOUR;
			GWater::g_count_activated_circle++;
			break;
		}
	}
	g_whale_ripple_timer += GGame::g_game->RenderTimeInc;
}

WindInfo::WindInfo() : X(0.0f), Z(0.0f), Angle(0.0f) {}

void WindInfo::Init() {}

void WindInfo::Process(float base_speed, float extra_speed, float rain)
{
	double deviation = (rain - WIND_RAIN_CENTRE) * WIND_RAIN_SPREAD;
	float  calm = (float)(long)exp(-deviation * deviation);
	float  cos_angle = cos(Angle);
	float  sin_angle = sin(Angle);
	float  base_x = base_speed * cos_angle;
	float  base_z = base_speed * sin_angle;
	float  extra_x = cos_angle * extra_speed;
	float  extra_z = sin_angle * extra_speed;
	X = extra_x - (extra_x - base_x) * calm + base_x;
	Z = extra_z - (extra_z - base_z) * calm + base_z;
}

Whale::Whale(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	Heading = y_angle;
	Speed = 0.0f;
	GGame::g_game->GameLists.whales.AddToFirst(this);
}

static const float WHALE_MAP_UNITS_TO_METRES = 10.0f * (1.0f / 65536.0f);
static const float WHALE_SCALE_MULTIPLIER = 2.0f;

void Whale::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.whales.Remove(this);
	MobileObject::ToBeDeleted(false);
}

Whale* Whale::Create(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
{
	Whale* whale = NEW(42) Whale(coords, info, parent, y_angle, scale);
	if (whale != NULL)
	{
		whale->CallVirtualFunctionsForCreation(*(const MapCoords*)NULL);
	}
	return whale;
}

void Whale::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	SetScale(GetScale() * WHALE_SCALE);
	InitialiseIsFixedForMapList();
	Game3dObject = (Game3DObject*)LH3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_SHARK_BONED), NULL, NULL);
	SetPositionOnMap(Game3dObject, Pos, GetYAngle(), WHALE_SCALE);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_SHARK_BONED_SWIM));
	Speed = 0.0f;
	Heading = 0.0f;
}

void Whale::Draw()
{
	Game3dObject->SetColorSpecular(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS], 0);
	Game3dObject->DrawCutByPlane();
}

void Whale::PreDraw()
{
	long      inc = LH3DTech::GetGameTimeInc();
	long      frame = Game3dObject->GetCurrentCycleTime();
	LH3DAnim* anim = Game3dObject->GetCurrentAnim();
	Game3dObject->SetCurrentCycleTime(anim->IsCyclic() ? (inc + frame) % anim->Duration
	                                                   : min(anim->Duration - 1, inc + frame));

	float angle;
	if (coords == Pos)
	{
		angle = Heading;
	}
	else
	{
		LHPoint delta(Pos.MetersX() - coords.MetersX(), 0.0f, Pos.MetersZ() - coords.MetersZ());
		angle = LH3DMath::GetYAngle(&delta);
	}

	LHPoint from;
	LHPoint to;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, from);
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, to);
	float   fraction = GGame::g_game->TurnFraction;
	LHPoint pos = from * (1.0f - fraction) + to * fraction;
	((LH3DObject*)Game3dObject)->SetPosition(pos, angle, GetScale());
	Heading = angle;

	LHPlane plane;
	plane.Normal.Set(0.0f, -1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
	Game3DObject* object = Game3dObject;
	object->SetColorSpecular(WHALE_COLOUR, 0);
	object->DrawCutByPlane();
	ExtraBone* bones = (ExtraBone*)object->GetMesh()->GetEBoneData();
	LHMatrix   matrix = LH3DMesh::GetListMatrix()[bones->BoneIndex[0]];
	matrix.PreMultiply(bones->Matrix[0]);
	LHPoint spray = matrix.GetPos();
	Spray(&spray);
	plane.Normal.Set(0.0f, 1.0f, 0.0f);
	plane.Distance = 0.0f;
	UpdateClippingPlane(&plane);
}

void Whale::PreDrawAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->PreDraw();
	}
}

void Whale::ProcessAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->Process();
	}
}

void Whale::Spray(LHPoint* pos)
{
	static long sprayTimer = 0;
	if (sprayTimer > WHALE_SPRAY_INTERVAL)
	{
		sprayTimer %= WHALE_SPRAY_INTERVAL;
		LHPoint start = *pos;
		start.y = 0.0f;
		float angle = Heading;
		for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
		{
			if (!GWater::g_circle[i].IsValid())
			{
				GWater::g_circle[i].SetValid(true);
				GWater::g_circle[i].Pos.Set(start);
				GWater::g_circle[i].Growth = WHALE_SPRAY_GROWTH;
				GWater::g_circle[i].Age = 0;
				GWater::g_circle[i].Size = 1.0f;
				GWater::g_circle[i].Aspect = WHALE_SPRAY_ASPECT;
				GWater::g_circle[i].Frame = WHALE_SPRAY_FRAME;
				GWater::g_circle[i].Angle = angle;
				GWater::g_circle[i].Colour = WHALE_SPRAY_COLOUR;
				GWater::g_circle[i].AgeSpeed = WHALE_SPRAY_AGE_SPEED;
				GWater::g_count_activated_circle++;
				break;
			}
		}
	}
	sprayTimer += GGame::g_game->RenderTimeInc;
}

uint32_t Whale::Process()
{
	coords = Pos;
	return true;
}

void Whale::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Whale::Load(GameOSFile& file)
{
	return MobileObject::Load(file) != false;
}

bool32_t Whale::Save(GameOSFile& file)
{
	return MobileObject::Save(file) != false;
}
