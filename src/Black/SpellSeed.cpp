#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include "SpellSeed.h"

#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>     /* For LH3DMesh::GetPackedMesh */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <chlasm/AllMeshes.h>     /* For MSH_DUMMY */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <chlasm/LHSample.h>

#include "Alignment.h"
#include "Game3DObject.h"
#include "GJUtils.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicInfo.h"
#include "Player.h"
#include "Game.h"
#include "HelpProfile.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "MagicEffectInfo.h"
#include "Spell.h"
#include "SpellSeedInfo.h"
#include "WorshipSpellIcon.h"
#include "Audio.h"
#include "ControlHand.h"
#include "Global.h"
#include "JPSysInterface.h"
#include "PSysHandFX.h"
#include "ToolTips.h"
#include "WorshipSite.h"
#include "GameInfo.h"
#include "GameReturns.h"
#include "SpellSystemInfo.h"
#include "GestureSystemPacketData.h"
#include "ParticleContainer.h"
#include "PSysProcessInfo.h"
#include "GameOSFile.h"
#include "Landscape.h"
#include "MagicFireBall.h"
#include "Influence.h"
#include "OneOffSpellSeed.h"
#include "WorshipTotem.h"
#include "MobileObjectInfo.h"
#include "Setup.h"
#include "SpellSeedGraphic.h"
#include "MapCoordsMeters.h" /* For MapCoords::MetersX */

void SpellSeed::ReplaceMeshGivenSeedType(SPELL_SEED_TYPE type, Game3DObject* object, GPlayer* player)
{
	if (type == SPELL_SEED_TYPE_FOOD ||
	    (type >= SPELL_SEED_TYPE_CREATURE_SPELL_FREEZE && type <= SPELL_SEED_TYPE_CREATURE_SPELL_ITCHY))
	{
		object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
	}
	else if (type == SPELL_SEED_TYPE_BEAM_EXPLOSION)
	{
		MaterialProperties props;
		props.Additive = true;
		props.AlphaBlend = false;
		props.cull = false;
		props.ApplyToMesh = true;
		props.Transparent = true;
		GJUtils::SetMaterialProperties(object->GetMesh(), props);
		object->SetNeedSorting(true);
	}
	else if (type == SPELL_SEED_TYPE_FLOCK_FLYING)
	{
		GMagicFlockFlyingInfo* info = dynamic_cast<GMagicFlockFlyingInfo*>(GMagicInfo::Infos[MAGIC_TYPE_FLOCK_FLYING]);
		if (info != NULL)
		{
			float alignment = player != NULL ? player->alignment->Value : 0.0f;
			object->SetMesh(LH3DMesh::GetPackedMesh(info->GetMeshFromAlignment(alignment)), NULL, NULL);
		}
	}
}

SpellSeed::SpellSeed()
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
}

SpellSeed::SpellSeed(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status, POWER_UP_TYPE power_up,
                     float scale)
	: Object(coords, icon->seed_info.Get())
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = scale;
	if (icon != NULL)
	{
		Icon = icon;
		SeedInfo = icon->seed_info.Get();
		Status = status;
		icon->AddSpell(this);
		Creator = icon;
	}
	SetScale(icon->GetScale() * GetSpellSeedInfo()->DrawScale);
}

SpellSeed::SpellSeed(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
                     POWER_UP_TYPE power_up, float scale)
	: Object(coords, info)
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = scale;
	Icon = NULL;
	SeedInfo = info;
	Status = status;
	Creator = status->GetPlayer();
	StoredSpellMagnitude = 0.0f;
	StoredSpellLife = 0.0f;
	field_0x78 = 0.0f;
	ChantStore = 0.0f;
	StoredMaxObjectsToCreate = -1;
	SetScale(GetSpellSeedInfo()->DrawScale);
}

SpellSeed::~SpellSeed() {}

void SpellSeed::SetToZero()
{
	PowerUp = POWER_UP_TYPE_NONE;
	RecastAllowed = false;
	field_0x71 = 0;
	SpellSeedFlags = 0;
	SpellLink = NULL;
	PSysPower = 1.0f;
	DurationMultiplier = 1.0f;
	DrawnInHand = false;
	HandFrames = 0;
	SelectedMagicType = MAGIC_TYPE_NONE;
	IsOneShotSpell = false;
	StoredSpellMagnitude = 0.0f;
	StoredSpellLife = 0.0f;
	field_0x78 = 0.0f;
	ChantStore = 0.0f;
	StoredMaxObjectsToCreate = 0;
}

