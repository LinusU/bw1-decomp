#include <Lionhead/LH3DLib/development/LH3DScaleConstants.h>
#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#include "GameTimeConstants.h"
#include "Scaffold.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "PhysicsConstantsType.h" /* For enum PHYSICS_CONSTANTS_TYPE */
#include "PlannedAbode.h"         /* For PlannedAbode */
#include "ScaffoldInfo.h"         /* For GScaffoldInfo */
#include "CreatureInfo.h"
#include "Abode.h"
#include "Audio.h"
#include "BuildingSite.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Global.h"
#include "AbodeInfo.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MapCoords.h"
#include "ParticleContainer.h"
#include "PhysicsObject.h"
#include "Player.h"
#include "Script.h"
#include "Setup.h"
#include "Town.h"
#include "Workshop.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <chlasm/LHSample.h>
#include "Villager.h"
#include "Reaction.h"
#include "FireEffect.h"
#include "Utils.h"
#include "Belief.h"
#include "TownInfo.h"
#include "GlobalGameLists.h"
#include "Rand.h"
#include <stdio.h>
#include <string.h>

#define SCAFFOLD_MIN_SCALE                   0.5f
#define SCAFFOLD_SCALE_PER_VALUE             0.2f
#define SCAFFOLD_TWO_PI                      6.2831855f
#define SCAFFOLD_MAX_FADE_STEP               100
#define SCAFFOLD_APPEAR_FADE_TIME            400
#define SCAFFOLD_PREVIEW_MIN_SCALE           0.01f
#define SCAFFOLD_PREVIEW_BUILT_SCALE_RATE    1.5f
#define SCAFFOLD_PREVIEW_ALPHA_BASE          3.0f
#define SCAFFOLD_PREVIEW_ALPHA_BUILT_RATE    15.0f
#define SCAFFOLD_NEAR_ABODE_RADIUS           50.0f
#define SCAFFOLD_INFO_RECENTLY_PLACED_OFFSET 0x0
#define SCAFFOLD_INFO_MAX_COMBINED_OFFSET    0xc
#define SCAFFOLD_PREVIEW_ALPHA_REF           10
#define SCAFFOLD_SOUND_VARIATIONS            4
#define SCAFFOLD_TEXT_SCALE                  1000.0f
#define SCAFFOLD_SPOT_VISUAL_TIMER_START     1
#define SCAFFOLD_FLAG_BITS_BUSY              0x3e
#define SCAFFOLD_WORKSHOP_SLOT_LOCKED        2
#define SCAFFOLD_WORKSHOP_NEARLY_FULL        2
#define SCAFFOLD_INFO_BELIEF_RADIUS_OFFSET   0x4
#define SCAFFOLD_INFO_BELIEF_SCALE_OFFSET    0x8
#define SCAFFOLD_TOWN_CENTRE_ANGLE_STEPS     8
#define SCAFFOLD_QUARTER_PI                  0.7853982f
#define SCAFFOLD_HALF_PI                     1.5707964f
#define SCAFFOLD_CHIP_ANGLE_RANGE            4
#define SCAFFOLD_CHIP_VELOCITY_SCALE         0.5f
#define SCAFFOLD_BUILD_REACTION              0x26
#define SCAFFOLD_BUILD_SOUND                 174
#define SCAFFOLD_TOUCHING_RADIUS             15.0f
#define SCAFFOLD_TOUCHING_EPSILON            0.001f
#define SCAFFOLD_NEW_TOWN_ID                 0xaba52
#define SCAFFOLD_PLANNED_DELETE_RANGE        100.0f
#define SCAFFOLD_PUSH_ATTEMPTS               36
#define SCAFFOLD_PUSH_HEIGHT                 0.5f
#define SCAFFOLD_PUSH_SPEED_Y                0.2f

static inline void SetObjectMesh(Game3DObject* object, MESH_LIST mesh)
{
	LH3DMeshPack& meshPack = *LH3DMesh::g_pack;
	if (mesh < MSH_DUMMY || mesh >= meshPack.MeshCount)
		mesh = MSH_DUMMY;
	object->SetMesh(meshPack.Meshes[mesh], NULL, NULL);
}

static inline void SetHandObjectMesh(Game3DObject* hand_object, PlannedAbode* planned)
{
	SetObjectMesh(hand_object, planned->GetInfo()->GetMesh());
}

static float GetInfoFloat(const GScaffoldInfo* info, int offset)
{
	float value;
	memcpy(&value, info->field_0x118 + offset, sizeof(value));
	return value;
}

static uint32_t GetRecentlyPlacedTurns(const GScaffoldInfo* info)
{
	uint32_t value;
	memcpy(&value, info->field_0x118 + SCAFFOLD_INFO_RECENTLY_PLACED_OFFSET, sizeof(value));
	return value;
}

static uint32_t GetMaxCombinedValue(const GScaffoldInfo* info)
{
	uint16_t value;
	memcpy(&value, info->field_0x118 + SCAFFOLD_INFO_MAX_COMBINED_OFFSET, sizeof(value));
	return value;
}

static void PlayScaffoldSound(Scaffold* scaffold, GInterfaceStatus* status, uint32_t sample)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = sample;
	options.AttachedObject = scaffold;
	options.Positional = true;
	options.XPos = status->ReportedHandPos.x;
	options.YPos = status->ReportedHandPos.y;
	options.ZPos = status->ReportedHandPos.z;
	options.Follow = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
}

// BW1W120 00d959d0
GScaffoldInfo GScaffoldInfo::Infos[SCAFFOLD_INFO_LAST];

// BW1W120 006e8360 BW1M119 0114c310
GScaffoldInfo::~GScaffoldInfo() {}

// BW1W120 006e83e0 BW1M119 0114bf80
void Scaffold::ToBeDeleted(int delete_now)
{
	if (building_site != NULL)
	{
		building_site->RemoveScaffold(this);
		building_site = NULL;
	}
	RemoveFromWorkshop();
	if (HandObject != NULL)
		HandObject->Release();
	HandObject = NULL;
	if (Planned != NULL)
		Planned->ToBeDeleted(delete_now);
	if (SecondPlanned != NULL)
		SecondPlanned->ToBeDeleted(delete_now);
	if (building_site != NULL && building_site->GetPercentBuilt() == 0.0f)
		building_site->ToBeDeleted(false);
	MobileObject::ToBeDeleted(delete_now);
}

