#include <re_common.h> /* For ARRAY_SIZE */

#include "GameTimeConstants.h"
#include "TownSpellIcon.h"

#include "Game.h"             /* For class GGame */
#include "GameOSFile.h"       /* For class GameOSFile */
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */
#include "Town.h"             /* For class Town */

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>

#include "Game3DObject.h"
#include "Landscape.h"
#include "TownCentre.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"

TownSpellIcon::~TownSpellIcon() {}

void TownSpellIcon::ToBeDeleted(int delete_now)
{
	if (GetTown())
	{
		GetTown()->RemoveSpellIcon(this);
		town = NULL;
	}
	SpellIcon::ToBeDeleted(delete_now);
}

GPlayer* TownSpellIcon::GetPlayer()
{
	if (GetTown())
	{
		return GetTown()->GetPlayer();
	}
	return NULL;
}

uint32_t TownSpellIcon::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 1;
}

WorshipSite* TownSpellIcon::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

bool32_t TownSpellIcon::Save(GameOSFile& file)
{
	if (SpellIcon::Save(file))
	{
		file.WritePtr(town.Get());
		return true;
	}
	return false;
}

bool32_t TownSpellIcon::Load(GameOSFile& file)
{
	if (SpellIcon::Load(file))
	{
		file.ReadPtr((GameThing**)&town);
		return true;
	}
	return false;
}

TownCentreSpellIcon::~TownCentreSpellIcon() {}

void TownCentreSpellIcon::SetToZero()
{
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		PowerUpEnabled[i] = 0;
	}
}

void TownCentreSpellIcon::SetPULevel(POWER_UP_TYPE power_up_type, bool enabled)
{
	PowerUpEnabled[power_up_type] = enabled;
	UpdateGraphicWithPULevels();
}

void TownCentreSpellIcon::UpdateGraphicWithPULevels()
{
	POWER_UP_TYPE level = POWER_UP_TYPE_NONE;
	for (int i = 0; i < POWER_UP_TYPE_LAST; i++)
	{
		if (PowerUpEnabled[i])
		{
			level = (POWER_UP_TYPE)i;
		}
	}
	if (graphic.Get())
	{
		graphic.Get()->SetPowerUpType(level);
	}
}

void TownCentreSpellIcon::ToBeDeleted(int delete_now)
{
	if (Centre.Get() != NULL)
	{
		Centre->RemoveSpellFromArray(this);
		Centre = NULL;
	}
	TownSpellIcon::ToBeDeleted(delete_now);
}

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

int TownCentreSpellIcon::GetSpellIconPlacementIndex()
{
	if (Centre.Get() != NULL)
	{
		return Centre->GetSpellIconIndex(this);
	}
	return 0;
}

WorshipSpellIcon* TownSpellIcon::GetWorshipSpellIcon()
{
	WorshipSite* site = GetWorshipSite();
	if (site != NULL)
	{
		return site->GetSpellIconFromSpellSeedInfo(seed_info.Get());
	}
	return NULL;
}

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
