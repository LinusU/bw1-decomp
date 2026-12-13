#include "GameTimeConstants.h"
#include "ZeroPointConstants.h"
#include "HalfLifeConstants.h"
#include "SpellSeed.h"
#include <stdio.h>
#include <string.h>
#include <chlasm/LHSample.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrixOperators.h>
#include "MobileObjectInfo.h"
#include "Setup.h"
#include "SpellSeedGraphic.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <chlasm/AllMeshes.h>     /* For MSH_DUMMY */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "Alignment.h"
#include "Audio.h"
#include "ControlHand.h"
#include "GJUtils.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "Global.h"
#include "HelpProfile.h"
#include "Influence.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "JPSysInterface.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicFireBall.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicInfo.h"
#include "OneOffSpellSeed.h"
#include "PSysHandFX.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "Spell.h"
#include "SpellDispenser.h"
#include "SpellSeedInfo.h"
#include "SpellSystemInfo.h"
#include "ToolTips.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"
#include "WorshipTotem.h"

static const float OneOffSpellSeedFrameRate = ONE_OFF_SPELL_SEED_FRAME_RATE;
static const float OneOffSpellSeedFrameSize = ONE_OFF_SPELL_SEED_FRAME_SIZE;

SpellSeed::SpellSeed()
{
	SetToZero();
}

char* SpellSeed::GetDebugText()
{
	return "SpellSeed:";
}

void SpellSeed::SetToZero()
{
	PowerUp = POWER_UP_TYPE_NONE;
	HasBeenCast = false;
	AlreadyLearnedFrom = false;
	SpellSeedFlags = 0;
	ActiveSpell.Clear();
	DurationMultiplier = PSysPower = 1.0f;
	DrawnInHand = false;
	TurnsInHand = 0;
	CastMagicType = MAGIC_TYPE_NONE;
	OneShot = false;
	ChantStore = InitialChants = StoredLife = 0.0f;
	MaxObjectsToCreate = 0;
	StoredAge = 0.0f;
}

void SpellSeed::SetSpell(Spell* spell)
{
	ActiveSpell.Set(spell);
	if (spell != NULL)
		HasBeenCast = true;
}

SpellSeed::SpellSeed(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status, POWER_UP_TYPE power_up,
                     float duration)
	: Object(coords, icon->seed_info.Get())
{
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = duration;
	if (icon != NULL)
	{
		Icon.Set(icon);
		SeedInfo.Set(icon->seed_info.Get());
		Status.Set(status);
		icon->AddSpell(this);
		Creator.Set(icon);
	}
	SetScale(GetSpellSeedInfo()->DrawScale * icon->GetScale());
}

SpellSeed::SpellSeed(const MapCoords& coords, const GSpellSeedInfo* seed_info, GInterfaceStatus* status,
                     POWER_UP_TYPE power_up, float duration)
	: Object(coords, seed_info)
{
	SetToZero();
	PowerUp = power_up;
	DurationMultiplier = duration;
	Icon.Clear();
	SeedInfo.Set(seed_info);
	Status.Set(status);
	Creator = status->GetPlayer();
	StoredAge = 0.0f;
	ChantStore = InitialChants = StoredLife = 0.0f;
	MaxObjectsToCreate = -1;
	SetScale(GetSpellSeedInfo()->DrawScale);
}

SpellSeed* SpellSeed::Create(const MapCoords& coords, WorshipSpellIcon* icon, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float duration)
{
	SpellSeed* seed = NEW(189) SpellSeed(coords, icon, status, power_up, duration);
	if (seed != NULL)
		seed->CallVirtualFunctionsForCreation(coords);
	return seed;
}

SpellSeed* SpellSeed::Create(const MapCoords& coords, const GSpellSeedInfo* seed_info, GInterfaceStatus* status,
                             POWER_UP_TYPE power_up, float duration)
{
	SpellSeed* seed = NEW(202) SpellSeed(coords, seed_info, status, power_up, duration);
	if (seed != NULL)
		seed->CallVirtualFunctionsForCreation(coords);
	return seed;
}

void SpellSeed::ToBeDeleted(bool32_t delete_now)
{
	ClearSpellIconLink();
	ClearSpellLink();
	Object::ToBeDeleted(delete_now);
}

bool32_t SpellSeed::IsThisSeedDeletedOnceCast()
{
	return GetSpellSeedInfo()->DeleteOnceCast;
}

const GSpellSeedInfo* SpellSeed::GetSpellSeedInfo() const
{
	return SeedInfo.Get();
}

GMagicInfo* SpellSeed::GetMagicInfo() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

GameThing* SpellSeed::GetCreator() const
{
	return Creator.Get();
}

GPlayer* SpellSeed::GetPlayer() const
{
	if (Status.Get() != NULL)
		return Status->GetPlayer();
	return NULL;
}

GInterfaceStatus* SpellSeed::GetInterfaceStatus()
{
	return Status.Get();
}

PARTICLE_TYPE SpellSeed::GetInHandParticleType() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp)->InHandParticleType;
}