void Scaffold::SetToZero()
{
	building_site = NULL;
	Planned = NULL;
	SecondPlanned = NULL;
	HandObject = NULL;
	FadeTime = 0;
	HoldingPlayer = NULL;
	HandAngle = 0.0f;
	HandScale = 0.0f;
	Appearing = 0;
	HeldAndChecked = 0;
	SpotVisualTimer = 0;
	WorkshopPosition = 0;
	field_0x88_8 = 0;
	HandAngleSet = 0;
	BuildOnLanding = 0;
	DestroyWhenFinished = 0;
	field_0x88_c = 0;
	town = NULL;
	BuildingType = ABODE_NUMBER_INVALID;
	PlacedGameTurn = 0;
}

void Scaffold::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
		HandObject = Game3DObject::Create(LH3DObject::MORPHABLE);
}

// BW1W120 006e8570 BW1M119 0114b970
uint32_t Scaffold::ProcessInHand()
{
	if (SpotVisualTimer != 0)
		SpotVisualTimer++;
	float spin = HandAngleSet ? 0.0f : ((const GScaffoldInfo*)info)->HandSpinSpeed;
	HandAngle += spin;
	if (HandAngle > SCAFFOLD_TWO_PI)
		HandAngle -= SCAFFOLD_TWO_PI;
	int fadeStep = (int)FadeTime;
	if (fadeStep > SCAFFOLD_MAX_FADE_STEP)
		fadeStep = SCAFFOLD_MAX_FADE_STEP;
	FadeTime -= fadeStep;
	if ((int)FadeTime <= 0 && !Appearing)
	{
		SwapPlannedAbodes();
		SetPlannedInvalid(PLANNED_TYPE_1);
		if (IsPlannedValid(PLANNED_TYPE_0))
		{
			HandScale = Planned->GetScale();
			if (!HandAngleSet)
				HandAngle = Planned->YAngle;
			Appearing = true;
			FadeTime = SCAFFOLD_APPEAR_FADE_TIME;
		}
	}
	GInterfaceStatus* status = GetInterfaceStatusHoldingThis();
	if (status->CameraTurns != 0)
	{
		if (!IsPlannedValid(PLANNED_TYPE_0) || !HeldAndChecked)
		{
			bool32_t fits = CheckPosForTownBuild(GetTownForBuilding());
			UpdatePhantomBuildingPointers();
			if (!fits && (FlagBits & SCAFFOLD_FLAG_BITS_BUSY) == 0)
			{
				GParticleContainer::CreateSpotVisual(Pos, SPOT_VISUAL_SPELL_FAIL_CAST, 1.0f, NULL);
				SpotVisualTimer = SCAFFOLD_SPOT_VISUAL_TIMER_START;
			}
			HeldAndChecked = true;
		}
		return true;
	}
	HeldAndChecked = false;
	Town* town = GetTownForBuilding();
	if (town == NULL && IsPlannedValid(PLANNED_TYPE_0) && field_0x88_8)
		return true;
	if (IsPlannedValid(PLANNED_TYPE_0) && HandObject->GetMesh() != NULL &&
	    Pos.IsSuitableForAbodeBuildFixed(HandObject, HandAngle, HandScale, NULL) && town != NULL &&
	    town->IsScaffoldAwayFromWorkshops(this))
		return true;
	if ((int)FadeTime <= 0)
		UpdatePhantomBuildingPointers();
	return true;
}

// BW1W120 006e8780 BW1M119 0114b790
Object* Scaffold::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	if (GetPlayer() != NULL && physics_object != NULL)
		GetPlayer()->ConsiderMakingCreatureMimicPlayer(physics_object->status, DETECTED_PLAYER_ACTION_BUILD_HOUSE, this,
		                                               MAGIC_TYPE_NONE);
	Object* result = Object::EndPhysics(physics_object, insert_back_into_map);
	if (insert_back_into_map)
	{
		bool32_t snapped = false;
		Town*    townForBuilding = GetTownForBuilding();
		if (townForBuilding != NULL)
			snapped = townForBuilding->CheckScaffoldSnapToPoint(this);
		if (physics_object != NULL && (physics_object->Flags & PHYSICS_OBJECT_FLAG_FROM_HAND) && !snapped)
		{
			if (BuildOnLanding && BuildBuilding(HoldingPlayer, DestroyWhenFinished))
				SetPhantomMeshAndPosition();
			else
				GParticleContainer::CreateSpotVisual(Pos, SPOT_VISUAL_SPELL_FAIL_CAST, 1.0f, NULL);
		}
		HoldingPlayer = NULL;
		PlacedGameTurn = GGame::g_game->GetGameTurn();
	}
	BuildOnLanding = false;
	return result;
}

void Scaffold::ForceBuildBuilding(GPlayer* player)
{
	if (BuildBuilding(player, true))
	{
		SetPhantomMeshAndPosition();
		PlacedGameTurn = GGame::g_game->GetGameTurn();
	}
}

void Scaffold::SwapPlannedAbodes()
{
	PlannedAbode* first = Planned;
	SetPlannedAbode(SecondPlanned);
	SecondPlanned = first;
}

void Scaffold::SetPhantomMeshAndPosition()
{
	if (building_site == NULL || building_site->GetBuilding() == NULL)
		return;
	MultiMapFixed* building = building_site->GetBuilding();
	SetObjectMesh(HandObject, building->info->GetMesh());
	SetPositionOnMap(HandObject, MapCoords(building->Pos), building->GetYAngle(), building->GetScale());
}

void Scaffold::UpdatePhantomBuildingPointers()
{
	bool32_t firstValid = IsPlannedValid(PLANNED_TYPE_0);
	bool32_t secondValid = IsPlannedValid(PLANNED_TYPE_1);
	if (firstValid)
	{
		if (secondValid)
		{
			GAbodeInfo* firstInfo = Planned->GetInfo();
			GAbodeInfo* secondInfo = SecondPlanned->GetInfo();
			if (firstInfo->GetMesh() == secondInfo->GetMesh())
			{
				SwapPlannedAbodes();
				if (Planned->GetInfo()->GetAbodeNumber() == ABODE_NUMBER_WONDER)
					HandScale = Planned->GetScale();
				SetPlannedInvalid(PLANNED_TYPE_1);
				return;
			}
			if (SecondPlanned->GetInfo()->GetAbodeNumber() != ABODE_NUMBER_TOWN_CENTRE)
				field_0x88_8 = 0;
		}
		else
		{
			field_0x88_8 = 0;
		}
		if (Appearing)
		{
			Appearing = 0;
			FadeTime = SCAFFOLD_APPEAR_FADE_TIME - FadeTime;
		}
		else if ((int)FadeTime < 1)
		{
			Appearing = 1;
			FadeTime = SCAFFOLD_APPEAR_FADE_TIME;
		}
	}
	else if (secondValid)
	{
		FadeTime = SCAFFOLD_APPEAR_FADE_TIME;
		SwapPlannedAbodes();
		HandScale = Planned->GetScale();
		SetPlannedInvalid(PLANNED_TYPE_1);
		Appearing = 1;
	}
	else
	{
		SwapPlannedAbodes();
		SetPlannedInvalid(PLANNED_TYPE_1);
	}
}

