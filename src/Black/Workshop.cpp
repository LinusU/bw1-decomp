#include <re_common.h>

#include "GameTimeConstants.h"
#include "Workshop.h"

#include "AbodeInfo.h"
#include "Game3DObject.h"
#include "Audio.h"
#include "GameOSFile.h"
#include "Global.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "Pot.h"
#include "PotInfo.h"
#include "PotStructure.h"
#include "MapCoords.h"
#include "Scaffold.h"
#include "ScaffoldInfo.h"
#include "ShowNeedsInfo.h"
#include "ShowNeedsVisuals.h"
#include "SoundTag.h"
#include "Town.h"
#include "Utils.h"
#include "WorkshopBuildingSite.h"
#include <windows.h>

#include <chlasm/LHSample.h> /* For LH_SAMPLE_G_SCAFFOLDREADY_01, LH_SAMPLE_G_WORKSHOP */
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#if defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 687 ? 1 : 2))
#endif
#include "Villager.h"
#include <chlasm/CreatureEnum.h>

#define WORKSHOP_MAX_SCAFFOLDS               3
#define WORKSHOP_WOOD_PILE_SPECIAL_POS       4
#define WORKSHOP_SCAFFOLD_SPECIAL_POS        6
#define WORKSHOP_SCAFFOLD_AREA_SPECIAL_POS   10
#define WORKSHOP_NEARLY_FULL_SCAFFOLDS       2
#define WORKSHOP_WOOD_DESIRE_BIAS            0.0001f
#define WORKSHOP_SCAFFOLD_AREA_RADIUS        50.0f
#define WORKSHOP_SCAFFOLD_AREA_CENTRE_RADIUS 10.0f
#define WORKSHOP_SCAFFOLD_SPOT_RADIUS        5.0f
#define WORKSHOP_SCAFFOLD_SNAP_RADIUS        2.0f
#define WORKSHOP_SHOW_NEEDS_SPECIAL_POS      9

Workshop::~Workshop() {}

Workshop::Workshop() : Abode()
{
	NeedsVisuals = NULL;
}

LH3DObject::ObjectType Workshop::Get3DType()
{
	return LH3DObject::MORPHABLE;
}

bool32_t Workshop::IsWorkshop()
{
	return true;
}

bool32_t Workshop::IsWorkshop(Creature* creature)
{
	return true;
}

bool32_t Workshop::CanActAsAContainer(Creature* creature)
{
	return false;
}

bool32_t Workshop::IsStoragePit(Creature* creature)
{
	return false;
}

uint32_t Workshop::GetSaveType()
{
	return GAME_THING_TYPE_WORKSHOP;
}

char* Workshop::GetDebugText()
{
	return "WorkShop:";
}

Workshop::Workshop(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale, float food,
                   int wood)
	: Abode(coords, info, town, y_angle, scale, food, wood)
{
	SetToZero();
	NeedsVisuals = NULL;
}

void Workshop::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	ScaffoldPreview = Game3DObject::Create(LH3DObject::STATIC);
	if (NeedsVisuals == NULL && (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		NeedsVisuals =
			NEW(69) ShowNeedsVisuals(coords, this, &GShowNeedsInfo::GetInfo()[SHOW_NEEDS_INFO_WORKSHOP_WOOD]);
	}
	Abode::CallVirtualFunctionsForCreation(coords);
	Game3dObject->UpdateMelting();
}

void Workshop::SetToZero()
{
	for (int i = 0; i < ARRAY_SIZE(ScaffoldSlots); i++)
	{
		ScaffoldSlots[i] = WORKSHOP_SCAFFOLD_SLOT_EMPTY;
	}
	ProductionTimeLeft = 0;
	WoodPile = NULL;
	ScaffoldCount = 0;
}

void Workshop::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	if (WoodPile != NULL)
	{
		WoodPile->SetMultiMapFixed(NULL);
		WoodPile->ToBeDeleted(delete_now);
		WoodPile = NULL;
	}
	if (NeedsVisuals != NULL)
	{
		NeedsVisuals->ToBeDeleted(delete_now);
		NeedsVisuals = NULL;
	}
	Abode::ToBeDeleted(delete_now);
}