bool SpellSeed::IsG3DObjectDrawnInHand()
{
	return GetMagicInfo()->DrawInHand == true;
}

uint32_t SpellSeed::ApplyOnlyAfterRecSystem()
{
	return GetSpellSeedInfo()->ApplyAfterReaction == true;
}

bool32_t SpellSeed::IsSpellCastInHand() const
{
	return !GetSpellSeedInfo()->ApplyAfterReaction;
}

bool32_t SpellSeed::IsSpellKeptInHand() const
{
	return GetSpellSeedInfo()->KeepInHand;
}

uint32_t SpellSeed::ValidForLockedApplyProcess(GInterfaceStatus* status)
{
	return IsSpellCastInHand() != false;
}

MESH_LIST SpellSeed::GetMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

float SpellSeed::GetChantNeededForSpellSeed(POWER_UP_TYPE power_up)
{
	float chants = ChantStore;
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate() - chants;
}

float SpellSeed::GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate();
}

float SpellSeed::GetPower() const
{
	float chants = ChantStore;
	float power = chants / GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp)->GetChantsRequiredToCreate();
	if (1.0f < power)
		power = 1.0f;
	return power;
}

void SpellSeed::SetWaitBeforeActive(bool wait)
{
	if (wait)
	{
		TurnsInHand = 0;
		DrawnInHand = false;
	}
	else
	{
		DrawnInHand = true;
	}
}

float SpellSeed::AddToChantStore(float amount)
{
	float chants = ChantStore;
	return SetChantStore(chants + amount);
}

float SpellSeed::SetChantStore(float chants)
{
	return InitialChants = ChantStore = chants;
}

SPELL_SEED_TYPE SpellSeed::GetSeedType() const
{
	return GSpellSeedInfo::GetTypeFromInfo(GetSpellSeedInfo());
}

GESTURE_TYPE SpellSeed::GetCastGesture() const
{
	return GetSpellSeedInfo()->CastGesture;
}

bool32_t SpellSeed::GestureWillCast(uint8_t gesture) const
{
	if (GetCastGesture() != GESTURE_TYPE_NONE)
		return gesture == GetCastGesture();
	return true;
}

TRIBE_TYPE SpellSeed::GetTribalPowerTribe() const
{
	return GetMagicInfo()->GetMagicEffectInfo()->GetTribalPowerTribe(GetPlayer());
}

SCRIPT_OBJECT_TYPE SpellSeed::GetScriptObjectType()
{
	return OneShot ? SCRIPT_OBJECT_TYPE_ONE_SHOT_SPELL : SCRIPT_OBJECT_TYPE_SPELL_SEED;
}

IMMERSION_EFFECT_TYPE SpellSeed::GetInHandImmersionTexture()
{
	return GetMagicInfo()->MagicType == MAGIC_TYPE_FIREBALL ? IMMERSION_EFFECT_TYPE_BURNING
	                                                        : IMMERSION_EFFECT_TYPE_NONE;
}

bool32_t SpellSeed::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) && GetPlayer()->IsNeutral())
		return true;
	if (GetPlayer() == status->GetPlayer() && IsAvailable())
		return true;
	return false;
}

uint32_t SpellSeed::ValidToApplyThisToObject(GInterfaceStatus* status, Object* object)
{
	if (!DrawnInHand)
		return false;
	if (object->IsScriptHighlight())
		return false;
	return CanCast(object, status->GetPlayer());
}

uint32_t SpellSeed::ValidToApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords)
{
	if (!DrawnInHand)
		return false;
	return CanCast(coords, status->GetPlayer());
}

bool32_t SpellSeed::CanCastAtPosition(const MapCoords& coords) const
{
	return GetMagicInfo()->IsCastRuleOKAtPos(coords, GetPlayer()) != false;
}

bool32_t SpellSeed::CanCast(const MapCoords& coords, GPlayer* player) const
{
	bool32_t result = false;
	if (CanCastAtPosition(coords))
		result = GetMagicInfo()->CanCast(coords, GetCreator());
	return result;
}

bool32_t SpellSeed::CanCast(Object* object, GPlayer* player) const
{
	bool32_t result = false;
	if (object->GetPlayer() == player && object->IsSpellSeedReturnPoint())
	{
		if (object->IsSpellDispenser())
			return ValidToApplyToSpellDispenser(player, object) != false;
		return ValidToApplyToWorshipSite(player, object) != false;
	}
	if (object->IsMagicFireBall())
		return ValidToApplyToMagicFireBall(player, object) != false;
	if (GetSpellSeedInfo()->CanCastOnObjects && CanCastAtPosition(object->Pos))
		result = GetMagicInfo()->CanCast(object, GetCreator());
	return result;
}

bool32_t SpellSeed::ValidToApplyToSpellDispenser(GPlayer* player, Object* object) const
{
	if (CastMagicType == MAGIC_TYPE_NONE && object->IsSpellDispenser())
		return true;
	return false;
}

bool32_t SpellSeed::ValidToApplyToMagicFireBall(GPlayer* player, Object* object) const
{
	if (GetSeedType() == SPELL_SEED_TYPE_FIRE && object->IsMagicFireBall())
		return true;
	return false;
}