Scaffold* Scaffold::GetTouchingScaffold()
{
	if (HoldingPlayer == NULL)
		return NULL;
	Object* touching = Pos.FindObject(&Object::IsScaffold, SCAFFOLD_TOUCHING_RADIUS, this);
	if (touching != NULL && IsTouching(touching, SCAFFOLD_TOUCHING_EPSILON) && BuildingType == ABODE_NUMBER_INVALID &&
	    ((Scaffold*)touching)->BuildingType == ABODE_NUMBER_INVALID)
	{
		if (IsAvailableToBeBuiltWith())
			return (Scaffold*)touching;
		if (OnlyRecentlyPlaced() && building_site->GetPercentBuilt() == 0.0f)
			return (Scaffold*)touching;
	}
	return NULL;
}

bool32_t Scaffold::CheckPosForTownBuild(Town* town)
{
	if (town != NULL && !town->IsScaffoldAwayFromWorkshops(this))
		return false;
	Scaffold*      touching = GetTouchingScaffold();
	int            value = GetScaffoldValue();
	MultiMapFixed* touchingBuilding = NULL;
	if (touching != NULL)
	{
		value += touching->GetScaffoldValue();
		if (!touching->IsAvailableToBeBuiltWith())
			touchingBuilding = touching->building_site->GetBuilding();
	}
	if (town != NULL)
	{
		TRIBE_TYPE tribe = GetTown() != NULL ? GetTown()->tribe_type : town->tribe_type;
		return town->TryToCreateNewBuildingAt(&SecondPlanned, Pos, value, tribe, touchingBuilding, BuildingType,
		                                      DestroyWhenFinished);
	}
	if (GetTown() == NULL)
		return false;
	GAbodeInfo* centreInfo = GAbodeInfo::Find(GetTown()->tribe_type, ABODE_NUMBER_TOWN_CENTRE);
	uint32_t    required = centreInfo->ScaffoldsRequired;
	if (!(required > 0 && required <= (uint32_t)value))
		return false;
	Game3DObject* preview = centreInfo->GetTemporaryMesh();
	float         angle = 0.0f;
	for (uint32_t attempt = 0; attempt < SCAFFOLD_TOWN_CENTRE_ANGLE_STEPS; attempt++)
	{
		if (Pos.IsSuitableForAbodeBuildFixed(preview, angle, 1.0f, touchingBuilding))
		{
			SecondPlanned->info = centreInfo;
			SecondPlanned->Pos.Set(Pos);
			SecondPlanned->YAngle = angle;
			SecondPlanned->scale = 1.0f;
			field_0x88_8 = 1;
			return true;
		}
		angle += SCAFFOLD_QUARTER_PI;
	}
	return false;
}

bool32_t Scaffold::CheckPosAndUpdatePhantomBuilding(Town* town)
{
	bool32_t result = CheckPosForTownBuild(town);
	UpdatePhantomBuildingPointers();
	return result;
}

bool32_t Scaffold::TryToBuildPlannedBuilding(Town* town, bool32_t destroy_things_in_way)
{
	if (GetPlannedAbodeForBuilding(town) == NULL || !town->IsScaffoldAwayFromWorkshops(this))
		return false;
	float         yAngle = Planned->YAngle;
	GAbodeInfo*   plannedInfo = Planned->GetInfo();
	float         plannedScale = Planned->GetScale();
	Game3DObject* preview =
		Game3DObject::Create(Planned->Pos, LH3DObject::STATIC, plannedInfo->GetMesh(), yAngle, plannedScale);
	bool32_t suitable;
	if (destroy_things_in_way)
		suitable = true;
	else
		suitable = Pos.IsSuitableForAbodeBuildFixed(preview, yAngle, Planned->GetScale(), NULL);
	preview->Release();
	if (!suitable)
		return false;
	Planned->SetPos(Pos);
	Planned->Init(town);
	BuildingSite* site = town->AddBuildingSiteNoFixedCheck(Planned);
	if (site == NULL)
		return false;
	if (BuildingType == ABODE_NUMBER_INVALID)
		site->GetRootBuilding()->SetShouldNotBeAddedToPlanned(true);
	site->AddScaffold(this);
	HandScale = GetScale();
	if (Planned->GetInfo()->GetAbodeNumber() == ABODE_NUMBER_WONDER)
	{
		MultiMapFixed* root = site->GetRootBuilding();
		root->SetPower(town->GetWonderPower(Pos));
	}
	SetPlannedAbode(NULL);
	SecondPlanned->ToBeDeleted(false);
	SecondPlanned = NULL;
	return true;
}

