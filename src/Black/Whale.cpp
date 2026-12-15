#include "GameTimeConstants.h"
#include "Whale.h"

#include "ColourConstants.h" /* For White */
#include "Game.h"
#include "Game3DObject.h"
#include "GlobalGameLists.h"
#include "Landscape.h"

#include <Lionhead/LH3DLib/development/ExtraBone.h>  /* For struct ExtraBone */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>   /* For struct LH3DAnim */
#include <Lionhead/LH3DLib/development/LH3DDivers.h> /* For UpdateClippingPlane */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For LH3DMath::GetYAngle */
#include <Lionhead/LH3DLib/development/LH3DMesh.h> /* For class LH3DMesh */
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LH3DLib/development/LHPlane.h>  /* For struct LHPlane */
#include <Lionhead/LH3DLib/development/Water.h>    /* For GWater */

#include <math.h> /* For cos, exp, sin */

#define WHALE_MESH_PACK_INDEX 0x1f
#define WHALE_ANIM_PACK_INDEX 0x81

static const float WHALE_MAP_UNITS_TO_METRES = 10.0f * (1.0f / 65536.0f);
static const float WHALE_SCALE_MULTIPLIER = 2.0f;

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
			circle.Angle = whale->field_0x6c;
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
	field_0x68 = 0;
	field_0x6c = y_angle;
	GGame::g_game->GameLists.whales.AddToFirst(this);
}

void Whale::ToBeDeleted(int)
{
	GGame::g_game->GameLists.whales.Remove(this);
	MobileObject::ToBeDeleted(0);
}

Whale* Whale::Create(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
{
	Whale* whale = NEW(42) Whale(coords, info, parent, y_angle, scale);
	if (whale != NULL)
	{
		whale->CallVirtualFunctionsForCreation(whale->Pos);
	}
	return whale;
}

void Whale::CallVirtualFunctionsForCreation(const MapCoords&)
{
	SetScale(GetScale() * WHALE_SCALE_MULTIPLIER);
	InitialiseIsFixedForMapList();
	Game3dObject = (Game3DObject*)LH3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(WHALE_MESH_PACK_INDEX), NULL, NULL);
	float   y_angle = GetYAngle();
	LHPoint position;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, position);
	if (y_angle != 0.0f)
	{
		Game3dObject->matrix.SetScale(WHALE_SCALE_MULTIPLIER);
		Game3dObject->matrix._41 += position.x;
		Game3dObject->matrix._42 += position.y;
		Game3dObject->matrix._43 += position.z;
		Game3dObject->matrix.RotateY(y_angle);
	}
	else
	{
		Game3dObject->matrix.SetScale(WHALE_SCALE_MULTIPLIER);
		Game3dObject->matrix.PostTranslation(position);
	}
	Game3dObject->scale = WHALE_SCALE_MULTIPLIER;
	Game3dObject->y_angle = y_angle;
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCurrentAnim(LH3DAnim::GetPackedAnim(WHALE_ANIM_PACK_INDEX));
	field_0x68 = 0;
	field_0x6c = 0.0f;
}

void Whale::Draw()
{
	Game3dObject->SetColorSpecular(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS], 0);
	Game3dObject->DrawCutByPlane();
}

void Whale::PreDraw()
{
	long      cycle_time = Game3dObject->GetCurrentCycleTime() + LH3DTech::g_game_time_inc;
	LH3DAnim* anim = Game3dObject->GetCurrentAnim();
	if (anim->Flags & LH3D_ANIM_FLAG_CYCLIC)
	{
		cycle_time %= anim->Duration;
	}
	else if (cycle_time > anim->Duration - 1)
	{
		cycle_time = anim->Duration - 1;
	}
	Game3dObject->SetCurrentCycleTime(cycle_time);

	float heading;
	if (coords == Pos)
	{
		heading = field_0x6c;
	}
	else
	{
		LHPoint travelled;
		travelled.x = Pos.WholeX() * WHALE_MAP_UNITS_TO_METRES - coords.WholeX() * WHALE_MAP_UNITS_TO_METRES;
		travelled.y = 0.0f;
		travelled.z = Pos.WholeZ() * WHALE_MAP_UNITS_TO_METRES - coords.WholeZ() * WHALE_MAP_UNITS_TO_METRES;
		heading = LH3DMath::GetYAngle(&travelled);
	}

	LHPoint previous;
	LHPoint current;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, previous);
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, current);
	float   turn_fraction = GGame::g_game->TurnFraction;
	LHPoint position = previous * (1.0f - turn_fraction) + current * turn_fraction;
	Game3dObject->LH3DObject::SetPosition(position, heading, GetScale());
	field_0x6c = heading;

	LHPlane water_surface(LHPoint(0.0f, -1.0f, 0.0f), 0.0f);
	UpdateClippingPlane(&water_surface);
	Game3dObject->SetColorSpecular(WHALE_UNDERWATER_COLOUR, 0);
	Game3dObject->DrawCutByPlane();

	ExtraBone* bone = (ExtraBone*)Game3dObject->GetMesh()->GetEBoneData();
	LHMatrix   blowhole_matrix = LH3DMesh::g_current_list_matrix[bone->BoneIndex[0]];
	blowhole_matrix.PreMultiply(bone->Matrix[0]);
	StartWhaleRipple(this, blowhole_matrix.GetPos());

	water_surface = LHPlane(LHPoint(0.0f, 1.0f, 0.0f), 0.0f);
	UpdateClippingPlane(&water_surface);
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
