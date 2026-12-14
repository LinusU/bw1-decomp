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
	field_0x72 = false;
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

#define SPELL_SEED_MAX_POWER 1.5f

// Sample numbers of the voice that announces each power up level.
#define SPELL_SEED_POWER_UP_SAMPLE_BASE 0xa
#define SPELL_SEED_POWER_UP_PLAY_TYPE   2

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

// BW1W120 00729820 BW1M119 01531ae0
bool SpellSeed::IsSpellCastInHand() const
{
	return GetSpellSeedInfo()->HandEffect == 0;
}

// BW1W120 00729840 BW1M119 01531a60
bool SpellSeed::IsSpellKeptInHand() const
{
	return GetSpellSeedInfo()->KeptInHand;
}

// BW1W120 007281f0 BW1M119 01534b00
bool32_t SpellSeed::IsThisSeedDeletedOnceCast()
{
	return GetSpellSeedInfo()->DeletedOnceCast;
}

// BW1W120 00729a50 BW1M119 015314c0
float SpellSeed::SetChantStore(float amount)
{
	ChantStore = amount;
	field_0x78 = amount;
	return amount;
}

// BW1W120 00729a30 BW1M119 01531500
float SpellSeed::AddToChantStore(float amount)
{
	return SetChantStore(ChantStore + amount);
}

// BW1W120 00729ac0 BW1M119 01531340
float SpellSeed::GetChantRequiredForSpellSeed(POWER_UP_TYPE power_up)
{
	return GetSpellSeedInfo()->GetMagicInfoFromPULevel(power_up)->GetChantsRequiredToCreate();
}

// BW1W120 00729ae0 BW1M119 015312f0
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
	return field_0x72 ? SCRIPT_OBJECT_TYPE_ONE_SHOT_SPELL : SCRIPT_OBJECT_TYPE_SPELL_SEED;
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

// BW1W120 00728660 BW1M119 01534170
float SpellSeed::GetHoldLoweringMultiplier()
{
	return GetSpellSeedInfo()->HoldLoweringMultiplier;
}

// BW1W120 007286a0 BW1M119 01534030
float SpellSeed::GetHoldYRotate()
{
	return GetSpellSeedInfo()->HoldYRotate;
}

// BW1W120 007286c0 BW1M119 01533fe0
MESH_LIST SpellSeed::GetMesh() const
{
	return GetSpellSeedInfo()->Mesh;
}

// BW1W120 0072a2d0 BW1M119 01531010
IMMERSION_EFFECT_TYPE SpellSeed::GetInHandImmersionTexture()
{
	return GetMagicInfo()->MagicType == MAGIC_TYPE_FIREBALL ? IMMERSION_EFFECT_TYPE_BURNING
	                                                        : IMMERSION_EFFECT_TYPE_NONE;
}

// BW1W120 00729b60 BW1M119 01531290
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

// BW1W120 00729b30 BW1M119 01531380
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