bool32_t Scaffold::BuildBuilding(GPlayer* player, bool32_t destroy_things_in_way)
{
	Town* town = GetTownForBuilding();
	if (!IsPlannedValid(PLANNED_TYPE_0) || Planned->GetInfo()->ScaffoldsRequired > (uint32_t)GetScaffoldValue())
		CheckPosAndUpdatePhantomBuilding(town);
	if (IsPlannedValid(PLANNED_TYPE_0))
	{
		bool32_t canBuild = true;
		if (field_0x88_8 && Planned->GetInfo()->GetAbodeType() == ABODE_TYPE_TOWN_CENTRE)
		{
			if (GetTown() != NULL)
			{
#ifdef VERSION_BW1W100
				town = NEW(525)
					Town(Pos, GTownInfo::Definitions, player, GetTown()->tribe_type, NULL, SCAFFOLD_NEW_TOWN_ID);
#else
				town = NEW(525)
					Town(Pos, GTownInfo::Definitions, player, GetTown()->tribe_type, NULL, SCAFFOLD_NEW_TOWN_ID, 1);
#endif
				town->AssignForestsToTown();
				town->GiveTownAllOtherTownsSpells(GetTown());
				if (player != NULL)
					town->belief.SetBelief(player->GetPlayerNumber(),
					                       ((const GTownInfo*)town->info.Get())->StartingBeliefForCreatedTown);
			}
			else
			{
				canBuild = false;
			}
		}
		if (canBuild && town != NULL)
		{
			float savedAngle = Planned->YAngle;
			Planned->YAngle = HandAngle;
			bool32_t built = TryToBuildPlannedBuilding(town, destroy_things_in_way);
			if (!built)
			{
				Planned->YAngle = savedAngle;
				built = TryToBuildPlannedBuilding(town, destroy_things_in_way);
			}
			if (built)
			{
				town->DesireDirty = true;
				town->DesireDirtyTimer = 0;
				if (player != NULL)
					GiveBeliefToNearbyTowns(Reaction::CreateReaction(this, SCAFFOLD_BUILD_REACTION, player, true));
				DeletePlannedBuildingsUnderMe();
				LH_SamplePlayOptions options;
				options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
				options.SampleNumber = SCAFFOLD_BUILD_SOUND;
				options.Follow = false;
				if (GetInterfaceStatusWhoLastDroppedMe() == GGame::g_game->MyInterfaceStatus())
				{
					options.AttachedObject = NULL;
					options.Positional = false;
				}
				else
				{
					LHPoint soundPos = GetPos().GetLHPoint();
					options.XPos = soundPos.x;
					options.YPos = soundPos.y;
					options.ZPos = soundPos.z;
					options.AttachedObject = this;
					options.Positional = true;
				}
				GGlobal::Global.audio->PlaySoundEffect(&options);
				return true;
			}
		}
	}
	return false;
}

void Scaffold::DeletePlannedBuildingsUnderMe()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (Town* town = player->towns.head; town != NULL; town = town->next)
		{
			Game3DObject* preview = Game3DObject::Create(LH3DObject::STATIC);
			for (PlannedMultiMapFixed* planned = town->PlannedList.head; planned != NULL;)
			{
				PlannedMultiMapFixed* next = planned->next;
				float                 distance = Pos.GetDistance(planned->Pos);
				distance -= building_site->GetRootBuilding()->Get2DRadius();
				if (distance < SCAFFOLD_PLANNED_DELETE_RANGE)
				{
					SetObjectMesh(preview, planned->info->GetMesh());
					float scale = planned->scale;
					float size =
						max(preview->GetMesh()->GetBoundingBox().size.x, preview->GetMesh()->GetBoundingBox().size.z);
					if (distance - size * scale <= 0.0f)
						planned->ToBeDeleted(false);
				}
				planned = next;
			}
		}
	}
}

void Scaffold::GiveBeliefToNearbyTowns(Reaction* reaction)
{
	LHLinkedNode<Town*>* node = GGame::g_game->GameLists.TownList.GetStart();
	if (node == NULL)
		return;
	for (Town* town = node->payload; town != NULL; town = town->next)
	{
		const GScaffoldInfo* scaffoldInfo = (const GScaffoldInfo*)info;
		if (Pos.GetDistance(town->Pos) < GetInfoFloat(scaffoldInfo, SCAFFOLD_INFO_BELIEF_RADIUS_OFFSET))
		{
			uint32_t population = town->stats.NumChildren + town->stats.NumAdults;
			uint32_t remaining =
				(uint32_t)(int)((float)population * GetInfoFloat(scaffoldInfo, SCAFFOLD_INFO_BELIEF_SCALE_OFFSET));
			if (remaining <= 1)
				remaining = 1;
			for (Abode* abode = town->AbodeList.head; abode != NULL && remaining != 0; abode = abode->next)
			{
				for (Villager* villager = abode->villagers.head; villager != NULL && remaining != 0;
				     villager = villager->next, remaining--)
					villager->UpdateHowImpressed(reaction, 0);
			}
		}
	}
}

void Scaffold::Combine(Scaffold* other)
{
	SetCombinedTown(other);
	if (!other->IsAvailableToBeBuiltWith())
		other->RemoveOldBuildingSite();
	LHPoint  velocity(0.0f, 0.0f, 0.0f);
	LHPoint  angularVelocity(0.0f, 0.0f, 0.0f);
	LHPoint  noAngularVelocity(0.0f, 0.0f, 0.0f);
	bool32_t wasInPhysics = (other->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) != 0;
	if (wasInPhysics)
	{
		PhysicsObject* physics = PhysicsObject::SearchForPhysicsObject(other);
		if (physics != NULL)
		{
			velocity = physics->Physics.Velocity;
			angularVelocity = physics->Physics.AngularVelocity;
			PhysicsObject::RemoveObject(other, false, false);
		}
	}
	other->SetScaffoldValue(other->GetScaffoldValue() + GetScaffoldValue());
	other->Planned->ToBeDeleted(false);
	Planned->YAngle = HandAngle;
	Planned->SetScale(HandScale);
	other->SetPlannedAbode(Planned);
	other->HandAngle = HandAngle;
	other->HandScale = HandScale;
	SetPlannedAbode(NULL);
	if (wasInPhysics)
	{
		PhysicsInitialisation result = other->InitialisePhysics(velocity, noAngularVelocity, NULL, true, NULL);
		if (result.Physics != NULL)
			result.Physics->Physics.AngularVelocity = angularVelocity;
	}
	ToBeDeleted(false);
	if (other->BuildBuilding(HoldingPlayer, false))
		other->SetPhantomMeshAndPosition();
}

