// Native, non-matching implementations of the TownSpellIcon functions that upstream has not decompiled yet.
#include <Black/TownSpellIcon.h>

#include <Black/Game3DObject.h>
#include <Black/GameOSFile.h>
#include <Black/Landscape.h>
#include <Black/TownCentre.h>
#include <Black/WorshipSite.h>
#include <Black/WorshipSpellIcon.h>

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>

// BW1W120 007490e0 BW1M119 01569b20
bool32_t TownCentreSpellIcon::Load(GameOSFile& file)
{
	if (!TownSpellIcon::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&Centre);
	file.ReadArray(PowerUpEnabled);
	return true;
}

// BW1W120 00748ff0 BW1M119 01569dd0
bool32_t TownCentreSpellIcon::Save(GameOSFile& file)
{
	if (!TownSpellIcon::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)Centre.Get());
	file.WriteArray(PowerUpEnabled, POWER_UP_TYPE_LAST);
	return true;
}

// BW1W120 00748c80 BW1M119 0156a780
void TownCentreSpellIcon::ToBeDeleted(int delete_now)
{
	if (Centre.Get() != NULL)
	{
		Centre->RemoveSpellFromArray(this);
		Centre = NULL;
	}
	TownSpellIcon::ToBeDeleted(delete_now);
}

// BW1W120 00748f30 BW1M119 0156a150
WorshipSpellIcon* TownSpellIcon::GetWorshipSpellIcon()
{
	WorshipSite* site = GetWorshipSite();
	if (site != NULL)
	{
		return site->GetSpellIconFromSpellSeedInfo(seed_info.Get());
	}
	return NULL;
}

// BW1W120 00748e90 BW1M119 0156a3d0
int TownCentreSpellIcon::GetSpellIconPlacementIndex()
{
	if (Centre.Get() != NULL)
	{
		return Centre->GetSpellIconIndex(this);
	}
	return 0;
}

// BW1W120 00748d20 BW1M119 0156a460
void TownCentreSpellIcon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetShadowOnTexture(false);
	float   scale = GetScale();
	float   y_angle = GetYAngle();
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
	LHMatrix& matrix = Game3dObject->matrix;
	if (scale != 1.0f)
	{
		matrix.SetScale(scale);
		matrix.PostTranslation(point);
	}
	else
	{
		matrix.Translation(point);
	}
	if (y_angle != 0.0f)
	{
		matrix.RotateY(y_angle);
	}
	Game3dObject->scale = scale;
	Game3dObject->y_angle = y_angle;
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(info->GetMesh()), NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Create3DSpellObject();
	UpdateGraphicWithPULevels();
}
