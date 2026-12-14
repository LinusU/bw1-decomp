// Native, non-matching implementations of the OneOffSpellSeed functions that upstream has not decompiled yet.
#include <Black/OneOffSpellSeed.h>

#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <chlasm/LHSample.h>

#include <Black/Audio.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameOSFile.h>
#include <Black/GJUtils.h>
#include <Black/Global.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/MagicEffectInfo.h>
#include <Black/MagicInfo.h>
#include <Black/MobileObjectInfo.h>
#include <Black/Player.h>
#include <Black/Setup.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedGraphic.h>
#include <Black/SpellSeedInfo.h>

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

// BW1W120 0072a3a0 BW1M119 inlined
OneOffSpellSeed::OneOffSpellSeed(const MapCoords& coords, SPELL_SEED_TYPE type, POWER_UP_TYPE power_up, float scale)
	: MobileObject(coords, &GMobileObjectInfo::GetInfo()[MOBILE_OBJECT_INFO_ONEOFF_SPELLSEED], NULL, 0.0f, 1.0f)
{
	Graphic = NULL;
	SetToZero();
	PowerUp = power_up;
	SeedType = type;
	DurationMultiplier = scale;
}

// BW1W120 0072a2f0 BW1M119 01530300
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

// BW1W120 0072a400 BW1M119 01530170
void OneOffSpellSeed::SetToZero()
{
	FramePhase = 0.0f;
	DurationMultiplier = 1.0f;
	SeedType = SPELL_SEED_TYPE_NONE;
	PowerUp = POWER_UP_TYPE_NONE;
}

// BW1W120 0072a420 BW1M119 015300e0
void OneOffSpellSeed::ToBeDeleted(int delete_now)
{
	if (Graphic.Get() != NULL)
	{
		Graphic->ToBeDeleted(false);
		Graphic = NULL;
	}
	MobileObject::ToBeDeleted(false);
}

// BW1W120 0072a450 BW1M119 0152fee0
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

// BW1W120 0072a530 BW1M119 0152fdc0
bool32_t OneOffSpellSeed::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	status->GetPlayer()->SetMagicTypeEverBeenEnabled(GetSeedInfo()->GetMagicTypeFromPULevel(PowerUp));
	return true;
}

// BW1W120 0072a570 BW1M119 0152fc70
void OneOffSpellSeed::UpdateFrame()
{
	FramePhase = fmodf(FramePhase + LH3DTech::g_game_time_inc * ONE_OFF_SPELL_SEED_FRAMES_PER_MILLISECOND *
	                                    ONE_OFF_SPELL_SEED_SECONDS_PER_MILLISECOND,
	                   ONE_OFF_SPELL_SEED_FRAME_COUNT);
	int frame = (int)FramePhase;
	Game3dObject->SetAnimatedUV((frame % ONE_OFF_SPELL_SEED_ANIMATION_COLUMNS) * ONE_OFF_SPELL_SEED_UV_STEP,
	                            (frame / ONE_OFF_SPELL_SEED_ANIMATION_COLUMNS) * ONE_OFF_SPELL_SEED_UV_STEP);
}

// BW1W120 0072a5f0 BW1M119 0152fc00
const GSpellSeedInfo* OneOffSpellSeed::GetSeedInfo() const
{
	return &GSpellSeedInfo::Infos[SeedType];
}

// BW1W120 0072a610 BW1M119 inlined
GMagicInfo* OneOffSpellSeed::GetMagicInfo() const
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(PowerUp);
}

// BW1W120 0072a640 BW1M119 0152f9c0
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

// BW1W120 0072a730 BW1M119 0152f740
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

// BW1W120 0072a840 BW1M119 0152f5d0
void OneOffSpellSeed::GetSpellGraphicPos(LHMatrix* matrix, float* scale)
{
	*matrix = Game3dObject->matrix;
	LHPoint centre = Game3dObject->matrix * Game3dObject->GetMesh()->GetBoundingBox().centre;
	*(LHPoint*)&matrix->m[9] = centre;
	*scale = Game3dObject->scale * ONE_OFF_SPELL_SEED_GRAPHIC_SCALE;
}

// BW1W120 0072ab00 BW1M119 0152f1c0
bool32_t OneOffSpellSeed::IsOneOffSpellAggressive(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->Aggressive;
}

// BW1W120 0072ab20 BW1M119 0152f130
bool32_t OneOffSpellSeed::IsOneOffSpellCompassionate(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->Compassionate;
}

// BW1W120 0072ab40 BW1M119 0152f0a0
bool32_t OneOffSpellSeed::IsOneOffSpellPlayful(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->Playful;
}

// BW1W120 0072ab60 BW1M119 0152f000
bool32_t OneOffSpellSeed::IsOneOffSpellToRestoreHealth(Creature* creature)
{
	return GetSeedInfo()->GetMagicInfoFromPULevel(POWER_UP_TYPE_NONE)->RestoresHealth;
}

// BW1W120 0072ac50 BW1M119 0152ee20
uint32_t OneOffSpellSeed::GetOverwritePickUpToolTip()
{
	GMagicInfo* info = GetMagicInfo();
	if (info != NULL)
	{
		return info->GetMagicEffectInfo()->ToolTip;
	}
	return GetSeedInfo()->PickUpToolTip;
}

// BW1W120 0072ac90 BW1M119 0152ed30
HELP_TEXT OneOffSpellSeed::GetQueryFirstEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpStartEnum;
	if (text == 0)
	{
		return Object::GetQueryFirstEnumText();
	}
	return text;
}

// BW1W120 0072acb0 BW1M119 0152eca0
HELP_TEXT OneOffSpellSeed::GetQueryLastEnumText()
{
	HELP_TEXT text = GetSeedInfo()->HelpEndEnum;
	if (text == 0)
	{
		return Object::GetQueryLastEnumText();
	}
	return text;
}

// BW1W120 0072a930 BW1M119 0152f3c0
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

// BW1W120 0072aa20 BW1M119 0152f250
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

// BW1W120 0072ab80 BW1M119 0152eec0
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