void Scaffold::ChipOneOff()
{
	Scaffold* chip = Create(Pos, (const GScaffoldInfo*)info, GetTown(), NULL, 0.0f, 1.0f);
	if (chip == NULL)
		return;
	float     angle = GAME_RAND(908, SCAFFOLD_CHIP_ANGLE_RANGE) * SCAFFOLD_HALF_PI + GetYAngle();
	MapCoords offset = GUtils::GetPosFromAngle(angle, Get2DRadius());
	LHPoint   velocity(0.0f, 0.0f, 0.0f);
	LHPoint   noAngularVelocity(0.0f, 0.0f, 0.0f);
	LHPoint   angularVelocity(0.0f, 0.0f, 0.0f);
	chip->RemoveMapObject();
	chip->Pos = Pos + offset;
	chip->SetXYZAngles(GetXAngle(), GetYAngle(), GetZAngle());
	chip->InsertMapObject();
	chip->SetScaffoldValue(1);
	Workshop* workshop = dynamic_cast<Workshop*>(object.Get());
	if (workshop != NULL && workshop->GetSpaceInStore())
	{
		uint8_t slot = workshop->GetNextScaffoldIndex();
		workshop->AddScaffold(chip);
		workshop->ScaffoldSlots[slot] = WORKSHOP_SCAFFOLD_SLOT_MOVED;
		chip->WorkshopPosition = slot;
		chip->object = workshop;
	}
	if (Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
	{
		PhysicsObject* physics = PhysicsObject::SearchForPhysicsObject(this);
		angularVelocity.x = physics->Physics.AngularVelocity.x * SCAFFOLD_CHIP_VELOCITY_SCALE;
		angularVelocity.y = physics->Physics.AngularVelocity.y * SCAFFOLD_CHIP_VELOCITY_SCALE;
		angularVelocity.z = physics->Physics.AngularVelocity.z * SCAFFOLD_CHIP_VELOCITY_SCALE;
		if (physics != NULL)
			velocity = physics->Physics.Velocity;
		PhysicsObject::RemoveObject(this, false, false);
	}
	PhysicsInitialisation result = chip->InitialisePhysics(velocity, noAngularVelocity, NULL, true, NULL);
	if (result.Physics != NULL)
		result.Physics->Physics.AngularVelocity = angularVelocity;
	FireEffect::CopyFromObjectToObject(this, chip);
	SetScaffoldValue(GetScaffoldValue() - 1);
	if (IsObjectInMap())
		RemoveMapObject();
	Pos = Pos - offset;
	InsertMapObject();
	if (Game3dObject != NULL)
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
		Game3dObject->matrix.Translation(point);
		Game3dObject->scale = 1.0f;
		Game3dObject->y_angle = 0.0f;
	}
	if (CanBecomeAPhysicsObject())
	{
		PhysicsInitialisation second = InitialisePhysics(velocity, noAngularVelocity, NULL, true, NULL);
		if (second.Physics != NULL)
			second.Physics->Physics.AngularVelocity = angularVelocity;
	}
}

float Scaffold::GetImpressiveValue(Living* living, Reaction* reaction)
{
	float townDesire = 1.0f;
	if (building_site != NULL)
	{
		if (building_site->GetBuilding()->IsAbode())
		{
			Town* buildingTown = building_site->GetBuilding()->GetTown();
			townDesire = buildingTown->desire.RawDesire[TOWN_DESIRE_INFO_FOR_ABODES] +
			             buildingTown->desire.DesireBoost[TOWN_DESIRE_INFO_FOR_ABODES] +
			             buildingTown->desire.DesireCheat[TOWN_DESIRE_INFO_FOR_ABODES];
		}
		else
		{
			Town* buildingTown = building_site->GetBuilding()->GetTown();
			townDesire = buildingTown->desire.RawDesire[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
			             buildingTown->desire.DesireBoost[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING] +
			             buildingTown->desire.DesireCheat[TOWN_DESIRE_INFO_FOR_CIVIC_BUILDING];
		}
	}
	float impressive = Object::GetImpressiveValue(living, reaction);
	return (uint32_t)GetScaffoldValue() * impressive * townDesire;
}

void Scaffold::DestroyThingsInWay()
{
	MapCoords     centre = Pos;
	float         radius = Get2DRadius();
	float         plannedRadius = radius;
	Game3DObject* preview = Game3DObject::Create(LH3DObject::STATIC);
	if (IsPlannedValid(PLANNED_TYPE_0))
	{
		SetObjectMesh(preview, Planned->GetInfo()->GetMesh());
		float scale = Planned->GetScale();
		float size;
		if (preview->GetMesh()->GetBoundingBox().size.x > preview->GetMesh()->GetBoundingBox().size.z)
			size = preview->GetMesh()->GetBoundingBox().size.x;
		else
			size = preview->GetMesh()->GetBoundingBox().size.z;
		plannedRadius = size * scale;
	}
	long spiralX = 1;
	long spiralZ = 1;
	int  count = SCAFFOLD_PUSH_ATTEMPTS;
	do
	{
		for (MapCellIterator it = centre.GetFirstIterator(); it.object != NULL;
		     it.object = it.object->GetMapChild(*it.cell), it.MoveToMobileObsIfNeededAndPoss())
		{
			bool32_t isAbode = it.object->IsAbode();
			float    limit = isAbode ? plannedRadius : radius;
			float    distance = Pos.GetDistance(it.object->Pos);
			if (distance - it.object->Get2DRadius() <= limit)
			{
				if (!(it.object->Flags & GAME_THING_WITH_POS_FLAG_FIXED) && it.object->CanBecomeAPhysicsObject() &&
				    !(it.object->Flags & GAME_THING_WITH_POS_FLAG_IMMOVABLE))
				{
					LHPoint edge = GetNearestEdgeOfObject(it.object);
					LHPoint here = Pos.Get3DPoint();
					edge.x -= here.x;
					edge.y -= here.y;
					edge.z -= here.z;
					edge.y = SCAFFOLD_PUSH_HEIGHT;
					edge.x = edge.x * 2.0f;
					edge.z = edge.z * 2.0f;
					float   largest = edge.x > edge.z ? edge.x : edge.z;
					LHPoint push;
					push.x = edge.x / largest;
					push.y = SCAFFOLD_PUSH_SPEED_Y;
					push.z = edge.z / largest;
					push.x = push.x * 2.0f;
					push.z = push.z * 2.0f;
					LHPoint hereAgain = Pos.Get3DPoint();
					edge.x += hereAgain.x;
					edge.y += hereAgain.y;
					edge.z += hereAgain.z;
					centre.Set(edge);
					it.object->ActualMoveMapObject(centre);
					LHPoint noAngularVelocity(0.0f, 0.0f, 0.0f);
					it.object->InitialisePhysics(push, noAngularVelocity, NULL, true, NULL);
				}
				else
				{
					if (isAbode)
						((Abode*)it.object)->SetShouldNotBeAddedToPlanned(true);
					it.object->ToBeDeleted(false);
				}
			}
		}
		count--;
		centre += *GUtils::Spiral(spiralX, spiralZ);
	} while (count != 0);
}

// BW1W120 006e8ed0 BW1M119 0114aba0
Town* Scaffold::GetCombinedTown(Scaffold* other)
{
	Town* mine = GetTown();
	Town* theirs = other->GetTown();
	if (mine == NULL)
		return theirs;
	if (theirs == NULL)
		return mine;
	if (other->GetScaffoldValue() == GetScaffoldValue())
		return HoldingPlayer == mine->GetPlayer() ? mine : theirs;
	return (uint32_t)GetScaffoldValue() > (uint32_t)other->GetScaffoldValue() ? mine : theirs;
}

// BW1W120 006e8f70 BW1M119 0114a9e0
Town* Scaffold::GetTownForBuilding()
{
	Object* nearAbode = Pos.FindNearType(OBJECT_TYPE_ABODE, SCAFFOLD_NEAR_ABODE_RADIUS);
	if (nearAbode != NULL)
	{
		Abode* abode = nearAbode->CastAbode();
		if (abode != NULL)
			return abode->GetTown();
	}
	Town*    nearest = NULL;
	float    nearestDistance = SCAFFOLD_NEAR_ABODE_RADIUS;
	GPlayer* player = GGame::g_game->GetNextPlayer(NULL);
	while (player != NULL)
	{
		for (Town* candidate = player->towns.head; candidate != NULL; candidate = candidate->next)
		{
			float distance = Pos.GetDistance(candidate->Pos);
			if (distance < nearestDistance)
			{
				nearestDistance = distance;
				nearest = candidate;
			}
			for (PlannedMultiMapFixed* planned = candidate->PlannedList.head; planned != NULL; planned = planned->next)
			{
				distance = Pos.GetDistance(planned->Pos);
				if (distance < nearestDistance)
				{
					nearestDistance = distance;
					nearest = candidate;
				}
			}
		}
		player = GGame::g_game->GetNextPlayer(player);
	}
	return nearest;
}

// BW1W120 006e9200 BW1M119 0114a5d0
void Scaffold::RemoveFromWorkshop()
{
	Workshop* workshop = dynamic_cast<Workshop*>(object.Get());
	if (workshop == NULL)
		return;
	if (workshop->Scaffolds.IsThisInList(this))
	{
		// Workshop::RemoveScaffold (BW1W120 00779c60)
		workshop->Scaffolds.Remove(this);
		workshop->ScaffoldCount--;
		workshop->ScaffoldSlots[WorkshopPosition] = 0;
		if (workshop->ScaffoldCount == SCAFFOLD_WORKSHOP_NEARLY_FULL && workshop->GetTown() != NULL)
		{
			workshop->GetTown()->DesireDirty = true;
			workshop->GetTown()->DesireDirtyTimer = 0;
		}
	}
	object = NULL;
}

// BW1W120 006e9610 BW1M119 01149e90
void Scaffold::RemoveOldBuildingSite()
{
	if (building_site == NULL)
		return;
	building_site->RemoveScaffold(this);
	building_site->GetBuilding()->ToBeDeleted(false);
	building_site = NULL;
	if (Planned == NULL || !Planned->IsAvailable())
		SetPlannedAbode(PlannedAbode::CreateNoInit(Pos, NULL, NULL, 0.0f, 1.0f));
	if (SecondPlanned == NULL || !SecondPlanned->IsAvailable())
		SecondPlanned = PlannedAbode::CreateNoInit(Pos, NULL, NULL, 0.0f, 1.0f);
}

// BW1W120 006e96a0 BW1M119 01149de0
bool32_t Scaffold::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (IsAvailableToBeBuiltWith())
		return true;
	if (!OnlyRecentlyPlaced())
		return false;
	return building_site->GetPercentBuilt() == 0.0f;
}