SpellSeed* SpellSeed::Create(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float power)
{
	SpellSeed* seed = NEW(189) SpellSeed(coords, icon, status, power_up, power);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

SpellSeed* SpellSeed::Create(const MapCoords& coords, const GSpellSeedInfo* info, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float power)
{
	SpellSeed* seed = NEW(202) SpellSeed(coords, info, status, power_up, power);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon = NULL;
}

void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

void SpellSeed::SetSpellLink(Spell* spell)
{
	SpellLink = spell;
	if (spell != NULL)
	{
		RecastAllowed = true;
	}
}

void SpellSeed::ClearSpellLink()
{
	Spell* spell = SpellLink.Get();
	if (spell == NULL)
	{
		return;
	}
	GMagicInfo* info = spell->GetMagicInfo();
	if (info != NULL && info->ImmersionEnabled && GetInterfaceStatus() == GGame::g_game->MyInterface()->status)
	{
		GGame::g_game->MyInterface()->StopImmersion(info->ImmersionEffect);
	}
	SpellLink = NULL;
	if (spell->SpellSeedLink == this)
	{
		spell->ClearSpellSeedLink();
		spell->CloseDown();
	}
	else
	{
		spell->CloseParticleSystem();
	}
}

void SpellSeed::ToBeDeleted(bool32_t delete_now)
{
	ClearSpellIconLink();
	ClearSpellLink();
	Object::ToBeDeleted(delete_now);
}

GPlayer* SpellSeed::GetPlayer() const
{
	if (Status == NULL)
	{
		return NULL;
	}
	return Status->GetPlayer();
}

GInterfaceStatus* SpellSeed::GetInterfaceStatus()
{
	return Status;
}

SPELL_SEED_TYPE SpellSeed::GetSeedType() const
{
	return GSpellSeedInfo::GetTypeFromInfo(GetSpellSeedInfo());
}

#define SPELL_SEED_MAX_POWER               1.5f
#define SPELL_SEED_SECONDS_PER_MILLISECOND 0.001f

// Sample numbers of the voice that announces each power up level.
#define SPELL_SEED_POWER_UP_SAMPLE_BASE     0xa
#define SPELL_SEED_POWER_UP_PLAY_TYPE       2
#define SPELL_SEED_TRIBAL_POWER_SAMPLE_BASE 0x1b
#define SPELL_SEED_IMMERSION_ITERATIONS     0x80000000

GMagicInfo* SpellSeed::GetMagicInfo() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

PARTICLE_TYPE SpellSeed::GetInHandParticleType() const
{
	return GetMagicInfo()->InHandParticleType;
}

bool SpellSeed::IsDrawAtGraspPos()
{
	return GetSpellSeedInfo()->DrawAtGraspPos == true;
}

bool SpellSeed::IsSpellCastInHand() const
{
	return GetSpellSeedInfo()->HandEffect == 0;
}

bool SpellSeed::IsSpellKeptInHand() const
{
	return GetSpellSeedInfo()->KeptInHand;
}

bool32_t SpellSeed::IsThisSeedDeletedOnceCast()
{
	return GetSpellSeedInfo()->DeletedOnceCast;
}

float SpellSeed::SetChantStore(float amount)
{
	ChantStore = amount;
	field_0x78 = amount;
	return amount;
}

float SpellSeed::AddToChantStore(float amount)
{
	return SetChantStore(ChantStore + amount);
}

float SpellSeed::GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate();
}

float SpellSeed::GetChantNeededForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetChantRequiredForSpellSeed(power_up) - ChantStore;
}

float SpellSeed::GetPower() const
{
	float power = ChantStore / GetMagicInfo()->GetChantsRequiredToCreate();
	if (power > SPELL_SEED_MAX_POWER)
	{
		power = SPELL_SEED_MAX_POWER;
	}
	return power;
}

WorshipSite* SpellSeed::GetWorshipSite()
{
	if (Icon.Get() == NULL)
	{
		return NULL;
	}
	return Icon->GetWorshipSite();
}

SpellSeed* SpellSeed::IsSpellSeed()
{
	return this;
}

SCRIPT_OBJECT_TYPE SpellSeed::GetScriptObjectType()
{
	return IsOneShotSpell ? SCRIPT_OBJECT_TYPE_ONE_SHOT_SPELL : SCRIPT_OBJECT_TYPE_SPELL_SEED;
}

HOLD_TYPE SpellSeed::GetHoldType()
{
	return DrawnInHand ? GetSpellSeedInfo()->HoldType : HOLD_TYPE_MAGIC;
}

float SpellSeed::GetHoldRadius()
{
	return GetScale() * GetSpellSeedInfo()->HoldRadiusMultiplier;
}

float SpellSeed::GetHoldLoweringMultiplier()
{
	return GetSpellSeedInfo()->HoldLoweringMultiplier;
}

float SpellSeed::GetHoldYRotate()
{
	return GetSpellSeedInfo()->HoldYRotate;
}

MESH_LIST SpellSeed::GetMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

IMMERSION_EFFECT_TYPE SpellSeed::GetInHandImmersionTexture()
{
	return GetMagicInfo()->MagicType == MAGIC_TYPE_FIREBALL ? IMMERSION_EFFECT_TYPE_BURNING
	                                                        : IMMERSION_EFFECT_TYPE_NONE;
}

void SpellSeed::SetWaitBeforeActive(bool wait)
{
	if (wait)
	{
		HandFrames = 0;
		DrawnInHand = false;
	}
	else
	{
		DrawnInHand = true;
	}
}

void SpellSeed::SetPowerUp(POWER_UP_TYPE power_up)
{
	bool decreased = power_up < PowerUp;
	PowerUp = power_up;
	float surplus = -GetChantNeededForSpellSeed(power_up);
	if (surplus > 0.0f)
	{
		WorshipSite* site = GetWorshipSite();
		if (site != NULL)
		{
			site->ChantStore += surplus;
			SetChantStore(ChantStore - surplus);
		}
	}
	if (Status == GGame::g_game->MyInterface()->status)
	{
		ToolTips::ForceToolTips(GetMagicInfo()->GetMagicEffectInfo()->ToolTip, 0);
		CHand* hand = GetPlayer()->GetRenderHand();
		hand->SpellInHandStart(this);
		PHandFX* handFx = reinterpret_cast<PHandFX*>(hand->HandFx);
		handFx->SetPULevel(PowerUp + 1, true);
		if (!decreased)
		{
			handFx->AddSpellToHandVisuals(false);
		}
	}
	GJPSysInterface::LoadFileData(GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->ParticleType);
	GGlobal::Global.audio->PlaySoundEffect(this, SPELL_SEED_POWER_UP_SAMPLE_BASE + PowerUp,
	                                       SPELL_SEED_POWER_UP_PLAY_TYPE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_SPELL_DIALOG);
}

