// Native, non-matching implementations of the whale functions that upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GlobalGameLists.h>
#include <Black/Landscape.h>
#include <Black/Whale.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>

// Index of the whale's mesh and animation in the mesh and animation packs.
#define WHALE_MESH_PACK_INDEX 0x1f
#define WHALE_ANIM_PACK_INDEX 0x81

// Whales are drawn this much larger than the scale they were created with.
static const float WHALE_SCALE_MULTIPLIER = 2.0f;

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