void Workshop::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		GetTown()->RemoveWorkshop(this);
	}
	Scaffold* scaffold;
	while ((scaffold = Scaffolds.GetHead()) != NULL)
	{
		if (scaffold->IsAvailable())
		{
			scaffold->object = NULL;
		}
		Scaffolds.Remove(scaffold);
	}
	Abode::DeleteDependancys();
}

Workshop* Workshop::Create(const MapCoords& coords, const GAbodeInfo* info, Town* town, float y_angle, float scale,
                           float food, int wood)
{
	Workshop* workshop = NEW(130) Workshop(coords, info, town, y_angle, scale, food, wood);
	if (workshop != NULL)
	{
		workshop->CallVirtualFunctionsForCreation(coords);
		workshop->CreatePileWood();
	}
	return workshop;
}

uint32_t Workshop::GetScaffoldCount()
{
	return ScaffoldCount;
}

unsigned long Workshop::GetNextScaffoldIndex()
{
	for (unsigned long i = 0; i < ARRAY_SIZE(ScaffoldSlots); i++)
	{
		if (ScaffoldSlots[i] == WORKSHOP_SCAFFOLD_SLOT_EMPTY)
		{
			return i;
		}
	}
	return 0;
}

void Workshop::CreatePileWood()
{
	if (WoodPile == NULL)
	{
		float     y_angle = 0.0f;
		MapCoords pos = GetResourcePosAndYAngle(RESOURCE_TYPE_WOOD, -1, &y_angle);
		WoodPile =
			Pot::Create(pos, &GPotInfo::GetInfo()[POT_INFO_MAGIC_WOOD], 0, this, NULL, false, y_angle, 1.0f, false);
	}
}

MapCoords Workshop::GetResourcePosAndYAngle(RESOURCE_TYPE type, unsigned long index, float* y_angle)
{
	if (type == RESOURCE_TYPE_WOOD && Game3dObject != NULL)
	{
		MapCoords pos;
		if (Game3dObject->GetSpecialPos(WORKSHOP_SPECIAL_POS_WOOD_PILE, pos, *y_angle))
		{
			return pos;
		}
	}
	*y_angle = 0.0f;
	return Pos;
}

MapCoords Workshop::GetScaffoldCreatePos(unsigned long position, float& x_angle, float& y_angle, float& z_angle)
{
	unsigned long special_pos;
	switch (position)
	{
	case 0:
		special_pos = WORKSHOP_SCAFFOLD_SPECIAL_POS;
		break;
	case 1:
		special_pos = WORKSHOP_SCAFFOLD_SPECIAL_POS + 1;
		break;
	case 2:
		special_pos = WORKSHOP_SCAFFOLD_SPECIAL_POS + 2;
		break;
	default:
		special_pos = position;
		break;
	}
	MapCoords pos;
	Game3dObject->GetSpecialPos(special_pos, pos, y_angle, x_angle, z_angle);
	pos.SetAltitude(0.0f);
	return pos;
}

void Workshop::RemovePotFromStructure(PotStructure* pot)
{
	if (WoodPile == pot)
	{
		uint32_t amount = pot->ResourceAmount;
		DoResourceRemoving(pot->GetResourceType(), amount, NULL, NULL);
		WoodPile = NULL;
	}
	MultiMapFixed::RemovePotFromStructure(pot);
}

void Workshop::MakeFunctional()
{
	Abode::MakeFunctional();
	if (GetTown() != NULL)
	{
		Town* town = GetTown();
		town->DesireDirty = true;
		town->DesireDirtyTimer = 0;
		GetTown()->AddWorkshop(this);
	}
}