bool32_t SpellSeed::ApplyToMagicFireBall(GPlayer* player, Object* object)
{
	if (!ValidToApplyToMagicFireBall(player, object))
		return false;
	MagicFireBall* fireBall = dynamic_cast<MagicFireBall*>(object);
	return fireBall->DeleteAndPutIntoSpellSeed(this) != false;
}

bool32_t SpellSeed::ValidToApplyToWorshipSite(GPlayer* player, Object* object) const
{
	if (!object->IsSpellSeedReturnPoint())
		return false;
	WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
	WorshipSite*  site;
	if (totem)
		site = totem->Site.Get();
	else
	{
		SpellIcon* icon = dynamic_cast<SpellIcon*>(object);
		if (!icon)
			return false;
		site = icon->GetWorshipSite();
	}
	if (site && site->GetSpellIconFromSpellSeedInfo(GetSpellSeedInfo()))
		return true;
	return false;
}

uint32_t SpellSeed::ApplyToWorshipSite(WorshipSite* site)
{
	site->AddToChantStore(ChantStore);
	SetChantStore(0.0f);
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

uint32_t SpellSeed::ApplyToWorshipSite()
{
	WorshipSpellIcon* icon = Icon.Get();
	if (icon && icon->GetWorshipSite())
		return ApplyToWorshipSite(icon->GetWorshipSite());
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

uint32_t SpellSeed::ThrowObjectFromHand(GInterfaceStatus* status, bool32_t dont_replant)
{
	if (dont_replant && ApplyToWorshipSite() == GAME_RETURNS_RESOURCE_TAKEN)
		return GAME_RETURNS_RESOURCE_TAKEN;
	return Object::ThrowObjectFromHand(status, dont_replant);
}

uint32_t SpellSeed::RemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	if (WorshipSite* site = coords.FindWorshipSite())
		return ApplyToWorshipSite(site);
	return GAME_RETURNS_PLACE_ON_MAP;
}

uint32_t SpellSeed::ApplyUnlockProcess(GInterfaceStatus* status)
{
	if (IsThisSeedDeletedOnceCast())
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	if (!StoreChantsAndAgeFromSpell())
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return true;
}

bool32_t SpellSeed::StoreChantsAndAgeFromSpell()
{
	Spell* spell = ActiveSpell.Get();
	if (spell)
	{
		SetChantStore(StoredLife = spell->Life);
		StoredAge = spell->GetAge();
		MaxObjectsToCreate = spell->GetMaxObjectsToCreate();
		ClearSpellLink();
		HasBeenCast = false;
		return spell->HasEnoughChantsAndLifeForRecast() != false;
	}
	StoredLife = -1.0f;
	StoredAge = 0;
	MaxObjectsToCreate = -1;
	return true;
}

void SpellSeed::ClearSpellLink()
{
	Spell* spell = ActiveSpell.Get();
	if (spell)
	{
		GMagicInfo* magic = spell->GetMagicInfo();
		if (magic && magic->StopImmersionOnClose && GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
		{
			IMMERSION_EFFECT_TYPE effect = magic->ImmersionEffect;
			GGame::g_game->MyInterface()->StopImmersion(effect);
		}
		ActiveSpell.Clear();
		if (spell->SpellSeedLink == this)
		{
			spell->ClearSpellSeedLink();
			spell->CloseDown();
		}
		else
			spell->CloseParticleSystem();
	}
}

bool32_t SpellSeed::InterfaceSetOutMagicHand(GInterfaceStatus* status)
{
	status->SetLastSpellGained(GetSeedType());
	if (Icon.Get())
		Icon->CancelCharge(status);
	if (status == GGame::g_game->MyInterface()->GetStatus())
	{
		CHand* hand = GGame::g_game->MyInterface()->GetRenderHand();
		hand->SpellInHandStop();
		((PHandFX*)hand->HandFx)->SetPULevel(0, false);
		((PHandFX*)hand->HandFx)->StopTribalPowerRing();
	}
	return true;
}

bool32_t SpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	SetPowerUp(PowerUp);
	if (status == GGame::g_game->MyInterface()->GetStatus())
	{
		if (ActiveSpell.Get())
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_13);
		else
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_12);
	}
	if (StoreChantsAndAgeFromSpell() && !(SpellSeedFlags & SPELL_SEED_FLAG_PREVENT_PICKUP))
	{
		status->SetLastSpellGained(GetSeedType());
		SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
		CastMagicType = MAGIC_TYPE_NONE;
		HasBeenCast = false;
		TurnsInHand = 0;
		DrawnInHand = true;
		ClearSpellLink();
		if (Icon.Get())
		{
			SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
			ClearSpellLink();
		}
		if (status == GGame::g_game->MyInterface()->GetStatus())
		{
			GJPSysInterface::LoadFileData(GetMagicInfo()->CastParticleType);
			TRIBE_TYPE tribe = GetTribalPowerTribe();
			if (tribe != TRIBE_TYPE_NONE)
				((PHandFX*)GGame::g_game->MyInterface()->GetRenderHand()->HandFx)->StartTribalPowerRing(tribe);
		}
		return true;
	}
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

