// Native, non-matching implementations of the whale functions that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GlobalGameLists.h>
#include <Black/Landscape.h>
#include <Black/Whale.h>
#include <Lionhead/LH3DLib/development/ExtraBone.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DDivers.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHPlane.h>
#include <Lionhead/LH3DLib/development/Water.h>

// Index of the whale's mesh and animation in the mesh and animation packs.
#define WHALE_MESH_PACK_INDEX 0x1f
#define WHALE_ANIM_PACK_INDEX 0x81

// How far a whale travels, in metres, for each unit of map coordinate.
static const float WHALE_MAP_UNITS_TO_METRES = 10.0f * (1.0f / 65536.0f);

// Whales are drawn this much larger than the scale they were created with.
static const float WHALE_SCALE_MULTIPLIER = 2.0f;

// The part of a whale that is under the water is drawn in this colour.
#define WHALE_UNDERWATER_COLOUR 0xff303070

// A ripple is started at the whale's blowhole this often, in milliseconds.
#define WHALE_RIPPLE_INTERVAL 50

// How the ripple a whale makes looks.
static const float WHALE_RIPPLE_GROWTH = 10.0f;
static const float WHALE_RIPPLE_SIZE = 1.0f;
static const float WHALE_RIPPLE_ASPECT = 0.5f;
static const float WHALE_RIPPLE_AGE_SPEED = 0.5f;
static const long  WHALE_RIPPLE_FRAME = 0x31;
static const long  WHALE_RIPPLE_COLOUR = 0x90ffffff;

// BW1W120 00dcb984 BW1M119 inlined
static int g_whale_ripple_timer;

// BW1W120 00775170 BW1M119 inlined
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

// BW1W120 00774ba0 BW1M119 inlined
Whale::Whale(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	field_0x68 = 0;
	field_0x6c = y_angle;
	GGame::g_game->GameLists.whales.AddToFirst(this);
}

// BW1W120 00774c50 BW1M119 01168ea0
Whale* Whale::Create(const MapCoords& coords, const GMobileObjectInfo* info, Object* parent, float y_angle, float scale)
{
	Whale* whale = NEW(42) Whale(coords, info, parent, y_angle, scale);
	if (whale != NULL)
	{
		whale->CallVirtualFunctionsForCreation(whale->Pos);
	}
	return whale;
}

// BW1W120 00774c00 BW1M119 01168fc0
void Whale::ToBeDeleted(int)
{
	GGame::g_game->GameLists.whales.Remove(this);
	MobileObject::ToBeDeleted(0);
}

// BW1W120 00774ca0 BW1M119 01168cd0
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

// BW1W120 00774e10 BW1M119 01168c50
void Whale::Draw()
{
	Game3dObject->SetColorSpecular(LandCell::g_darkness_to_color[LAND_CELL_MAX_DARKNESS], 0);
	Game3dObject->DrawCutByPlane();
}

// BW1W120 00775280 BW1M119 01168370
uint32_t Whale::Process()
{
	coords = Pos;
	return true;
}

// BW1W120 00775140 BW1M119 01090cd0
void Whale::ProcessAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->Process();
	}
}

// BW1W120 00775120 BW1M119 01091d60
void Whale::PreDrawAll()
{
	for (Whale* whale = GGame::g_game->GameLists.whales.Get(); whale != NULL; whale = whale->next.Get())
	{
		whale->PreDraw();
	}
}

// BW1W120 00774e30 BW1M119 01168680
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
