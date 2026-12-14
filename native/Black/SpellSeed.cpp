// Native, non-matching implementations of the SpellSeed functions that upstream has not decompiled yet.
#include <Black/Alignment.h>
#include <Black/Game3DObject.h>
#include <Black/GJUtils.h>
#include <Black/MagicFlockFlyingInfo.h>
#include <Black/MagicInfo.h>
#include <Black/Player.h>
#include <Black/SpellSeed.h>

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>     /* For LH3DMesh::GetPackedMesh */

// BW1W120 00728450 BW1M119 015344f0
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

#include <Black/Game.h>
#include <Black/HelpProfile.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/MagicEffectInfo.h>
#include <Black/Spell.h>
#include <Black/SpellSeedInfo.h>
#include <Black/WorshipSpellIcon.h>

// BW1W120 00727f20 BW1M119 01535290
SpellSeed::SpellSeed()
{
	SeedInfo = NULL;
	Icon = NULL;
	SpellLink = NULL;
	Status = NULL;
	Creator = NULL;
	SetToZero();
}

// BW1W120 00727ff0 BW1M119 01535110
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

// BW1W120 007280a0 BW1M119 01534f40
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

// BW1W120 00727fc0 BW1M119 01535320
SpellSeed::~SpellSeed() {}

// BW1W120 00728140 BW1M119 01534eb0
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

// BW1W120 007282a0 BW1M119 01534a60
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

// BW1W120 00728300 BW1M119 01534940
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

// BW1W120 007281d0 BW1M119 01534d70
void SpellSeed::ClearSpellIconLink()
{
	RemoveFromSpellIcon();
	Icon = NULL;
}

// BW1W120 007281c0 BW1M119 01534de0
void SpellSeed::RemoveFromSpellIcon()
{
	if (Icon.Get() != NULL)
	{
		Icon->RemoveSpell(this);
	}
}

// BW1W120 007281a0 BW1M119 inlined
void SpellSeed::SetSpellLink(Spell* spell)
{
	SpellLink = spell;
	if (spell != NULL)
	{
		RecastAllowed = true;
	}
}

// BW1W120 00728200 BW1M119 01534c10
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

// BW1W120 00728280 BW1M119 01534b90
void SpellSeed::ToBeDeleted(bool32_t delete_now)
{
	ClearSpellIconLink();
	ClearSpellLink();
	Object::ToBeDeleted(delete_now);
}

// BW1W120 00729800 BW1M119 01531b60
GPlayer* SpellSeed::GetPlayer() const
{
	if (Status == NULL)
	{
		return NULL;
	}
	return Status->GetPlayer();
}

// BW1W120 00729810 BW1M119 01531b20
GInterfaceStatus* SpellSeed::GetInterfaceStatus()
{
	return Status;
}

// BW1W120 00729a70 BW1M119 01531480
SPELL_SEED_TYPE SpellSeed::GetSeedType() const
{
	return GSpellSeedInfo::GetTypeFromInfo(GetSpellSeedInfo());
}

#include <Black/Audio.h>
#include <Black/ControlHand.h>
#include <Black/Global.h>
#include <Black/JPSysInterface.h>
#include <Black/PSysHandFX.h>
#include <Black/ToolTips.h>
#include <Black/WorshipSite.h>

#define SPELL_SEED_MAX_POWER               1.5f
#define SPELL_SEED_SECONDS_PER_MILLISECOND 0.001f

// Sample numbers of the voice that announces each power up level.
#define SPELL_SEED_POWER_UP_SAMPLE_BASE     0xa
#define SPELL_SEED_POWER_UP_PLAY_TYPE       2
#define SPELL_SEED_TRIBAL_POWER_SAMPLE_BASE 0x1b
#define SPELL_SEED_IMMERSION_ITERATIONS     0x80000000

// BW1W120 007290f0 BW1M119 015327e0
GMagicInfo* SpellSeed::GetMagicInfo() const
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

// BW1W120 007285e0 BW1M119 01534330
PARTICLE_TYPE SpellSeed::GetInHandParticleType() const
{
	return GetMagicInfo()->InHandParticleType;
}

// BW1W120 00728620 BW1M119 01534250
bool SpellSeed::IsDrawAtGraspPos()
{
	return GetSpellSeedInfo()->DrawAtGraspPos == true;
}