bool32_t SpellSeed::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) && GetPlayer()->IsNeutral())
	{
		return true;
	}
	return GetPlayer() == status->GetPlayer() && IsAvailable();
}

uint32_t SpellSeed::ApplyToWorshipSite(WorshipSite* site)
{
	site->ChantStore += ChantStore;
	SetChantStore(0.0f);
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

uint32_t SpellSeed::ApplyToWorshipSite()
{
	WorshipSpellIcon* icon = Icon.Get();
	if (icon != NULL && icon->GetWorshipSite() != NULL)
	{
		return ApplyToWorshipSite(icon->GetWorshipSite());
	}
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

TRIBE_TYPE SpellSeed::GetTribalPowerTribe() const
{
	return GetMagicInfo()->GetMagicEffectInfo()->GetTribalPowerTribe(GetPlayer());
}

bool32_t SpellSeed::StoreChantsAndAgeFromSpell()
{
	Spell* spell = SpellLink.Get();
	if (spell == NULL)
	{
		StoredSpellLife = -1.0f;
		StoredSpellMagnitude = 0.0f;
		StoredMaxObjectsToCreate = -1;
		return true;
	}
	StoredSpellLife = spell->Life;
	SetChantStore(StoredSpellLife);
	StoredSpellMagnitude = spell->Age;
	StoredMaxObjectsToCreate = spell->GetMaxObjectsToCreate();
	ClearSpellLink();
	RecastAllowed = false;
	return spell->HasEnoughChantsAndLifeForRecast() != false;
}

bool32_t SpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	SetPowerUp(PowerUp);
	if (status == GGame::g_game->MyInterface()->status)
	{
		GGame::g_game->help_profile->Trigger(SpellLink.Get() != NULL ? HELP_EVENT_TYPE_13 : HELP_EVENT_TYPE_12);
	}
	if (!StoreChantsAndAgeFromSpell() || (SpellSeedFlags & SPELL_SEED_FLAG_DISABLED))
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	status->SetLastSpellGained(GetSeedType());
	SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
	SelectedMagicType = MAGIC_TYPE_NONE;
	RecastAllowed = false;
	HandFrames = 0;
	DrawnInHand = true;
	ClearSpellLink();
	if (status == GGame::g_game->MyInterface()->status)
	{
		GJPSysInterface::LoadFileData(GetMagicInfo()->ParticleType);
		TRIBE_TYPE tribe = GetTribalPowerTribe();
		if (tribe != TRIBE_TYPE_NONE)
		{
			reinterpret_cast<PHandFX*>(GGame::g_game->MyInterface()->GetRenderHand()->HandFx)
				->StartTribalPowerRing(tribe);
		}
	}
	return true;
}

bool32_t SpellSeed::InterfaceSetOutMagicHand(GInterfaceStatus* status)
{
	status->SetLastSpellGained(GetSeedType());
	if (Icon.Get() != NULL)
	{
		Icon->CancelCharge(status);
	}
	if (status == GGame::g_game->MyInterface()->status)
	{
		CHand*   hand = GGame::g_game->MyInterface()->GetRenderHand();
		PHandFX* handFx = reinterpret_cast<PHandFX*>(hand->HandFx);
		hand->SpellInHandStop();
		handFx->SetPULevel(0, false);
		handFx->StopTribalPowerRing();
	}
	return true;
}

uint32_t SpellSeed::ProcessInHand()
{
	if (HandFrames == 0 && GetInterfaceStatus() == GGame::g_game->MyInterface()->status && GetWorshipSite() != NULL)
	{
		GetInterfaceStatus()->GetInterface()->StartPowerUpSystem();
	}
	HandFrames++;
	if (!DrawnInHand && HandFrames * GGameInfo::Info.MillisecondsPerGameTurn * SPELL_SEED_SECONDS_PER_MILLISECOND >
	                        GSpellSystemInfo::GetInfo()->SeedActiveDelay)
	{
		DrawnInHand = true;
		if (GetInterfaceStatus() == GGame::g_game->MyInterface()->status)
		{
			GetInterfaceStatus()->GetInterface()->InterfaceActionForceToNormal();
		}
	}
	if (SpellLink.Get() != NULL && SpellLink->ClosedDown)
	{
		ToBeDeleted(false);
	}
	return Object::ProcessInHand();
}

uint32_t SpellSeed::RemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	WorshipSite* site = coords.FindWorshipSite();
	if (site != NULL)
	{
		return ApplyToWorshipSite(site);
	}
	return GAME_RETURNS_PLACE_ON_MAP;
}

bool32_t SpellSeed::ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	return coords.IsLand();
}

uint32_t SpellSeed::ValidForLockedApplyProcess(GInterfaceStatus* status)
{
	return IsSpellCastInHand();
}

uint32_t SpellSeed::ApplyUnlockProcess(GInterfaceStatus* status)
{
	if (IsThisSeedDeletedOnceCast() || !StoreChantsAndAgeFromSpell())
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return true;
}