void SpellSeed::DoPreCastThings(const GMagicInfo* magic, PSysProcessInfo* info, SpellCastData* data)
{
	SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
	ClearSpellLink();
	if (Icon.Get())
	{
		SpellSeedFlags &= ~SPELL_SEED_FLAG_IN_SPELL_ICON_LIST;
		ClearSpellLink();
	}
	GInterfaceStatus* status = GetInterfaceStatus();
	status->UpdateSpellInfo(NULL, info);
	HandPhysicsInfo& physics = status->GetHandPhysics();
	info->GesturePosition = physics.HandPos;
	info->HandVelocity = physics.ThrowVelocity;
	info->GestureAngularVelocity = physics.ThrowAngularVelocity.y;
	data->Duration = magic->GetTimerWhenPlayerCasting() * DurationMultiplier;
	data->Life = magic->GetMagicEffectInfo()->Life * DurationMultiplier;
	if (magic->SpellSeedType == SPELL_SEED_TYPE_FIRE)
		data->Radius = 1.0f;
}

bool32_t SpellSeed::Cast(const MapCoords& coords, Spell** spell, GestureSystemPacketData* data)
{
	bool32_t          result = true;
	Spell*            active = ActiveSpell.Get();
	const GMagicInfo* magic = CastMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[CastMagicType] : GetMagicInfo();
	if (active == NULL && HasBeenCast == true)
		result = false;
	else if (active == NULL || !IsSpellCastInHand())
	{
		PSysProcessInfo info;
		SpellCastData   castData(data, MaxObjectsToCreate);
		DoPreCastThings(magic, &info, &castData);
		result = magic->Cast(coords, GetCreator(), &castData, &active, info);
		if (result)
			DoPostCastThings(coords, active);
	}
	*spell = active;
	return result;
}