// BW1W120 00729820 BW1M119 01531ac0
bool SpellSeed::IsSpellCastInHand() const
{
	return GetSpellSeedInfo()->HandEffect == 0;
}

// BW1W120 00729840 BW1M119 01531a60
bool SpellSeed::IsSpellKeptInHand() const
{
	return GetSpellSeedInfo()->KeptInHand;
}

// BW1W120 007281f0 BW1M119 01534d10
bool32_t SpellSeed::IsThisSeedDeletedOnceCast()
{
	return GetSpellSeedInfo()->DeletedOnceCast;
}

// BW1W120 00729a50 BW1M119 inlined
float SpellSeed::SetChantStore(float amount)
{
	ChantStore = amount;
	field_0x78 = amount;
	return amount;
}

// BW1W120 00729a30 BW1M119 015314e0
float SpellSeed::AddToChantStore(float amount)
{
	return SetChantStore(ChantStore + amount);
}

// BW1W120 00729890 BW1M119 015318e0
float SpellSeed::GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate();
}

// BW1W120 00729860 BW1M119 01531970
float SpellSeed::GetChantNeededForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetChantRequiredForSpellSeed(power_up) - ChantStore;
}

// BW1W120 007298b0 BW1M119 01531840
float SpellSeed::GetPower() const
{
	float power = ChantStore / GetMagicInfo()->GetChantsRequiredToCreate();
	if (power > SPELL_SEED_MAX_POWER)
	{
		power = SPELL_SEED_MAX_POWER;
	}
	return power;
}

// BW1W120 00728a00 BW1M119 01533790
WorshipSite* SpellSeed::GetWorshipSite()
{
	if (Icon.Get() == NULL)
	{
		return NULL;
	}
	return Icon->GetWorshipSite();
}

// BW1W120 00727f50 BW1M119 015353b0
SpellSeed* SpellSeed::IsSpellSeed()
{
	return this;
}

// BW1W120 00729c90 BW1M119 01530f80
SCRIPT_OBJECT_TYPE SpellSeed::GetScriptObjectType()
{
	return IsOneShotSpell ? SCRIPT_OBJECT_TYPE_ONE_SHOT_SPELL : SCRIPT_OBJECT_TYPE_SPELL_SEED;
}

// BW1W120 00728680 BW1M119 01534080
HOLD_TYPE SpellSeed::GetHoldType()
{
	return DrawnInHand ? GetSpellSeedInfo()->HoldType : HOLD_TYPE_MAGIC;
}

// BW1W120 00728640 BW1M119 015341c0
float SpellSeed::GetHoldRadius()
{
	return GetScale() * GetSpellSeedInfo()->HoldRadiusMultiplier;
}

// BW1W120 00728660 BW1M119 01534150
float SpellSeed::GetHoldLoweringMultiplier()
{
	return GetSpellSeedInfo()->HoldLoweringMultiplier;
}

// BW1W120 00728670 BW1M119 015340f0
float SpellSeed::GetHoldYRotate()
{
	return GetSpellSeedInfo()->HoldYRotate;
}

// BW1W120 00729850 BW1M119 01531a10
MESH_LIST SpellSeed::GetMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

// BW1W120 0072a2d0 BW1M119 015304c0
IMMERSION_EFFECT_TYPE SpellSeed::GetInHandImmersionTexture()
{
	return GetMagicInfo()->MagicType == MAGIC_TYPE_FIREBALL ? IMMERSION_EFFECT_TYPE_BURNING
	                                                        : IMMERSION_EFFECT_TYPE_NONE;
}

// BW1W120 00729900 BW1M119 015317a0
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

// BW1W120 00729b30 BW1M119 01530fd0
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

#include <Black/GameInfo.h>
#include <Black/GameReturns.h>
#include <Black/SpellSystemInfo.h>

// BW1W120 00728580 BW1M119 015343a0
bool32_t SpellSeed::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) && GetPlayer()->IsNeutral())
	{
		return true;
	}
	return GetPlayer() == status->GetPlayer() && IsAvailable();
}

// BW1W120 007289c0 BW1M119 01533820
uint32_t SpellSeed::ApplyToWorshipSite(WorshipSite* site)
{
	site->ChantStore += ChantStore;
	SetChantStore(0.0f);
	ToBeDeleted(false);
	return GAME_RETURNS_RESOURCE_TAKEN;
}