uint32_t SpellSeed::ThrowObjectFromHand(GInterfaceStatus* status, int dont_replant)
{
	if (dont_replant && ApplyToWorshipSite() == GAME_RETURNS_RESOURCE_TAKEN)
	{
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return Object::ThrowObjectFromHand(status, dont_replant);
}

void SpellSeed::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetDetailMesh(0)), LH3DMesh::GetPackedMesh(GetDetailMesh(1)),
	                      LH3DMesh::GetPackedMesh(GetDetailMesh(2)));
	SetXYZAnglesAndScale(GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	ReplaceMeshGivenSeedType(GetSeedType(), Game3dObject, GetPlayer());
}

bool32_t SpellSeed::CanCast(const MapCoords& coords, GPlayer* player) const
{
	if (!GetMagicInfo()->IsCastRuleOKAtPos(coords, GetPlayer()))
	{
		return false;
	}
	return GetMagicInfo()->CanCast(coords, Creator);
}

uint32_t SpellSeed::ValidToApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords)
{
	if (!DrawnInHand)
	{
		return false;
	}
	return CanCast(coords, status->GetPlayer());
}

void SpellSeed::DoPreCastThings(const GMagicInfo* info, PSysProcessInfo* process_info, SpellCastData* cast_data)
{
	SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
	ClearSpellLink();
	GInterfaceStatus* status = GetInterfaceStatus();
	status->UpdateSpellInfo(NULL, process_info);
	process_info->GesturePosition = status->HandPhysics.HandPos;
	process_info->HandVelocity = status->HandPhysics.ThrowVelocity;
	process_info->GestureAngularVelocity = status->HandPhysics.ThrowAngularVelocity.y;
	cast_data->Duration = info->GetTimerWhenPlayerCasting() * DurationMultiplier;
	cast_data->Life = info->GetMagicEffectInfo()->Life * DurationMultiplier;
	if (info->SpellSeedType == SPELL_SEED_TYPE_FIRE)
	{
		cast_data->Radius = 1.0f;
	}
}

void SpellSeed::DoPostCastThings(const MapCoords& coords, Spell* spell)
{
	TRIBE_TYPE tribe = GetTribalPowerTribe();
	if (tribe != TRIBE_TYPE_NONE)
	{
		if (GetInterfaceStatus() == GGame::g_game->MyInterface()->status)
		{
			reinterpret_cast<PHandFX*>(GGame::g_game->MyInterface()->GetRenderHand()->HandFx)
				->ReleaseOrCreateTribalPowerRing(tribe);
		}
		else
		{
			LHPoint position(coords.MetersX(), coords.altitude, coords.MetersZ());
			PSysHandFX::CreateTribalPowerColumn(tribe, position, GetPlayer()->GetPlayerColour());
		}
		GGlobal::Global.audio->PlaySoundEffect(NULL, SPELL_SEED_TRIBAL_POWER_SAMPLE_BASE + tribe,
		                                       SPELL_SEED_POWER_UP_PLAY_TYPE, 0, false, false,
		                                       AUDIO_SFX_BANK_TYPE_SPELL_DIALOG);
	}
	if (Icon.Get() != NULL)
	{
		Icon->CancelCharge(GetInterfaceStatus());
	}
	if (spell == NULL)
	{
		return;
	}
	spell->SetInterfaceCasting(GetInterfaceStatus());
	SelectedMagicType = spell->magic_type;
	if (StoredSpellLife >= 0.0f)
	{
		spell->Life = StoredSpellLife;
		spell->InitialLife = StoredSpellLife;
		spell->Age = StoredSpellMagnitude;
	}
	SetChantStore(0.0f);
	GMagicInfo* magicInfo = spell->GetMagicInfo();
	if (GetInterfaceStatus() == GGame::g_game->MyInterface()->status)
	{
		GGame::g_game->help_profile->Trigger(magicInfo->AsMagicCreatureSpellInfo() != NULL ? HELP_EVENT_TYPE_10
		                                                                                   : HELP_EVENT_TYPE_9);
	}
	if (!IsSpellCastInHand())
	{
		Pos = spell->SpellCastPos;
	}
	if (spell->SpellSeedLink == NULL)
	{
		spell->SpellSeedLink = this;
	}
	SetSpellLink(spell);
	GetInterfaceStatus()->GetInterface()->StartImmersion(magicInfo->ImmersionEffect, SPELL_SEED_IMMERSION_ITERATIONS);
}

bool32_t SpellSeed::Cast(const MapCoords& coords, Spell** out_spell, GestureSystemPacketData* packet)
{
	Spell*      spell = SpellLink.Get();
	GMagicInfo* info = SelectedMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[SelectedMagicType] : GetMagicInfo();
	if (spell == NULL)
	{
		if (RecastAllowed == true)
		{
			*out_spell = NULL;
			return false;
		}
	}
	else if (IsSpellCastInHand())
	{
		*out_spell = spell;
		return true;
	}
	SpellCastData cast_data;
	cast_data.Radius = packet->Size;
	cast_data.Life = 0.0f;
	cast_data.Duration = 0.0f;
	cast_data.Target = StoredMaxObjectsToCreate;
	PSysProcessInfo process_info;
	DoPreCastThings(info, &process_info, &cast_data);
	bool32_t cast = info->Cast(coords, Creator, &cast_data, &spell, process_info);
	if (cast)
	{
		DoPostCastThings(coords, spell);
	}
	*out_spell = spell;
	return cast;
}