uint32_t Workshop::Process()
{
	if (IsFunctional())
	{
		if (ProductionTimeLeft != 0)
		{
			ProductionTimeLeft--;
			if (ProductionTimeLeft == 0)
			{
				CompleteProduction();
			}
		}
		else if (GetSpaceInStore() != 0)
		{
			if (GetResource(RESOURCE_TYPE_WOOD) >= GetProduceInfo()->WoodValue)
			{
				StartProduction();
			}
		}
	}
	for (Scaffold* scaffold = Scaffolds.GetHead(); scaffold != NULL;)
	{
		Scaffold* next_scaffold = scaffold->next;
		if (scaffold->OnlyRecentlyPlaced() == false)
		{
			scaffold->RemoveFromWorkshop();
		}
		scaffold = next_scaffold;
	}
	NeedsVisuals->Process(GetVisualWoodDesire());
	return Abode::Process();
}

void Workshop::StartProduction()
{
	if (GetResource(RESOURCE_TYPE_WOOD) >= GetProduceInfo()->WoodValue)
	{
		RemoveResource(RESOURCE_TYPE_WOOD, GetProduceInfo()->WoodValue, NULL, NULL);
		ProductionTimeLeft = (int)GetInfo()->TimeEachMobileObjectTakesToProduce;
		SoundTag::Create(this, LH_SAMPLE_G_WORKSHOP, false, 2, -1, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
	}
}

void Workshop::CompleteProduction()
{
	unsigned long index = GetNextScaffoldIndex();
	float         x_angle;
	float         y_angle;
	float         z_angle;
	MapCoords     pos = GetScaffoldCreatePos(index, x_angle, y_angle, z_angle);
	Scaffold*     scaffold = Scaffold::Create(pos, GetProduceInfo(), GetTown(), this, y_angle, 1.0f);
	if (scaffold != NULL)
	{
		scaffold->SetScaffoldValue(1);
		AddScaffold(scaffold);
		scaffold->WorkshopPosition = (uint8_t)index;
		ScaffoldSlots[index] = WORKSHOP_SCAFFOLD_SLOT_OCCUPIED;
#ifdef VERSION_BW1W100
		LHPoint point = GetPos().ConvertToLHPoint();
#else
		LHPoint point = GetPos().GetLHPoint();
#endif
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_SCAFFOLDREADY_01;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = point.x;
		options.YPos = point.y;
		options.ZPos = point.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	ProductionTimeLeft = 0;
	SoundTag::Remove(this, LH_SAMPLE_G_WORKSHOP, AUDIO_SFX_BANK_TYPE_IN_GAME);
}

GScaffoldInfo* Workshop::GetProduceInfo()
{
	return GScaffoldInfo::GetInfo();
}

int Workshop::GetSpaceInStore()
{
	return ARRAY_SIZE(ScaffoldSlots) - (ProductionTimeLeft != 0) - GetScaffoldCount();
}

uint32_t Workshop::GetWoodNeedToProduce()
{
	int space = GetSpaceInStore();
	if (space > 0)
	{
		uint32_t need = GScaffoldInfo::GetInfo()->WoodValue * space - GetResource(RESOURCE_TYPE_WOOD);
		if (need > 0)
			return need;
	}
	return 0;
}

float Workshop::GetDesireToBeSupplied()
{
	float result;
	if (GetSpaceInStore() != 0 || GetVisualWoodDesire() > 0.0f)
	{
		result = 1.0f;
	}
	else
	{
		result = 0.0f;
	}
	return result;
}

float Workshop::GetVisualWoodDesire()
{
	float have = (float)GetResource(RESOURCE_TYPE_WOOD);
	float capacity = (float)GScaffoldInfo::GetInfo()->WoodValue;
	float desire = (have + WORKSHOP_WOOD_DESIRE_BIAS) / (capacity + WORKSHOP_WOOD_DESIRE_BIAS);
	if (!(desire < 1.0f))
		desire = 1.0f;
	return 1.0f - desire;
}

void Workshop::AddScaffold(Scaffold* scaffold)
{
	Scaffolds.Add(scaffold);
	ScaffoldCount++;
}

void Workshop::RemoveScaffold(Scaffold* scaffold)
{
	if (Scaffolds.IsThisInList(scaffold))
	{
		Scaffolds.Remove(scaffold);
		ScaffoldCount--;
		ScaffoldSlots[scaffold->GetWorkshopPosition()] = WORKSHOP_SCAFFOLD_SLOT_EMPTY;
		if (ScaffoldCount == 2 && GetTown() != NULL)
		{
			Town* town = GetTown();
			town->DesireDirty = true;
			town->DesireDirtyTimer = 0;
		}
	}
}

#ifndef VERSION_BW1W100
void Workshop::FreeScaffoldSlot(unsigned long index)
{
	if (index < ARRAY_SIZE(ScaffoldSlots))
		ScaffoldSlots[index] = WORKSHOP_SCAFFOLD_SLOT_EMPTY;
}
#endif
bool32_t Workshop::IsCloseToEP(unsigned long index, MapCoords& coords, float radius)
{
	MapCoords special_pos;
	Game3dObject->GetSpecialPos(index, special_pos);
	return GUtils::GetDistanceInMetres(coords, special_pos) < radius;
}

uint32_t Workshop::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                               const MapCoords* coords, int from_other_player)
{
	uint32_t added = 0;
	if (amount > 0)
	{
		if (GetResource(type) == 0 && GetTown() != NULL)
		{
			Town* town = GetTown();
			town->DesireDirty = true;
			town->DesireDirtyTimer = 0;
		}
		if (type == RESOURCE_TYPE_WOOD)
		{
			if (WoodPile == NULL)
			{
				CreatePileWood();
			}
			if (WoodPile != NULL && WoodPile->IsAvailable())
			{
				added = WoodPile->JustAddResource(RESOURCE_TYPE_WOOD, amount, poisoned);
			}
		}
		DoResourceAdding(type, added, NULL, poisoned, *coords, from_other_player);
	}
	return added;
}

uint32_t Workshop::RemoveResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool* poisoned)
{
	if (type == RESOURCE_TYPE_WOOD && WoodPile != NULL)
	{
		uint32_t removed = WoodPile->JustRemoveResource(RESOURCE_TYPE_WOOD, amount, NULL);
		return DoResourceRemoving(RESOURCE_TYPE_WOOD, removed, status, poisoned);
	}
	return DoResourceRemoving(type, amount, status, poisoned);
}

