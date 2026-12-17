#include "GameTimeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include "TownCentre.h"

#include "SpellSeedInfo.h"
#include "TotemStatue.h"
#include "Town.h"
#include "TownSpellIcon.h" /* For TownCentreSpellIcon */
#include "WorshipSite.h"
#include "AbodeInfo.h"
#include "BuildingSite.h"
#include "GJUtils.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "PSysGlobal.h"
#include "Scaffold.h"

#define TOWN_CENTRE_SPECIAL_POS_TOTEM 6
#define TOWN_CENTRE_DOOR_OFFSET_X     2.0f
#define TOWN_CENTRE_DOOR_OFFSET_Z     (-12.0f)

bool TownCentre::InteractsWithPhysicsObjects()
{
	return true;
}

void TownCentre::AddToPlayer()
{
	if (totem_statue.Get() != NULL)
	{
		totem_statue.Get()->AddToPlayer();
	}
}

int TownCentre::GetSpellIconIndex(SpellIcon* icon)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icons[i] == icon)
		{
			return i;
		}
	}
	return 0;
}

void TownCentre::RemoveSpellFromArray(TownCentreSpellIcon* icon)
{
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		if (icon == icons[i])
		{
			icons[i] = NULL;
		}
	}
}

void TownCentre::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	Abode::ReactToPhysicsImpact(physics_object, transferred_damage);
}

MapCoords TownCentre::GetArrivePos()
{
	return Pos;
}

TownCentre::TownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	totem_statue = NULL;
	SetToZero();
	GGame::g_game->GameLists.TownCentres.Add(this);
}

TownCentre::~TownCentre()
{
	if (GameObject != NULL)
	{
		GameObject->Release();
		GameObject = NULL;
	}
}

void TownCentre::SetToZero()
{
	GameObject = NULL;
	psys = NULL;
	totem_statue = NULL;
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		icons[i] = NULL;
	}
}

void TownCentre::ToBeDeleted(int delete_now)
{
	delete psys;
	psys = NULL;
	DeleteDependancys();
	if (totem_statue.Get() != NULL)
	{
		totem_statue->ToBeDeleted(delete_now);
	}
	GGame::g_game->GameLists.TownCentres.Remove(this);
	Abode::ToBeDeleted(delete_now);
}

void TownCentre::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		Abode* replacement = NULL;
		if (GetTown()->town_centre == this)
		{
			for (replacement = GetTown()->AbodeList.Get(); replacement != NULL; replacement = replacement->next)
			{
				if (replacement->GetInfo()->AbodeType == ABODE_TYPE_TOWN_CENTRE && replacement->IsFunctional() &&
				    this != replacement)
				{
					break;
				}
			}
		}
		GetTown()->town_centre = (TownCentre*)replacement;
	}
	for (int i = 0; i < MAX_TOWN_CENTRE_SPELLS; i++)
	{
		TownCentreSpellIcon* icon = icons[i];
		if (icon != NULL)
		{
			icons[i] = NULL;
			icon->Centre = NULL;
			if (icon->IsAvailable())
			{
				icon->ToBeDeleted(false);
			}
		}
	}
	Abode::DeleteDependancys();
}

TownCentre* TownCentre::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                               float food, int wood)
{
	TownCentre* town_centre = NEW(124) TownCentre(coords, info, town, y_angle, scale, food, wood);
	if (town_centre != NULL)
	{
		town_centre->CallVirtualFunctionsForCreation(town_centre->Pos);
	}
	return town_centre;
}

void TownCentre::CallVirtualFunctionsForCreation(const MapCoords&)
{
	Abode::CallVirtualFunctionsForCreation(Pos);
	Game3dObject->UpdateMelting();
	GameObject = LH3DObject::Create(LH3DObject::STATIC);
	GameObject->SetMesh(LH3DMesh::GetPackedMesh(PSysGlobal::TownCentreBeamMesh), NULL, NULL);
	MaterialProperties props;
	props.Additive = true;
	props.AlphaBlend = false;
	props.cull = false;
	props.ApplyToMesh = true;
	props.Transparent = true;
	GJUtils::SetMaterialProperties(GameObject->GetMesh(), props);
	GameObject->SetDisappear(false);
}