uint32_t SpellSeed::ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
                                        GestureSystemPacketData* packet)
{
	Spell* spell = NULL;
	if (!CanCast(coords, status->GetPlayer()) || !Cast(coords, &spell, packet))
	{
		return false;
	}
	if (spell != NULL && IsSpellKeptInHand())
	{
		return true;
	}
	if (spell != NULL)
	{
		GParticleContainer::CreateSpotVisual(spell->Pos, SPOT_VISUAL_SPELL_SUCCEED_CAST, 1.0f, spell);
	}
	return GAME_RETURNS_REMOVE_FROM_HAND;
}

#define ONE_OFF_SPELL_SEED_MESH_PATH               ".\\data\\spells\\meshes\\O_Bibble_up.l3d"
#define ONE_OFF_SPELL_SEED_FRAME_COUNT             16.0f
#define ONE_OFF_SPELL_SEED_FRAMES_PER_MILLISECOND  0.018f
#define ONE_OFF_SPELL_SEED_ANIMATION_COLUMNS       4
#define ONE_OFF_SPELL_SEED_UV_STEP                 0.25f
#define ONE_OFF_SPELL_SEED_GRAPHIC_SCALE           0.6f
#define ONE_OFF_SPELL_SEED_MAP_UNITS_PER_METRE     6553.6f
#define ONE_OFF_SPELL_SEED_IMMERSION_ITERATIONS    0x80000000
#define ONE_OFF_SPELL_SEED_TEXT_LENGTH             0x144
#define ONE_OFF_SPELL_SEED_TAP_SAMPLE              LH_SAMPLE_G_SPELLBUBBLEPOP_04
#define ONE_OFF_SPELL_SEED_SECONDS_PER_MILLISECOND 0.001f

#define SPELL_SEED_DEBUG_TEXT                  "SpellSeed:"
#define SPELL_SEED_HAND_DRAW_TYPE_MESH         1
#define SPELL_SEED_DISPENSER_SEED_HEIGHT_SCALE 1.2f
#define SPELL_SEED_DISPENSER_SPOT_SCALE        1.0f
#define SPELL_SEED_DISPENSER_POWER_UP_SCALE    1.0f
#define SPELL_SEED_WORSHIP_SITE_RESULT         3
#define SPELL_SEED_SPOT_SCALE                  1.0f

char* SpellSeed::GetDebugText()
{
	return (char*)SPELL_SEED_DEBUG_TEXT;
}

bool SpellSeed::IsG3DObjectDrawnInHand()
{
	return GetMagicInfo()->HandDrawType == SPELL_SEED_HAND_DRAW_TYPE_MESH;
}

uint32_t SpellSeed::ApplyOnlyAfterRecSystem()
{
	return GetSpellSeedInfo()->ThrownSpell == 1;
}

bool32_t SpellSeed::CanCastAtPosition(const MapCoords& coords) const
{
	return GetMagicInfo()->IsCastRuleOKAtPos(coords, GetPlayer()) != 0;
}

bool32_t SpellSeed::ValidToApplyToMagicFireBall(GPlayer* player, Object* object) const
{
	return GetSeedType() == SPELL_SEED_TYPE_FIRE && object->IsMagicFireBall();
}

bool32_t SpellSeed::ApplyToMagicFireBall(GPlayer* player, Object* object)
{
	if (!ValidToApplyToMagicFireBall(player, object))
	{
		return false;
	}
	return dynamic_cast<MagicFireBall*>(object)->DeleteAndPutIntoSpellSeed(this) != 0;
}

bool32_t SpellSeed::ValidToApplyToWorshipSite(GPlayer* player, Object* object) const
{
	if (!object->IsSpellSeedReturnPoint())
	{
		return false;
	}
	WorshipSite* site = NULL;
	if (WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object))
	{
		site = totem->Site.Get();
	}
	else if (SpellIcon* icon = dynamic_cast<SpellIcon*>(object))
	{
		site = icon->GetWorshipSite();
	}
	return site != NULL && site->GetSpellIconFromSpellSeedInfo(GetSpellSeedInfo()) != NULL;
}

uint32_t SpellSeed::ApplyToWorshipSite(GPlayer* player, Object* object)
{
	if (!ValidToApplyToWorshipSite(player, object))
	{
		return false;
	}
	if (WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object))
	{
		WorshipSite* site = totem->Site.Get();
		return site != NULL ? ApplyToWorshipSite(site) : 0;
	}
	SpellIcon* icon = dynamic_cast<SpellIcon*>(object);
	if (icon == NULL)
	{
		return false;
	}
	bool         different_seed = icon->seed_info.Get() != GetSpellSeedInfo();
	WorshipSite* site = icon->GetWorshipSite();
	if (site != NULL)
	{
		site->AddToChantStore(ChantStore);
	}
	SetChantStore(0.0f);
	ToBeDeleted(false);
	GInterfaceStatus* status = GetInterfaceStatus();
	status->ValidateHands();
	WorshipSpellIcon* worship_icon = icon->GetWorshipSpellIcon();
	if (different_seed && icon->GetPlayer() == GetPlayer() && worship_icon != NULL &&
	    worship_icon->ValidForPutFullyChargedPowerUpSeedInHand(status) == 1)
	{
		worship_icon->PutFullyChargedPowerUpSeedInHand(status);
	}
	return SPELL_SEED_WORSHIP_SITE_RESULT;
}

bool32_t SpellSeed::ValidToApplyToSpellDispenser(GPlayer* player, Object* object) const
{
	return SelectedMagicType == MAGIC_TYPE_NONE && object->IsSpellDispenser();
}