// BW1W120 006e96e0 BW1M119 01149c70
bool32_t Scaffold::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	bool32_t result = Object::InterfaceSetInMagicHand(status);
	if (result)
	{
		MultiMapFixed* root = NULL;
		HoldingPlayer = status->GetPlayer();
		PlacedGameTurn = 0;
		if (building_site != NULL)
			root = building_site->GetRootBuilding();
		bool32_t restoreFlag = false;
		if (root != NULL)
		{
			restoreFlag = root->GetShouldNotBeAddedToPlanned() == 0;
			root->SetShouldNotBeAddedToPlanned(true);
		}
		RemoveOldBuildingSite();
		if (restoreFlag)
			root->SetShouldNotBeAddedToPlanned(false);
		if (object.Get() != NULL)
			object->ScaffoldMoved(this);
	}
	return result;
}

// BW1W120 006e9770 BW1M119 011499f0
bool32_t Scaffold::InterfaceSetOutMagicHand(GInterfaceStatus* status)
{
	if (status != NULL && status->GetPlayer() != NULL && status->GetPlayer()->type != PLAYER_TYPE_COMPUTER &&
	    IsPlannedValid(PLANNED_TYPE_0) && BuildOnLanding)
	{
		int surplus = GetScaffoldValue() - (int)Planned->GetInfo()->ScaffoldsRequired;
		if (surplus > 0)
		{
			Scaffold* spare = Create(Pos, (const GScaffoldInfo*)info, GetTown(), NULL, 0.0f, 1.0f);
			if (spare != NULL)
			{
				spare->SetScaffoldValue(surplus);
				SetScaffoldValue(GetScaffoldValue() - surplus);
				status->PlaceObjectInMagicHand(spare);
			}
		}
	}
	return true;
}

uint32_t Scaffold::GetOverwriteDropToolTip()
{
	if (IsPlannedValid(PLANNED_TYPE_0) == true)
		return Planned->GetInfo()->ToolTipsForBuild;
	return HELP_TEXT_TOOLTIP_126;
}

// BW1W120 006e9890 BW1M119 01149860
void Scaffold::ActualMoveMapObject(const MapCoords& coords)
{
	Object::ActualMoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
		Game3dObject->matrix.Translation(point);
		Game3dObject->scale = 1.0f;
		Game3dObject->y_angle = 0.0f;
	}
}

// BW1W120 006e9900 BW1M119 01149670
uint32_t Scaffold::ValidToApplyThisToObject(GInterfaceStatus* status, Object* target)
{
	if (target->IsScaffold() && !(target->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS))
	{
		Scaffold* other = (Scaffold*)target;
		uint32_t  limit = GetMaxCombinedValue((const GScaffoldInfo*)info);
		if (!GGame::FootballEnabled)
			limit--;
		if ((uint32_t)(other->GetScaffoldValue() + GetScaffoldValue()) <= limit && BuildingType == (ABODE_NUMBER)-1 &&
		    other->BuildingType == (ABODE_NUMBER)-1)
		{
			if (other->IsAvailableToBeBuiltWith())
				return true;
			if (other->building_site->GetBuilding()->GetPercentBuilt() == 0.0f)
				return true;
		}
		return false;
	}
	if (target->IsStoragePit(NULL) && target->IsResourceStore(RESOURCE_TYPE_WOOD))
		return true;
	return false;
}