bool32_t SpellSeed::Cast(Object* object, Spell** spell, GestureSystemPacketData* data)
{
	bool32_t          result = true;
	Spell*            active = ActiveSpell.Get();
	const GMagicInfo* magic = CastMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[CastMagicType] : GetMagicInfo();
	if (active == NULL && HasBeenCast == true)
		result = false;
	else if (active == NULL || !IsSpellCastInHand())
	{
		PSysProcessInfo info;
		SpellCastData   castData(data, MaxObjectsToCreate);
		DoPreCastThings(magic, &info, &castData);
		result = magic->Cast(object, GetCreator(), &castData, &active, info);
		if (result)
			DoPostCastThings(object->Pos, active);
	}
	*spell = active;
	return result;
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

void SpellSeed::ReplaceMeshGivenSeedType(SPELL_SEED_TYPE type, Game3DObject* object, GPlayer* player)
{
	switch (type)
	{
	case SPELL_SEED_TYPE_FOOD:
	case SPELL_SEED_TYPE_CREATURE_SPELL_FREEZE:
	case SPELL_SEED_TYPE_CREATURE_SPELL_SMALL:
	case SPELL_SEED_TYPE_CREATURE_SPELL_BIG:
	case SPELL_SEED_TYPE_CREATURE_SPELL_WEAK:
	case SPELL_SEED_TYPE_CREATURE_SPELL_STRONG:
	case SPELL_SEED_TYPE_CREATURE_SPELL_FAT:
	case SPELL_SEED_TYPE_CREATURE_SPELL_THIN:
	case SPELL_SEED_TYPE_CREATURE_SPELL_INVISIBLE:
	case SPELL_SEED_TYPE_CREATURE_SPELL_COMPASSION:
	case SPELL_SEED_TYPE_CREATURE_SPELL_ANGRY:
	case SPELL_SEED_TYPE_CREATURE_SPELL_HUNGRY:
	case SPELL_SEED_TYPE_CREATURE_SPELL_FRIGHTENE:
	case SPELL_SEED_TYPE_CREATURE_SPELL_TIRED:
	case SPELL_SEED_TYPE_CREATURE_SPELL_ILL:
	case SPELL_SEED_TYPE_CREATURE_SPELL_THIRSTY:
	case SPELL_SEED_TYPE_CREATURE_SPELL_ITCHY:

		object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
		break;
	case SPELL_SEED_TYPE_BEAM_EXPLOSION: {
		MaterialProperties props;
		props.AlphaBlend = false;
		props.Transparent = true;
		props.ApplyToMesh = true;
		props.Additive = true;
		props.cull = false;
		GJUtils::SetMaterialProperties(object->GetMesh(), props);
		object->SetNeedSorting(true);
		break;
	}
	case SPELL_SEED_TYPE_FLOCK_FLYING: {
		GMagicFlockFlyingInfo* magic = dynamic_cast<GMagicFlockFlyingInfo*>(GMagicInfo::Infos[MAGIC_TYPE_FLOCK_FLYING]);
		if (magic)
		{
			float alignment;
			if (player != NULL)
				alignment = player->GetAlignment()->GetValue();
			else
				alignment = 0.0f;
			object->SetMesh(LH3DMesh::GetPackedMesh(magic->GetMeshFromAlignment(alignment)), NULL, NULL);
		}
		break;
	}
	}
}

void SpellSeed::DrawFromSpell()
{
	if (IsDrawFromSpell() && ActiveSpell.Get() != NULL)
	{
		MapCoords coords = Pos;
		coords.SetAltitude(Pos.GetAltitudeOfHighestObjectExcluding(this, true));
		ActiveSpell->AdjustSpellSeedPos(&coords);
		Game3DObject* object = Game3dObject;
		LHPoint       point;
		GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
		point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(coords, &object->color, &object->specular);
		object->LH3DObject::SetPosition(point, 0.0f, 1.0f);
		object->AddForDrawing(this);
	}
}

uint32_t SpellSeed::ProcessInHand()
{
	if (TurnsInHand == 0 && GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus() &&
	    IsInterfacePowerUpWhenInHand())
		GetInterfaceStatus()->GetInterface()->StartPowerUpSystem();
	++TurnsInHand;
	if (!DrawnInHand && (float)TurnsInHand * GGameInfo::Info.MillisecondsPerGameTurn * 0.001f >
	                        GSpellSystemInfo::GetInfo()->ActivationDelay)
	{
		DrawnInHand = true;
		if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
			GetInterfaceStatus()->GetInterface()->InterfaceActionForceToNormal();
	}
	if (ActiveSpell.Get() != NULL && ActiveSpell->ClosedDown)
		ToBeDeleted(false);
	return Object::ProcessInHand();
}

void SpellSeed::PlayPowerUpSound(POWER_UP_TYPE power_up)
{
	unsigned long sample = 0;
	switch (power_up)
	{
	case POWER_UP_TYPE_NONE:
		return;
	case POWER_UP_TYPE_ONE:
		sample = SPELL_DIALOGUE_SAMPLE_ANNOUNCER_VOICE_POWERUP_01;
		break;
	case POWER_UP_TYPE_TWO:
		sample = SPELL_DIALOGUE_SAMPLE_ANNOUNCER_VOICE_POWERUP_02;
		break;
	case POWER_UP_TYPE_THREE:
		sample = SPELL_DIALOGUE_SAMPLE_ANNOUNCER_VOICE_POWERUP_03;
		break;
	}
	if (sample != 0)
		GGlobal::Global.audio->PlaySoundEffect(NULL, sample, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
		                                       AUDIO_SFX_BANK_TYPE_SPELL_DIALOG);
}

void SpellSeed::SetPowerUp(POWER_UP_TYPE power_up)
{
	bool reduced = power_up < PowerUp;
	PowerUp = power_up;
	float        surplus = -GetChantNeededForSpellSeed(power_up);
	WorshipSite* site = GetWorshipSite();
	if (surplus > 0.0f && site)
	{
		site->AddToChantStore(surplus);
		SetChantStore(ChantStore - surplus);
	}
	if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
	{
		ToolTips::ForceToolTips(GetMagicInfo()->GetMagicEffectInfo()->PowerUpHelpText, 0.0f);
		CHand* hand = GetPlayer()->GetRenderHand();
		hand->SpellInHandStart(this);
		((PHandFX*)hand->HandFx)->SetPULevel(PowerUp + 1, true);
		if (!reduced)
			((PHandFX*)hand->HandFx)->AddSpellToHandVisuals(false);
		GJPSysInterface::LoadFileData(GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->CastParticleType);
		PlayPowerUpSound(PowerUp);
	}
}

void SpellSeed::DoPostCastThings(const MapCoords& coords, Spell* spell)
{
	TRIBE_TYPE tribe = GetTribalPowerTribe();
	if (tribe != TRIBE_TYPE_NONE)
	{
		if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
		{
			((PHandFX*)GGame::g_game->MyInterface()->GetRenderHand()->HandFx)->ReleaseOrCreateTribalPowerRing(tribe);
		}
		else
		{
			LHPoint point;
			GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(coords, point);
			PSysHandFX::CreateTribalPowerColumn(tribe, point, GetPlayer()->GetPlayerColour());
		}
		GGlobal::Global.audio->PlaySoundEffect(NULL, SPELL_DIALOGUE_SAMPLE_TRIBEPOWER_01 + tribe,
		                                       LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
		                                       AUDIO_SFX_BANK_TYPE_SPELL_DIALOG);
	}
	if (Icon.Get())
		Icon->CancelCharge(GetInterfaceStatus());
	if (spell)
	{
		spell->SetInterfaceCasting(GetInterfaceStatus());
		CastMagicType = spell->magic_type;
		float life = StoredLife;
		if (life >= 0.0f)
		{
			spell->SetInitialChants(life);
			spell->SetInitialAge(StoredAge);
		}
		SetChantStore(0.0f);
		if (spell->GetMagicInfo()->AsMagicCreatureSpellInfo())
		{
			if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
				GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_10);
		}
		else if (GetInterfaceStatus() == GGame::g_game->MyInterface()->GetStatus())
			GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_9);
		if (!IsSpellCastInHand())
			Pos = spell->SpellCastPos;
		if (spell->SpellSeedLink == NULL)
		{
			spell->SpellSeedLink = this;
		}
		SetSpell(spell);
		IMMERSION_EFFECT_TYPE effect = spell->GetMagicInfo()->ImmersionEffect;
		GetInterfaceStatus()->GetInterface()->StartImmersion(effect, IMM_EFFECT_DONT_CHANGE);
	}
}