bool32_t SpellSeed::ApplyToSpellDispenser(GPlayer* player, Object* object)
{
	if (!object->IsSpellDispenser())
	{
		return false;
	}
	MapCoords pos = object->Pos;
	pos.altitude += object->GetHeight() * SPELL_SEED_DISPENSER_SEED_HEIGHT_SCALE;
	OneOffSpellSeed::Create(pos, GetSeedType(), PowerUp, SPELL_SEED_DISPENSER_POWER_UP_SCALE);
	SetChantStore(0.0f);
	ToBeDeleted(false);
	GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_OBJECT_APPEAR, SPELL_SEED_DISPENSER_SPOT_SCALE, NULL);
	return true;
}

bool32_t SpellSeed::CanCast(Object* object, GPlayer* player) const
{
	if (object->GetPlayer() == player && object->IsSpellSeedReturnPoint())
	{
		if (object->IsSpellDispenser())
		{
			return ValidToApplyToSpellDispenser(player, object);
		}
		return ValidToApplyToWorshipSite(player, object);
	}
	if (object->IsMagicFireBall())
	{
		return ValidToApplyToMagicFireBall(player, object);
	}
	if (GetSpellSeedInfo()->AppliesToObjects && CanCastAtPosition(object->Pos))
	{
		return GetMagicInfo()->CanCast(object, GetCreator());
	}
	return false;
}

uint32_t SpellSeed::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	if (!DrawnInHand)
	{
		return false;
	}
	if (object->IsScriptHighlight())
	{
		return false;
	}
	return CanCast(object, status->GetPlayer());
}

bool32_t SpellSeed::Cast(Object* object, Spell** out_spell, GestureSystemPacketData* packet)
{
	Spell*      spell = SpellLink.Get();
	GMagicInfo* info = SelectedMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[SelectedMagicType] : GetMagicInfo();
	if (spell == NULL)
	{
		if (RecastAllowed == true)
		{
			*out_spell = NULL;
			return false;
		}
	}
	else if (IsSpellCastInHand())
	{
		*out_spell = spell;
		return true;
	}
	SpellCastData cast_data;
	cast_data.Radius = packet->Size;
	cast_data.Life = 0.0f;
	cast_data.Duration = 0.0f;
	cast_data.Target = StoredMaxObjectsToCreate;
	PSysProcessInfo process_info;
	DoPreCastThings(info, &process_info, &cast_data);
	bool32_t cast = info->Cast(object, Creator, &cast_data, &spell, process_info);
	if (cast)
	{
		DoPostCastThings(object->Pos, spell);
	}
	*out_spell = spell;
	return cast;
}

uint32_t SpellSeed::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* packet)
{
	Spell* spell = NULL;
	if (!CanCast(object, status->GetPlayer()))
	{
		return false;
	}
	if (object->IsSpellDispenser())
	{
		return ApplyToSpellDispenser(status->GetPlayer(), object);
	}
	if (ValidToApplyToWorshipSite(status->GetPlayer(), object))
	{
		return ApplyToWorshipSite(status->GetPlayer(), object);
	}
	if (ValidToApplyToMagicFireBall(status->GetPlayer(), object))
	{
		return ApplyToMagicFireBall(status->GetPlayer(), object);
	}
	if (!Cast(object, &spell, packet))
	{
		return false;
	}
	if (spell != NULL && IsSpellKeptInHand())
	{
		return true;
	}
	GParticleContainer::CreateSpotVisual(object->Pos, SPOT_VISUAL_SPELL_SUCCEED_CAST, SPELL_SEED_SPOT_SCALE, spell);
	return GAME_RETURNS_REMOVE_FROM_HAND;
}

bool32_t SpellSeed::IsDrawFromSpell()
{
	if (IsObjectInMap() || IsSpellCastInHand() || IsSpellKeptInHand())
	{
		return false;
	}
	if (!GetSpellSeedInfo()->field_0x11c[1])
	{
		return false;
	}
	if (SpellLink.Get() != NULL && SpellLink->ClosedDown)
	{
		return false;
	}
	return Icon.Get() != NULL;
}

void SpellSeed::ProcessFromSpell()
{
	if (IsDrawFromSpell() &&
	    Influence::CalculatePlayerInfluence(Pos, GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT, true) <= 0.0f &&
	    SpellLink.Get() != NULL && !SpellLink->ClosedDown)
	{
		SpellLink->CloseDown();
	}
}

void SpellSeed::DrawFromSpell()
{
	if (!IsDrawFromSpell() || SpellLink.Get() == NULL)
	{
		return;
	}
	MapCoords pos = Pos;
	pos.altitude = Pos.GetAltitudeOfHighestObjectExcluding(this, true);
	SpellLink->AdjustSpellSeedPos(&pos);
	LHPoint point;
	GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(pos, point);
	point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(pos, &Game3dObject->color, &Game3dObject->specular);
	Game3dObject->LH3DObject::SetPosition(point, 0.0f, 1.0f);
	Game3dObject->AddForDrawing(this);
}

bool32_t SpellSeed::Save(GameOSFile& file)
{
	if (!Object::Save(file))
	{
		return false;
	}
	file.WriteIt(PowerUp);
	file.WriteIt(SpellSeedFlags);
	file.WriteInfo(SeedInfo);
	file.WritePtr((GameThing*)Icon.Get());
	file.WritePtr(Creator);
	file.WritePtr((GameThing*)SpellLink.Get());
	file.WritePtr(Status);
	file.WriteIt(RecastAllowed);
	file.WriteIt(field_0x71);
	file.WriteIt(ChantStore);
	file.WriteIt(field_0x78);
	file.WriteIt(StoredSpellLife);
	file.WriteIt(StoredSpellMagnitude);
	file.WriteIt(StoredMaxObjectsToCreate);
	file.WriteIt(PSysPower);
	file.WriteIt(DurationMultiplier);
	file.WriteIt(DrawnInHand);
	file.WriteIt(HandFrames);
	file.WriteIt(SelectedMagicType);
	file.WriteIt(IsOneShotSpell);
	return true;
}

