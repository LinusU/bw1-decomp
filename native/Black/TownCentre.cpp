// Native implementation of the town centre construction that upstream has not decompiled yet.
#include <Black/GameOSFile.h>
#include <Black/TownCentre.h>

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/BuildingSite.h>
#include <Black/Scaffold.h>
#include <Black/GJUtils.h>
#include <Black/PSysGlobal.h>
#include <Black/SpellSeedInfo.h>
#include <Black/AbodeInfo.h>
#include <Black/TotemStatue.h>
#include <Black/TownSpellIcon.h>
#include <Black/Town.h>
#include <Black/WorshipSite.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>

static const uint32_t TOWN_CENTRE_SPECIAL_POS_TOTEM = 6;

// The door lies this far from the centre of the model, in the model's own space.
static const float TOWN_CENTRE_DOOR_OFFSET_X = 2.0f;
static const float TOWN_CENTRE_DOOR_OFFSET_Z = -12.0f;

// BW1W120 00743b10 BW1M119 01565160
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

// BW1W120 00743a60 BW1M119 01565270
TownCentre::TownCentre(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                       float food, int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	totem_statue = NULL;
	SetToZero();
	GGame::g_game->GameLists.TownCentres.Add(this);
}

// BW1W120 00743cf0 BW1M119 01564b10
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

// BW1W120 00743c90 BW1M119 01564c70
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

// BW1W120 00743da0 BW1M119 015649b0
bool TownCentre::CreateTotemIfNecessary()
{
	if (town.Get() != NULL && town.Get()->IsAvailable() && totem_statue.Get() == NULL && IsBuilt())
	{
		totem_statue = TotemStatue::Create(this);
	}
	return totem_statue.Get() != NULL;
}

// BW1W120 00743f20 BW1M119 015646c0
MapCoords* TownCentre::GetTotemPos(MapCoords* coords)
{
	MapCoords pos;
	pos.Clear();
	GetSpecialPos(TOWN_CENTRE_SPECIAL_POS_TOTEM, &pos);
	*coords = pos;
	return coords;
}

// BW1W120 00743e80 BW1M119 01564790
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
	for (int magic = 0; magic < MAGIC_TYPE_LAST; magic++)
	{
		if (owner->IsMagicTypeHeld((MAGIC_TYPE)magic))
		{
			SPELL_SEED_TYPE seed = GSpellSeedInfo::GetFirstSpellSeedForMagicType((MAGIC_TYPE)magic);
			AddSpell(seed);
			POWER_UP_TYPE power_up = GSpellSeedInfo::GetInfo()[seed].GetPowerUpFromMagicType((MAGIC_TYPE)magic);
			if (power_up != -1)
			{
				AddPowerUp(seed, power_up);
			}
		}
	}
	WorshipSite* worship_site = owner->GetWorshipSite();
	if (worship_site != NULL)
	{
		worship_site->AddTownSpells(owner);
	}
	CreatePSys();
}

// BW1W120 00744940 BW1M119 015630a0
MapCoords TownCentre::GetDoorPos()
{
	return MapCoords(Game3dObject->matrix * LHPoint(TOWN_CENTRE_DOOR_OFFSET_X, 0.0f, TOWN_CENTRE_DOOR_OFFSET_Z));
}

// BW1W120 00743df0 BW1M119 01072f00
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

// BW1W120 007447f0 BW1M119 01071250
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

// BW1W120 00744830 BW1M119 01563410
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

// BW1W120 00744880 BW1M119 01563370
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

// BW1W120 007448c0 BW1M119 015632f0
void TownCentre::ResolveLoad()
{
	Object::ResolveLoad();
	if (IsFunctional())
	{
		CreatePSys();
	}
}

// BW1W120 00743b40 BW1M119 01565000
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

// BW1W120 00743be0 BW1M119 01564da0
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

// BW1W120 00743ae0 BW1M119 015651c0
TownCentre::~TownCentre()
{
	if (GameObject != NULL)
	{
		GameObject->Release();
		GameObject = NULL;
	}
}