bool SpellSeed::IsDrawFromSpell()
{
	return !IsObjectInMap() && !IsSpellCastInHand() && !IsSpellKeptInHand() && GetSpellSeedInfo()->DrawFromSpell &&
	       (!ActiveSpell.Get() || !ActiveSpell->ClosedDown) && Icon.Get() != NULL;
}

uint32_t SpellSeed::ProcessFromSpell()
{
	if (IsDrawFromSpell())
	{
		GPlayer* player = GetPlayer();
		if (Influence::CalculatePlayerInfluence(Pos, player, 0, INFL_CALC_TYPE_DEFAULT, true) <= 0.0f &&
		    ActiveSpell.Get() != NULL && !ActiveSpell->ClosedDown)
			ActiveSpell->CloseDown();
	}
	return true;
}

uint32_t SpellSeed::ApplyToWorshipSite(GPlayer* player, Object* object)
{
	if (ValidToApplyToWorshipSite(player, object))
	{
		WorshipTotem* totem = dynamic_cast<WorshipTotem*>(object);
		if (totem)
		{
			if (totem->Site.Get())
				return ApplyToWorshipSite(totem->Site.Get());
		}
		else
		{
			SpellIcon* icon = dynamic_cast<SpellIcon*>(object);
			if (icon)
			{
				bool         different = icon->seed_info.Get() != GetSpellSeedInfo();
				WorshipSite* site = icon->GetWorshipSite();
				if (site)
					site->AddToChantStore(ChantStore);
				SetChantStore(0.0f);
				ToBeDeleted(false);
				GInterfaceStatus* status = GetInterfaceStatus();
				status->ValidateHands();
				WorshipSpellIcon* worshipIcon = icon->GetWorshipSpellIcon();
				if (different && icon->GetPlayer() == GetPlayer() && worshipIcon &&
				    worshipIcon->ValidForPutFullyChargedPowerUpSeedInHand(status) == true)
					worshipIcon->PutFullyChargedPowerUpSeedInHand(status);
				return GAME_RETURNS_RESOURCE_TAKEN;
			}
		}
	}
	return false;
}

bool32_t SpellSeed::ApplyToSpellDispenser(GPlayer* player, Object* object)
{
	if (!object->IsSpellDispenser())
		return false;
	MapCoords     pos = static_cast<SpellDispenser*>(object)->GetOneOffSpellSeedCreatePos();
	POWER_UP_TYPE powerUp = PowerUp;
	OneOffSpellSeed::Create(pos, GetSeedType(), powerUp, 1.0f);
	SetChantStore(0.0f);
	ToBeDeleted(false);
	GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_OBJECT_APPEAR, 1.0f, NULL);
	return true;
}

uint32_t SpellSeed::ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
                                        GestureSystemPacketData* data)
{
	Spell* spell = NULL;
	if (CanCast(coords, status->GetPlayer()) && Cast(coords, &spell, data))
	{
		if (spell != NULL && IsSpellKeptInHand())
			return true;
		GParticleContainer::CreateSpotVisual(spell->Pos, SPOT_VISUAL_SPELL_SUCCEED_CAST, 1.0f, spell);
		return GAME_RETURNS_REMOVE_FROM_HAND;
	}
	return false;
}

uint32_t SpellSeed::ApplyThisToObject(GInterfaceStatus* status, Object* object, GestureSystemPacketData* data)
{
	Spell* spell = NULL;
	if (!CanCast(object, status->GetPlayer()))
		return GAME_RETURNS_NONE;
	if (object->IsSpellDispenser())
		return ApplyToSpellDispenser(status->GetPlayer(), object);
	if (ValidToApplyToWorshipSite(status->GetPlayer(), object))
		return ApplyToWorshipSite(status->GetPlayer(), object);
	if (ValidToApplyToMagicFireBall(status->GetPlayer(), object))
		return ApplyToMagicFireBall(status->GetPlayer(), object);
	uint32_t result = Cast(object, &spell, data);
	if (result)
	{
		if (spell != NULL && IsSpellKeptInHand())
			return true;
		GParticleContainer::CreateSpotVisual(object->Pos, SPOT_VISUAL_SPELL_SUCCEED_CAST, 1.0f, spell);
		result = GAME_RETURNS_REMOVE_FROM_HAND;
	}
	return result;
}