bool32_t SpellSeed::Load(GameOSFile& file)
{
	if (!Object::Load(file))
	{
		return false;
	}
	file.ReadIt(PowerUp);
	file.ReadIt(SpellSeedFlags);
	file.ReadInfo((const GBaseInfo**)&SeedInfo);
	file.ReadPtr((GameThing**)&Icon);
	file.ReadPtr(&Creator);
	file.ReadPtr((GameThing**)&SpellLink);
	file.ReadPtr((GameThing**)&Status);
	file.ReadIt(RecastAllowed);
	file.ReadIt(field_0x71);
	file.ReadIt(ChantStore);
	file.ReadIt(field_0x78);
	file.ReadIt(StoredSpellLife);
	file.ReadIt(StoredSpellMagnitude);
	file.ReadIt(StoredMaxObjectsToCreate);
	file.ReadIt(PSysPower);
	file.ReadIt(DurationMultiplier);
	file.ReadIt(DrawnInHand);
	file.ReadIt(HandFrames);
	file.ReadIt(SelectedMagicType);
	file.ReadIt(IsOneShotSpell);
	return true;
}

uint32_t SpellSeed::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED;
}

void SpellSeed::InsertMapObject() {}

void SpellSeed::RemoveMapObject() {}

uint32_t SpellSeed::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_SPELL_SEED;
}

uint32_t SpellSeed::GetOrigin()
{
	return OBJECT_ORIGIN_MAGIC;
}

uint32_t SpellSeed::SaveObject(LHOSFile& param_1, const MapCoords* param_2)
{
	return 0;
}

bool32_t SpellSeed::HandShouldFeelWithMeshIntersect()
{
	return false;
}

bool SpellSeed::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t SpellSeed::IsEffectReceiver(EffectValues* param_1)
{
	return false;
}

unsigned int SpellSeed::IsInterfacePowerUpWhenInHand() const
{
	return true;
}

float SpellSeed::GetPSysPower() const
{
	return PSysPower;
}

bool32_t OneOffSpellSeed::IsEffectReceiver(EffectValues* values)
{
	return false;
}

uint32_t OneOffSpellSeed::InterfaceValidToTap(GInterfaceStatus* status)
{
	return true;
}

MESH_LIST OneOffSpellSeed::GetMesh() const
{
	return MSH_DUMMY;
}

PHYSICS_CONSTANTS_TYPE OneOffSpellSeed::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_ONE_OFF_SPELL;
}

uint32_t OneOffSpellSeed::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_133;
}

OneOffSpellSeed::OneOffSpellSeed(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up, float scale)
	: MobileObject(coords, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_INFO_ONEOFF_SPELLSEED], NULL, 0.0f, 1.0f)
{
	Graphic = NULL;
	SetToZero();
	PowerUp = power_up;
	SeedType = type;
	DurationMultiplier = scale;
}

OneOffSpellSeed* OneOffSpellSeed::Create(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
                                         float scale)
{
	if (type <= SPELL_SEED_TYPE_NONE || type >= SPELL_SEED_TYPE_LAST)
	{
		return NULL;
	}
	OneOffSpellSeed* seed = NEW(1516) OneOffSpellSeed(coords, type, power_up, scale);
	if (seed != NULL)
	{
		seed->CallVirtualFunctionsForCreation(coords);
	}
	return seed;
}

void OneOffSpellSeed::SetToZero()
{
	FramePhase = 0.0f;
	DurationMultiplier = 1.0f;
	SeedType = SPELL_SEED_TYPE_NONE;
	PowerUp = POWER_UP_TYPE_NONE;
}

void OneOffSpellSeed::ToBeDeleted(int delete_now)
{
	if (Graphic.Get() != NULL)
	{
		Graphic->ToBeDeleted(false);
		Graphic = NULL;
	}
	MobileObject::ToBeDeleted(false);
}

void OneOffSpellSeed::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	MaterialProperties properties;
	properties.Additive = true;
	properties.AlphaBlend = true;
	properties.cull = true;
	properties.ApplyToMesh = false;
	properties.Transparent = true;
	Game3dObject->SetMesh(GJUtils::GetSharedMesh(ONE_OFF_SPELL_SEED_MESH_PATH, properties), NULL, NULL);
	Game3dObject->SetNeedSorting(true);
	Game3dObject->SetDontDraw(false);
	Game3dObject->SetCastDynamicShadow(false);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		Graphic = SpellSeedGraphic::Create(coords, SeedType, GGame::g_game->GetNeutralPlayer(), 1.0f, PowerUp);
		if (Graphic.Get() != NULL)
		{
			Graphic->SetAutoUpdate(false);
		}
	}
}

bool32_t OneOffSpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	status->GetPlayer()->SetMagicTypeEverBeenEnabled(GetSeedInfo()->GetMagicTypeFromPULevel(PowerUp));
	return true;
}