// BW1W120 00729a80 BW1M119 015313b0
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

// BW1W120 00729ad0 BW1M119 015312c0
TRIBE_TYPE SpellSeed::GetTribalPowerTribe() const
{
	return GetMagicInfo()->GetMagicEffectInfo()->GetTribalPowerTribe(GetPlayer());
}

// BW1W120 00728780 BW1M119 01533be0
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
	StoredSpellMagnitude = spell->SpellMagnitude[0];
	StoredMaxObjectsToCreate = spell->GetMaxObjectsToCreate();
	ClearSpellLink();
	RecastAllowed = false;
	return spell->HasEnoughChantsAndLifeForRecast() != false;
}

// BW1W120 00728810 BW1M119 015339f0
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

// BW1W120 00728940 BW1M119 015338d0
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

// BW1W120 00729930 BW1M119 01531560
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

// BW1W120 00728f00 BW1M119 01532c60
uint32_t SpellSeed::RemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	WorshipSite* site = coords.FindWorshipSite();
	if (site != NULL)
	{
		return ApplyToWorshipSite(site);
	}
	return GAME_RETURNS_PLACE_ON_MAP;
}

// BW1W120 00728760 BW1M119 01533cf0
bool32_t SpellSeed::ValidToRemoveFromHand(GInterfaceStatus* status, const MapCoords& coords)
{
	return coords.IsLand();
}

// BW1W120 00728750 BW1M119 01533d80
uint32_t SpellSeed::ValidForLockedApplyProcess(GInterfaceStatus* status)
{
	return IsSpellCastInHand();
}

// BW1W120 00728eb0 BW1M119 01532d00
uint32_t SpellSeed::ApplyUnlockProcess(GInterfaceStatus* status)
{
	if (IsThisSeedDeletedOnceCast() || !StoreChantsAndAgeFromSpell())
	{
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return true;
}

// BW1W120 0072acd0 BW1M119 0152ebf0
uint32_t SpellSeed::ThrowObjectFromHand(GInterfaceStatus* status, int dont_replant)
{
	if (dont_replant && ApplyToWorshipSite() == GAME_RETURNS_RESOURCE_TAKEN)
	{
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return Object::ThrowObjectFromHand(status, dont_replant);
}

// BW1W120 00728360 BW1M119 015346f0
void SpellSeed::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Create3DObject();
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetDetailMesh(0)), LH3DMesh::GetPackedMesh(GetDetailMesh(1)),
	                      LH3DMesh::GetPackedMesh(GetDetailMesh(2)));
	SetXYZAnglesAndScale(GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	ReplaceMeshGivenSeedType(GetSeedType(), Game3dObject, GetPlayer());
}

#include <Black/GestureSystemPacketData.h>
#include <Black/MagicEffectInfo.h>
#include <Black/ParticleContainer.h>
#include <Black/PSysProcessInfo.h>

// BW1W120 00729150 BW1M119 01532630
bool32_t SpellSeed::CanCast(const MapCoords& coords, GPlayer* player) const
{
	if (!GetMagicInfo()->IsCastRuleOKAtPos(coords, GetPlayer()))
	{
		return false;
	}
	return GetMagicInfo()->CanCast(coords, Creator);
}

// BW1W120 00728720 BW1M119 01533e00
uint32_t SpellSeed::ValidToApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords)
{
	if (!DrawnInHand)
	{
		return false;
	}
	return CanCast(coords, status->GetPlayer());
}

// BW1W120 00729460 BW1M119 01531f70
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

// BW1W120 00729260 BW1M119 015320d0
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
		spell->SpellMagnitude[0] = StoredSpellMagnitude;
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

// BW1W120 00729520 BW1M119 01531da0
bool32_t SpellSeed::Cast(const MapCoords& coords, Spell** out_spell, GestureSystemPacketData* packet)
{
	Spell*      spell = SpellLink.Get();
	GMagicInfo* info = SelectedMagicType != MAGIC_TYPE_NONE ? GMagicInfo::Infos[SelectedMagicType] : GetMagicInfo();
	if (spell == NULL)
	{
		if (RecastAllowed != true)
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

// BW1W120 00728e20 BW1M119 01532dd0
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