// BW1W120 006e99e0 BW1M119 01149400
uint32_t Scaffold::ApplyThisToObject(GInterfaceStatus* status, Object* target, GestureSystemPacketData* data)
{
	static int combineSoundVariation;
	if (target->IsScaffold() && !(target->Flags & (GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE |
	                                               GAME_THING_WITH_POS_FLAG_IN_CREATURE_HAND)))
	{
		Combine((Scaffold*)target);
		GParticleContainer* visual =
			GParticleContainer::CreateSpotVisual(target->Pos, SPOT_VISUAL_OBJECT_APPEAR, 1.0f, NULL);
		if (status != NULL)
		{
			uint32_t sample = LH_SAMPLE_G_SCAFFOLDCOMBINE_01 + combineSoundVariation;
			if (++combineSoundVariation == SCAFFOLD_SOUND_VARIATIONS)
				combineSoundVariation = 0;
			PlayScaffoldSound(this, status, sample);
		}
		if (visual != NULL)
			visual->SetPlayer(target->GetPlayer());
		status->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS, IMM_EFFECT_DONT_CHANGE);
		return true;
	}
	if (target->IsStoragePit(NULL) && target->DeleteObjectAndTakeResource(this, status))
		return 3;
	return 0;
}

int Scaffold::GetScaffoldValue()
{
	return (int)((GetScale() - SCAFFOLD_MIN_SCALE) / SCAFFOLD_SCALE_PER_VALUE + 0.5f);
}

// BW1W120 006e9d30
int Scaffold::GetDefaultResource()
{
	return GetScaffoldValue() * ((const GObjectInfo*)info)->WoodValue;
}

void Scaffold::SetScaffoldValue(uint32_t value)
{
	SetScale((float)value * SCAFFOLD_SCALE_PER_VALUE + SCAFFOLD_MIN_SCALE);
}

uint32_t Scaffold::InterfaceValidToTap(GInterfaceStatus* status)
{
	if ((uint32_t)GetScaffoldValue() > 1 && !(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) &&
	    (IsAvailableToBeBuiltWith() || OnlyRecentlyPlaced()) && BuildingType == ABODE_NUMBER_INVALID)
		return true;
	return false;
}

// BW1W120 006e9dd0 BW1M119 01148dc0
uint32_t Scaffold::InterfaceTap(GInterfaceStatus* status)
{
	static int tapSoundVariation;
	if (!IsAvailableToBeBuiltWith())
		RemoveOldBuildingSite();
	ChipOneOff();
	uint32_t sample = LH_SAMPLE_G_SCAFFOLDTAP_01 + tapSoundVariation;
	if (++tapSoundVariation == SCAFFOLD_SOUND_VARIATIONS)
		tapSoundVariation = 0;
	PlayScaffoldSound(this, status, sample);
	return true;
}

// BW1W120 006ea240 BW1M119 01148610
bool32_t Scaffold::Save(GameOSFile& file)
{
	if (!MobileObject::Save(file))
		return false;
	file.WritePtr(building_site);
	file.WritePtr(Planned);
	file.WritePtr(SecondPlanned);
	file.WriteIt(FadeTime);
	file.WritePtr(HoldingPlayer);
	file.WriteIt(HandAngle);
	file.WriteIt(HandScale);
	uint16_t flagBits = FlagBits;
	file.WriteIt(flagBits);
	file.WritePtr(town);
	file.WriteIt(BuildingType);
	return true;
}

// BW1W120 006ea3d0 BW1M119 011483d0
bool32_t Scaffold::Load(GameOSFile& file)
{
	if (!MobileObject::Load(file))
		return false;
	file.ReadPtr((GameThing**)&building_site);
	file.ReadPtr((GameThing**)&Planned);
	file.ReadPtr((GameThing**)&SecondPlanned);
	file.ReadIt(FadeTime);
	file.ReadPtr((GameThing**)&HoldingPlayer);
	file.ReadIt(HandAngle);
	file.ReadIt(HandScale);
	uint16_t flagBits = FlagBits;
	file.ReadIt(flagBits);
	FlagBits = flagBits;
	file.ReadPtr((GameThing**)&town);
	file.ReadIt(BuildingType);
	PlacedGameTurn = 1;
	return true;
}

// BW1W120 006ea560 BW1M119 01148290
void Scaffold::ResolveLoad()
{
	Object::ResolveLoad();
	if (!(GameThing::Flags & 1))
	{
		if (building_site != NULL)
		{
			SetPhantomMeshAndPosition();
			return;
		}
		if (IsPlannedValid(PLANNED_TYPE_0))
			SetHandObjectMesh(HandObject, Planned);
	}
}

// BW1W120 006ea5c0 BW1M119 01148000
void Scaffold::Draw()
{
	MobileObject::Draw();
	if (building_site == NULL || HandObject == NULL || HandObject->GetMesh() == NULL)
		return;
	HandObject->SetNeedSorting(true);
	MultiMapFixed* building = building_site->GetBuilding();
	float          scale;
	if ((1.0f - building->GetPercentBuilt() * SCAFFOLD_PREVIEW_BUILT_SCALE_RATE) * HandScale >
	    SCAFFOLD_PREVIEW_MIN_SCALE)
		scale =
			(1.0f - building_site->GetBuilding()->GetPercentBuilt() * SCAFFOLD_PREVIEW_BUILT_SCALE_RATE) * HandScale;
	else
		scale = SCAFFOLD_PREVIEW_MIN_SCALE;
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), scale);
	HandObject->SetDrawWithGlobalAlpha(true);
	LH3DColorWord color = 0;
	LH3DColorWord specular = 0;
	LH3DIsland::GetColorAndSpecular(building_site->GetBuilding()->Pos, &color, &specular);
	float alpha = (float)(uint32_t)(color >> 24);
	float percent = building_site->GetBuilding()->GetPercentBuilt();
	color =
		(color & LH3D_COLOR_RGB_MASK) |
		((uint32_t)(int)(alpha / (percent * SCAFFOLD_PREVIEW_ALPHA_BUILT_RATE + SCAFFOLD_PREVIEW_ALPHA_BASE)) << 24);
	HandObject->SetColorSpecular(color, specular);
	LH3DRender::g_alpha_ref = SCAFFOLD_PREVIEW_ALPHA_REF;
	LH3DRender::g_b_active_g_alpha_ref = true;
	HandObject->Flags2 |= LH3D_OBJECT_FLAGS2_NOT_AFFECTED_BY_SNOW;
	HandObject->AddForDrawing(NULL);
	LH3DRender::g_b_active_g_alpha_ref = false;
}