bool TownCentre::CreateTotemIfNecessary()
{
	if (town.Get() != NULL && town.Get()->IsAvailable() && totem_statue.Get() == NULL && IsBuilt())
	{
		totem_statue = TotemStatue::Create(this);
	}
	return totem_statue.Get() != NULL;
}

uint32_t TownCentre::Process()
{
	Abode::Process();
	if (totem_statue.Get() != NULL)
	{
		totem_statue->Process();
	}
	Town* town = GetTown();
	if (town != NULL && town->ZeroBaseInfluence != 0)
	{
		bool scaffold_placeable = false;
		if (building_site != NULL)
		{
			LHLinkedNode<Scaffold*>* node = building_site->ScaffoldList.GetStart();
			if (node != NULL && node->payload != NULL)
			{
				scaffold_placeable = node->payload->ValidForPlaceInHand(NULL) == 1;
			}
		}
		if (!scaffold_placeable)
		{
			town->ZeroBaseInfluence = 0;
			GGame::g_game->ForceNeedUpdateInfluence();
		}
	}
	return true;
}

void TownCentre::MakeFunctional()
{
	Abode::MakeFunctional();
	Town* owner = GetTown();
	if (owner == NULL)
	{
		return;
	}
	CreateTotemIfNecessary();
	if (owner->town_centre == NULL)
	{
		owner->town_centre = this;
	}
	for (int magic = MAGIC_TYPE_NONE; magic < MAGIC_TYPE_LAST; magic++)
	{
		if (owner->IsMagicTypeHeld((MAGIC_TYPE)magic))
		{
			SPELL_SEED_TYPE seed = GSpellSeedInfo::GetFirstSpellSeedForMagicType((MAGIC_TYPE)magic);
			AddSpell(seed);
			POWER_UP_TYPE powerUp = GSpellSeedInfo::GetInfo()[seed].GetPowerUpFromMagicType((MAGIC_TYPE)magic);
			if (powerUp != POWER_UP_TYPE_NONE)
			{
				AddPowerUp(seed, powerUp);
			}
		}
	}
	WorshipSite* worshipSite = owner->GetWorshipSite();
	if (worshipSite != NULL)
	{
		worshipSite->AddTownSpells(owner);
	}
	CreatePSys();
}

MapCoords* TownCentre::GetTotemPos(MapCoords* coords)
{
	MapCoords pos;
	pos.Clear();
	GetSpecialPos(TOWN_CENTRE_SPECIAL_POS_TOTEM, &pos);
	*coords = pos;
	return coords;
}

void TownCentre::DrawAll()
{
	for (LHLinkedNode<TownCentre*>* node = GGame::g_game->GameLists.TownCentres.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		TownCentre* centre = node->payload;
		if (centre->IsAvailable())
		{
			centre->ProcessPSys();
			centre->DrawPSys();
		}
	}
}

bool32_t TownCentre::Save(GameOSFile& file)
{
	if (!Abode::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)totem_statue.Get());
	file.WritePtrArray((GameThing**)icons, MAX_TOWN_CENTRE_SPELLS);
	return true;
}

bool32_t TownCentre::Load(GameOSFile& file)
{
	if (!Abode::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&totem_statue);
	file.ReadPtrArray((GameThing**)icons);
	return true;
}

void TownCentre::ResolveLoad()
{
	Object::ResolveLoad();
	if (IsFunctional())
	{
		CreatePSys();
	}
}

MapCoords TownCentre::GetDoorPos()
{
	return MapCoords(Game3dObject->matrix * LHPoint(TOWN_CENTRE_DOOR_OFFSET_X, 0.0f, TOWN_CENTRE_DOOR_OFFSET_Z));
}