bool32_t Workshop::Save(GameOSFile& file)
{
	if (Abode::Save(file))
	{
		file.WritePtr(WoodPile);
		file.WritePtr(NeedsVisuals);
		file.WriteSafe(ProductionTimeLeft);
		file.WriteSafe(ScaffoldCount);
		uint32_t count = WORKSHOP_MAX_SCAFFOLDS;
		file.WriteSafe(count);
		for (uint32_t i = 0; i < count; i++)
		{
			file.WriteSafe(ScaffoldSlots[i]);
		}
		file.WriteSafe(Scaffolds);
		return true;
	}
	return false;
}

bool32_t Workshop::Load(GameOSFile& file)
{
	if (Abode::Load(file))
	{
		file.ReadPtr((GameThing**)&WoodPile);
		file.ReadPtr((GameThing**)&NeedsVisuals);
		file.ReadSafe(ProductionTimeLeft);
		file.ReadSafe(ScaffoldCount);
		uint32_t count;
		file.ReadSafe(count);
		for (uint32_t i = 0; i < count; i++)
		{
			file.ReadSafe(ScaffoldSlots[i]);
		}
		file.ReadSafe(Scaffolds);
		return true;
	}
	return false;
}

bool32_t Workshop::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	DoDeleteObjectAndTakeResource(object, status);
	return true;
}

void Workshop::ResolveLoad()
{
	Object::ResolveLoad();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

uint32_t Workshop::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	uint32_t state = Abode::GetDiscipleStateIfInteractedWith(status, villager);
	if (state == 0 && status->GetPlayer() == villager->GetPlayer() && GetTown() != NULL &&
	    GetTown()->Uninhabitable == false)
	{
		return VILLAGER_DISCIPLE_CRAFTSMAN;
	}
	return state;
}