PhysicsObject* Scaffold::InitialisePhysicsFromHand(LHPoint& velocity, LHPoint& angular_velocity,
                                                   GInterfaceStatus* status, Object* thrower, bool32_t dont_replant)
{
	if (DestroyWhenFinished)
		DestroyThingsInWay();
	PhysicsObject* physics =
		Object::InitialisePhysicsFromHand(velocity, angular_velocity, status, thrower, dont_replant);
	if (physics != NULL)
		BuildOnLanding = (physics->Flags & PHYSICS_OBJECT_FLAG_LANDED) && !dont_replant;
	return physics;
}

// BW1W120 006ea910 BW1M119 01147bb0
bool32_t Scaffold::CanBecomeAPhysicsObject()
{
	if (object.Get() != NULL)
	{
		Workshop* workshop = dynamic_cast<Workshop*>(object.Get());
		if (workshop != NULL && workshop->ScaffoldSlots[WorkshopPosition] == SCAFFOLD_WORKSHOP_SLOT_LOCKED)
			return false;
	}
	if (building_site != NULL)
		return false;
	return MobileObject::CanBecomeAPhysicsObject();
}

// BW1W120 006ea950 BW1M119 01147a60
bool32_t Scaffold::IsPlannedValid(PLANNED_TYPE type)
{
	PlannedAbode* planned = (type == PLANNED_TYPE_0) ? Planned : SecondPlanned;
	return planned != NULL && planned->IsAvailable() && planned->GetInfo() != NULL;
}

// BW1W120 006ea9b0 BW1M119 011479f0
void Scaffold::SetPlannedInvalid(PLANNED_TYPE type)
{
	if (type == PLANNED_TYPE_0)
		Planned->info = NULL;
	if (SecondPlanned != NULL)
		SecondPlanned->info = NULL;
}

// BW1W120 006ea9f0 BW1M119 01147810
void Scaffold::SetPlannedAbode(PlannedAbode* planned)
{
	Planned = planned;
	if (IsPlannedValid(PLANNED_TYPE_0))
		SetHandObjectMesh(HandObject, Planned);
}

// BW1W120 006eaa40 BW1M119 01147750
bool32_t Scaffold::OnlyRecentlyPlaced()
{
	uint32_t elapsed = 0;
	if (PlacedGameTurn > 0)
		elapsed = GGame::g_game->GetGameTurn() - PlacedGameTurn;
	if (elapsed >= GetRecentlyPlacedTurns((const GScaffoldInfo*)info) && BuildingType == (ABODE_NUMBER)-1)
		return false;
	return true;
}

SCRIPT_OBJECT_TYPE Scaffold::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_SCAFFOLD;
}

PHYSICS_CONSTANTS_TYPE Scaffold::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_MOVABLE_SCAFFOLD;
}

bool32_t Scaffold::IsAvailableToBeBuiltWith()
{
	return building_site == NULL;
}

void Scaffold::ReactToPhysicsImpact(PhysicsObject* param_1, bool param_2) {}

uint32_t Scaffold::GetOverwritePickUpToolTip()
{
	return HELP_TEXT_TOOLTIP_SCAFFOLD_VALUE;
}

float Scaffold::GetUpdateOfBoredomValue(Reaction* param_1, GameThingWithPos* param_2)
{
	return -1.0f;
}

void Scaffold::SetCombinedTown(Scaffold* other)
{
	Town* combined = GetCombinedTown(other);
	town = combined;
	other->town = combined;
}

PlannedAbode* Scaffold::GetPlannedAbodeForBuilding(Town* town)
{
	if (IsPlannedValid(PLANNED_TYPE_1))
	{
		SwapPlannedAbodes();
	}
	return Planned;
}

Scaffold::Scaffold(const MapCoords& coords, const GScaffoldInfo* info, Object* parent, float y_angle, float scale)
	: MobileObject(coords, info, parent, y_angle, scale)
{
	SetToZero();
}

Scaffold::~Scaffold() {}

Scaffold* Scaffold::Create(const MapCoords& coords, const GScaffoldInfo* info, Town* town, Object* parent,
                           float y_angle, float scale)
{
	Scaffold* scaffold = NEW(66) Scaffold(coords, info, parent, y_angle, scale);
	if (scaffold != NULL)
	{
		scaffold->town = town;
		scaffold->CallVirtualFunctionsForCreation(coords);
		scaffold->SetPlannedAbode(PlannedAbode::CreateNoInit(coords, NULL, NULL, 0.0f, 1.0f));
		scaffold->SecondPlanned = PlannedAbode::CreateNoInit(coords, NULL, NULL, 0.0f, 1.0f);
	}
	return scaffold;
}

uint32_t Scaffold::ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant)
{
	return Object::ThrowObjectFromHand(status, dont_replant);
}

bool32_t Scaffold::IsResourceStore(RESOURCE_TYPE type)
{
	return type == RESOURCE_TYPE_WOOD && !IsAvailableToBeBuiltWith();
}

// BW1W120 006eaec0
bool32_t Scaffold::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	if (building_site == NULL)
		return false;
	DoDeleteObjectAndTakeResource(object, status);
	return true;
}

// BW1W120 006eaef0 BW1M119 01146dc0
uint32_t Scaffold::AddResource(RESOURCE_TYPE type, uint32_t amount, GInterfaceStatus* status, bool poisoned,
                               const MapCoords* coords, int from_other_player)
{
	if (building_site == NULL)
		return 0;
	return building_site->AddResource(type, amount, status, poisoned, coords, from_other_player);
}

// BW1W120 006eaf30 BW1M119 01146b10
uint32_t Scaffold::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char     text[200];
	char     coord_text[200];
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		if (object.Get() != NULL)
			return 0;
		int townId = GetTown() != NULL ? (int)GetTown()->ID : -1;
		int scaleText = (int)(GetScale() * SCAFFOLD_TEXT_SCALE);
		int angleText = (int)(GetYAngle() * SCAFFOLD_TEXT_SCALE);
		int typeIndex = (int)((const GScaffoldInfo*)info - GScaffoldInfo::GetInfo());
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_SCAFFOLD), townId,
		        relative.ConvertToText(coord_text), typeIndex, angleText, scaleText);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

PhysicsInitialisation Scaffold::InitialisePhysics(const LHPoint& velocity, const LHPoint& angular_velocity,
                                                  Object* thrower, bool create_physics, GInterfaceStatus* status)
{
	PhysicsInitialisation result =
		Object::InitialisePhysics(velocity, angular_velocity, thrower, create_physics, status);
	if (result.Physics != NULL && object.Get() != NULL)
		object->ScaffoldMoved(this);
	return result;
}