bool32_t SpellSeed::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(PowerUp);
		file.WriteIt(SpellSeedFlags);
		file.WriteInfo(SeedInfo.Get());
		file.WritePtr(Icon.Get());
		file.WritePtr(Creator.Get());
		file.WritePtr(ActiveSpell.Get());
		file.WritePtr(Status.Get());
		file.WriteIt(HasBeenCast);
		file.WriteIt(AlreadyLearnedFrom);
		file.WriteIt(ChantStore);
		file.WriteIt(InitialChants);
		file.WriteIt(StoredLife);
		file.WriteIt(StoredAge);
		file.WriteIt(MaxObjectsToCreate);
		file.WriteIt(PSysPower);
		file.WriteIt(DurationMultiplier);
		file.WriteIt(DrawnInHand);
		file.WriteIt(TurnsInHand);
		file.WriteIt(CastMagicType);
		file.WriteIt(OneShot);
		return true;
	}
	return false;
}

bool32_t SpellSeed::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(PowerUp);
		file.ReadIt(SpellSeedFlags);
		file.ReadInfo((const GBaseInfo**)&SeedInfo);
		file.ReadPtr((GameThing**)&Icon);
		file.ReadPtr((GameThing**)&Creator);
		file.ReadPtr((GameThing**)&ActiveSpell);
		file.ReadPtr((GameThing**)&Status);
		file.ReadIt(HasBeenCast);
		file.ReadIt(AlreadyLearnedFrom);
		file.ReadIt(ChantStore);
		file.ReadIt(InitialChants);
		file.ReadIt(StoredLife);
		file.ReadIt(StoredAge);
		file.ReadIt(MaxObjectsToCreate);
		file.ReadIt(PSysPower);
		file.ReadIt(DurationMultiplier);
		file.ReadIt(DrawnInHand);
		file.ReadIt(TurnsInHand);
		file.ReadIt(CastMagicType);
		file.ReadIt(OneShot);
		return true;
	}
	return false;
}

SpellSeed* SpellSeed::IsSpellSeed()
{
	return this;
}

uint32_t SpellSeed::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED;
}

void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon.Clear();
}

float SpellSeed::GetHoldLoweringMultiplier()
{
	return ((const GSpellSeedInfo*)info)->HoldLoweringMultiplier;
}

float SpellSeed::GetHoldRadius()
{
	const GSpellSeedInfo* seedInfo = (const GSpellSeedInfo*)info;
	return seedInfo->HoldRadius * GetScale();
}

float SpellSeed::GetHoldYRotate()
{
	return ((const GSpellSeedInfo*)info)->HoldYRotate;
}

HOLD_TYPE SpellSeed::GetHoldType()
{
	if (!DrawnInHand)
	{
		return HOLD_TYPE_MAGIC;
	}
	return ((const GSpellSeedInfo*)info)->HoldType;
}

bool SpellSeed::IsDrawAtGraspPos()
{
	return ((const GSpellSeedInfo*)info)->DrawAtGraspPos == true;
}

bool32_t SpellSeed::ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	return coords.IsLand() != false;
}

WorshipSite* SpellSeed::GetWorshipSite()
{
	if (Icon.Get() != NULL)
	{
		return Icon->GetWorshipSite();
	}
	return NULL;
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

uint32_t SpellSeed::SaveObject(LHOSFile& file, const MapCoords* coords)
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

bool32_t SpellSeed::IsEffectReceiver(EffectValues* values)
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

OneOffSpellSeed* OneOffSpellSeed::Create(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
                                         float duration)
{
	if (type <= SPELL_SEED_TYPE_NONE || type >= SPELL_SEED_TYPE_LAST)
		return NULL;
	OneOffSpellSeed* seed = NEW(1516) OneOffSpellSeed(MapCoords(coords), type, power_up, duration, NULL, 0.0f, 1.0f);
	if (seed != NULL)
		seed->CallVirtualFunctionsForCreation(MapCoords(coords));
	return seed;
}

OneOffSpellSeed::OneOffSpellSeed(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up, float duration,
                                 Object* parent, float y_angle, float scale)
	: MobileObject(coords, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_INFO_ONEOFF_SPELLSEED], parent, y_angle, scale)
{
	SetToZero();
	SeedType = type;
	DurationMultiplier = duration;
	PowerUp = power_up;
}

void OneOffSpellSeed::SetToZero()
{
	Frame = 0.0f;
	DurationMultiplier = 1.0f;
	SeedType = SPELL_SEED_TYPE_NONE;
	PowerUp = POWER_UP_TYPE_NONE;
}

void OneOffSpellSeed::ToBeDeleted(bool32_t delete_now)
{
	if (Graphic.Get() != NULL)
	{
		Graphic->ToBeDeleted(false);
		Graphic.Clear();
	}
	MobileObject::ToBeDeleted(false);
}

void OneOffSpellSeed::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	MaterialProperties props;
	props.Transparent = true;
	props.Additive = true;
	props.AlphaBlend = true;
	props.cull = false;
	props.ApplyToMesh = true;
	Game3dObject->SetMesh(GJUtils::GetSharedMesh(ONE_OFF_SPELL_SEED_MESH_PATH, props), NULL, NULL);
	Game3dObject->SetNeedSorting(true);
	Game3dObject->SetCastDynamicShadow(false);
	Game3dObject->SetShadowOnTexture(false);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		Graphic.Set(SpellSeedGraphic::Create(coords, SeedType, GGame::g_game->GetNeutralPlayer(), 1.0f, PowerUp));
		if (Graphic.Get() != NULL)
			Graphic->SetAutoUpdate(false);
	}
}