bool32_t Workshop::IsPosWithinScaffoldAreas(MapCoords& pos)
{
	if (GUtils::GetDistanceInMetres(Pos, pos) > 50.0f)
	{
		return false;
	}
	bool32_t result = IsCloseToEP(WORKSHOP_SPECIAL_POS_CENTRE, pos, 10.0f);
	result |= IsCloseToEP(WORKSHOP_SPECIAL_POS_SCAFFOLD_EP_FIRST, pos, 5.0f);
	result |= IsCloseToEP(WORKSHOP_SPECIAL_POS_SCAFFOLD_EP_FIRST + 1, pos, 5.0f);
	result |= IsCloseToEP(WORKSHOP_SPECIAL_POS_SCAFFOLD_EP_FIRST + 2, pos, 5.0f);
	return result;
}

bool32_t Workshop::CheckSnapToPoint(Scaffold* scaffold)
{
	bool32_t close = IsCloseToEP(WORKSHOP_SPECIAL_POS_SCAFFOLD_EP_FIRST, scaffold->Pos, 2.0f);
	close |= IsCloseToEP(WORKSHOP_SPECIAL_POS_SCAFFOLD_EP_FIRST + 1, scaffold->Pos, 2.0f);
	close |= IsCloseToEP(WORKSHOP_SPECIAL_POS_SCAFFOLD_EP_FIRST + 2, scaffold->Pos, 2.0f);
	if (close)
	{
		if (scaffold->object.Get() != this)
		{
			if (GetSpaceInStore() == 0)
			{
				return false;
			}
			scaffold->RemoveFromWorkshop();
			AddScaffold(scaffold);
			scaffold->object = this;
			scaffold->WorkshopPosition = (uint8_t)GetNextScaffoldIndex();
		}
		SnapToEP(scaffold);
		return true;
	}
	return false;
}

void Workshop::SnapToEP(Scaffold* scaffold)
{
	unsigned long special_pos;
	switch (scaffold->WorkshopPosition)
	{
	case 0:
		special_pos = WORKSHOP_SCAFFOLD_SPECIAL_POS;
		break;
	case 1:
		special_pos = WORKSHOP_SCAFFOLD_SPECIAL_POS + 1;
		break;
	default:
		special_pos = WORKSHOP_SCAFFOLD_SPECIAL_POS + 2;
		break;
	}
	MapCoords pos;
	float     y_angle = 0.0f;
	float     x_angle = 0.0f;
	float     z_angle = 0.0f;
	Game3dObject->GetSpecialPos(special_pos, pos, y_angle, x_angle, z_angle);
	pos.SetAltitude(0.0f);
	scaffold->RemoveMapObject();
	scaffold->SetPos(pos);
	scaffold->SetXYZAngles(x_angle, y_angle, z_angle);
	scaffold->InsertMapObject();
	ScaffoldSlots[scaffold->WorkshopPosition] = WORKSHOP_SCAFFOLD_SLOT_OCCUPIED;
}

void Workshop::ScaffoldMoved(Scaffold* scaffold)
{
	ScaffoldSlots[scaffold->GetWorkshopPosition()] = WORKSHOP_SCAFFOLD_SLOT_MOVED;
}

uint32_t Workshop::GetShowNeedsPos(uint32_t need, MapCoords* pos)
{
	Game3dObject->GetSpecialPos(WORKSHOP_SPECIAL_POS_SHOW_NEEDS, *pos);
	return 1;
}

bool32_t Workshop::IsResourceStore(RESOURCE_TYPE type)
{
	if (MultiMapFixed::IsResourceStore(type))
	{
		return true;
	}
	return type == RESOURCE_TYPE_WOOD || type == RESOURCE_TYPE_ANY;
}

bool32_t Workshop::DoCreatureMimicAfterAddingResource(RESOURCE_TYPE type, GInterfaceStatus& status)
{
	if (MultiMapFixed::DoCreatureMimicAfterAddingResource(type, status))
	{
		return true;
	}
	if (type == RESOURCE_TYPE_WOOD)
	{
		status.GetPlayer()->ConsiderMakingCreatureMimicPlayer(&status, DETECTED_PLAYER_ACTION_PUT_WOOD_IN_WORKSHOP,
		                                                      this, MAGIC_TYPE_NONE);
		return true;
	}
	return false;
}

BuildingSite* Workshop::CreateBuildingSite()
{
	return NEW(687) WorkshopBuildingSite(this);
}