void OneOffSpellSeed::UpdateFrame()
{
	FramePhase = fmodf(FramePhase + LH3DTech::g_game_time_inc * ONE_OFF_SPELL_SEED_FRAMES_PER_MILLISECOND *
	                                    ONE_OFF_SPELL_SEED_SECONDS_PER_MILLISECOND,
	                   ONE_OFF_SPELL_SEED_FRAME_COUNT);
	int frame = (int)FramePhase;
	Game3dObject->SetAnimatedUV((frame % ONE_OFF_SPELL_SEED_ANIMATION_COLUMNS) * ONE_OFF_SPELL_SEED_UV_STEP,
	                            (frame / ONE_OFF_SPELL_SEED_ANIMATION_COLUMNS) * ONE_OFF_SPELL_SEED_UV_STEP);
}

const GSpellSeedInfo* OneOffSpellSeed::GetSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SeedType];
}

GMagicInfo* OneOffSpellSeed::GetMagicInfo() const
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

uint32_t OneOffSpellSeed::InterfaceTap(GInterfaceStatus* status)
{
	if (CreateSpellIntoHand(status, SeedType, PowerUp, DurationMultiplier) == NULL)
	{
		return false;
	}
	status->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_ONE_SHOT_SPELL_POP,
	                                       ONE_OFF_SPELL_SEED_IMMERSION_ITERATIONS);
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.Positional = true;
	options.Follow = false;
	options.AttachedObject = this;
	options.SampleNumber = ONE_OFF_SPELL_SEED_TAP_SAMPLE;
	options.XPos = status->ReportedHandPos.x;
	options.YPos = status->ReportedHandPos.y;
	options.ZPos = status->ReportedHandPos.z;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

SpellSeed* OneOffSpellSeed::CreateSpellIntoHand(GInterfaceStatus* status, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
                                                float scale)
{
	if (!status->IsHandReadyForObject())
	{
		return NULL;
	}
	WorshipSpellIcon* icon = status->GetPlayer()->FindBestSpellIconForSpellSeed(status, type);
	MapCoords         coords((long)(status->ReportedHandPos.x * ONE_OFF_SPELL_SEED_MAP_UNITS_PER_METRE),
	                         (long)(status->ReportedHandPos.z * ONE_OFF_SPELL_SEED_MAP_UNITS_PER_METRE), 0.0f);
	SpellSeed*        seed;
	if (icon != NULL)
	{
		seed = SpellSeed::Create(coords, icon, status, power_up, scale);
	}
	else
	{
		seed = SpellSeed::Create(coords, &GSpellSeedInfo::Infos[type], status, power_up, scale);
	}
	if (seed == NULL)
	{
		return NULL;
	}
	status->GetPlayer()->SetMagicTypeEverBeenEnabled(GSpellSeedInfo::Infos[type].GetMagicTypeFromPULevel(power_up));
	seed->IsOneShotSpell = true;
	seed->AddToChantStore(seed->GetChantNeededForSpellSeed(power_up));
	status->PlaceObjectInMagicHand(seed);
	seed->SetWaitBeforeActive(false);
	return seed;
}

void OneOffSpellSeed::GetSpellGraphicPos(LHMatrix* matrix, float* scale)
{
	*matrix = Game3dObject->matrix;
	LHPoint centre = Game3dObject->matrix * Game3dObject->GetMesh()->GetBoundingBox().centre;
	*(LHPoint*)&matrix->m[9] = centre;
	*scale = Game3dObject->scale * ONE_OFF_SPELL_SEED_GRAPHIC_SCALE;
}

bool32_t OneOffSpellSeed::IsOneOffSpellAggressive(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->Aggressive;
}

bool32_t OneOffSpellSeed::IsOneOffSpellCompassionate(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->Compassionate;
}

bool32_t OneOffSpellSeed::IsOneOffSpellPlayful(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->Playful;
}

bool32_t OneOffSpellSeed::IsOneOffSpellToRestoreHealth(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->RestoresHealth;
}

uint32_t OneOffSpellSeed::GetOverwritePickUpToolTip()
{
	GMagicInfo* info = GetMagicInfo();
	if (info != NULL)
	{
		return info->GetMagicEffectInfo()->ToolTip;
	}
	return GetSeedInfo()->PickUpToolTip;
}

HELP_TEXT OneOffSpellSeed::GetQueryFirstEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpStartEnum;
	if (text == 0)
	{
		return Object::GetQueryFirstEnumText();
	}
	return text;
}

HELP_TEXT OneOffSpellSeed::GetQueryLastEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpEndEnum;
	if (text == 0)
	{
		return Object::GetQueryLastEnumText();
	}
	return text;
}

bool32_t OneOffSpellSeed::Save(GameOSFile& file)
{
	if (!MobileObject::Save(file))
	{
		return false;
	}
	file.WriteIt(PowerUp);
	file.WriteIt(SeedType);
	file.WriteIt(DurationMultiplier);
	return true;
}

bool32_t OneOffSpellSeed::Load(GameOSFile& file)
{
	if (!MobileObject::Load(file))
	{
		return false;
	}
	file.ReadIt(PowerUp);
	file.ReadIt(SeedType);
	file.ReadIt(DurationMultiplier);
	return true;
}

uint32_t OneOffSpellSeed::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	char     text[ONE_OFF_SPELL_SEED_TEXT_LENGTH];
	char     coord_text[ONE_OFF_SPELL_SEED_TEXT_LENGTH];
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (origin != NULL) ? (Pos - *origin) : Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_ONE_SHOT_SPELL_PU),
		        relative.ConvertToText(coord_text), GetMagicInfo()->GetMagicInfoText());
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}