bool32_t OneOffSpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	status->GetPlayer()->SetMagicTypeEverBeenEnabled(
		GSpellSeedInfo::GetInfo()[SeedType].GetMagicTypeFromPULevel(PowerUp));
	return true;
}

void OneOffSpellSeed::UpdateFrame()
{
	Frame = (float)fmod(Frame + (float)LH3DTech::GetGameTimeInc() * OneOffSpellSeedFrameRate * 0.001f,
	                    ONE_OFF_SPELL_SEED_FRAME_COUNT);
	int frame = (int)Frame;
	Game3dObject->SetAnimatedUV((frame % ONE_OFF_SPELL_SEED_FRAMES_PER_ROW) * OneOffSpellSeedFrameSize,
	                            (frame / ONE_OFF_SPELL_SEED_FRAMES_PER_ROW) * OneOffSpellSeedFrameSize);
}

const GSpellSeedInfo* OneOffSpellSeed::GetSeedInfo() const
{
	return &GSpellSeedInfo::GetInfo()[SeedType];
}

GMagicInfo* OneOffSpellSeed::GetMagicInfo() const
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

uint32_t OneOffSpellSeed::InterfaceTap(GInterfaceStatus* status)
{
	SPELL_SEED_TYPE type = SeedType;
	SpellSeed*      seed = CreateSpellIntoHand(status, type, PowerUp, DurationMultiplier);
	if (seed != NULL)
	{
		status->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_ONE_SHOT_SPELL_POP, IMM_EFFECT_DONT_CHANGE);
		LHPoint              pos = status->GetHandPos();
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_SPELLBUBBLEPOP_04;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return GAME_RETURNS_NONE;
}

SpellSeed* OneOffSpellSeed::CreateSpellIntoHand(GInterfaceStatus* status, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up,
                                                float duration)
{
	if (status->IsHandReadyForObject())
	{
		WorshipSpellIcon* icon = status->GetPlayer()->FindBestSpellIconForSpellSeed(status, type);
		MapCoords         coords(status->GetHandPos().x, status->GetHandPos().z);
		SpellSeed*        seed;
		if (icon)
			seed = SpellSeed::Create(coords, icon, status, power_up, duration);
		else
			seed = SpellSeed::Create(coords, &GSpellSeedInfo::GetInfo()[type], status, power_up, duration);
		if (seed)
		{
			status->GetPlayer()->SetMagicTypeEverBeenEnabled(
				GSpellSeedInfo::GetInfo()[type].GetMagicTypeFromPULevel(power_up));
			seed->OneShot = true;
			seed->AddToChantStore(seed->GetChantNeededForSpellSeed(power_up));
			status->PlaceObjectInMagicHand(seed);
			seed->SetWaitBeforeActive(false);
		}
		return seed;
	}
	return NULL;
}

void OneOffSpellSeed::GetSpellGraphicPos(LHMatrix* matrix, float* scale)
{
	matrix->Set(Game3dObject->matrix);
	Game3dObject->matrix.TransformPoint(matrix->GetPos(), Game3dObject->GetMesh()->GetBoundingBox().centre);
	*scale = Game3dObject->scale * ONE_OFF_SPELL_SEED_GRAPHIC_SCALE;
}

bool32_t OneOffSpellSeed::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WriteIt(PowerUp);
		file.WriteIt(SeedType);
		file.WriteIt(DurationMultiplier);
		return true;
	}
	return false;
}

bool32_t OneOffSpellSeed::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadIt(PowerUp);
		file.ReadIt(SeedType);
		file.ReadIt(DurationMultiplier);
		return true;
	}
	return false;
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

uint32_t OneOffSpellSeed::SaveObject(LHOSFile& file, const MapCoords* origin)
{
	bool32_t saved = CheckAndSetSaved();
	if (saved)
	{
		char      command[200];
		char      position[100];
		MapCoords coords = origin != NULL ? Pos - *origin : Pos;
		sprintf(command, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_ONE_SHOT_SPELL_PU),
		        coords.ConvertToText(position), GetMagicInfo()->GetMagicInfoText());
		GSetup::WriteToFile(this, file, command, strlen(command));
	}
	return saved;
}

uint32_t OneOffSpellSeed::GetOverwritePickUpToolTip()
{
	GMagicInfo* magic = GetMagicInfo();
	if (magic != NULL)
		return magic->GetMagicEffectInfo()->PowerUpHelpText;
	return GSpellSeedInfo::GetInfo()[SeedType].PickUpHelpText;
}

HELP_TEXT OneOffSpellSeed::GetQueryFirstEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpStartEnum;
	if (!text)
		return Object::GetQueryFirstEnumText();
	return text;
}

HELP_TEXT OneOffSpellSeed::GetQueryLastEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpEndEnum;
	if (!text)
		return Object::GetQueryLastEnumText();
	return text;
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
