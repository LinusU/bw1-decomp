#include "GameTimeConstants.h"
#include "HalfLifeConstants.h" /* For OneOverLogHalf */
#include "SpellIcon.h"
#include "SpellSeedGraphic.h"
#include "SpellIconInfo.h"
#include "CreatureInfo.h"
#include "SpellSeedInfo.h"
#include <math.h> /* For cos, sin */
#include "Audio.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "GJUtils.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicInfo.h"
#include "Player.h"
#include "SpellSeed.h"
#include "WorshipSite.h"
#include "WorshipSpellIcon.h"
#include "PSysGlobal.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h> /* For LH3DMesh::GetVerticesCount */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For TWO_PI */
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <chlasm/AllMeshes.h> /* For MSH_S_PULSE_OUT */
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <chlasm/LHSample.h>

inline LightSheet::~LightSheet()
{
	Close();
}

// BW1W120 00d9d3e8
GSpellIconInfo GSpellIconInfo::Infos[SPELL_ICON_INFO_LAST];

#define SPELL_SEED_GRAPHIC_MESH_UPDATE_INTERVAL 30
#define SPELL_SEED_GRAPHIC_DEFAULT_BAND_ALPHA   60
#define SPELL_SEED_GRAPHIC_PSYS_LIFT            1.0f
#define SPELL_SEED_GRAPHIC_BAND_MESH            ".\\data\\spells\\meshes\\Power_Up_Band.L3d"
#define SPELL_ICON_SPELL_POS_LIFT         1.0f
#define SPELL_ICON_SEED_GRAPHIC_SIZE      1.0f
#define SPELL_ICON_CLICK_SAMPLE           LH_SAMPLE_G_CLICKONSPELL_01
#define SPELL_ICON_CLICK_PITCH_LAST_INDEX 5
#define SPELL_ICON_CLICK_PITCH_COUNT      7
#define SPELL_ICON_CHARGE_RING_POINTS          10
#define SPELL_ICON_CHARGE_RING_RADIUS          1.0f
#define SPELL_ICON_CHARGE_RING_WAVE_HEIGHT     6.0f
#define SPELL_ICON_CHARGE_RING_SCALE           1.5f
#define SPELL_ICON_CHARGE_MIN_POWER            0.2f
#define SPELL_ICON_READY_GLOW_CYCLES           2.0f
#define SPELL_ICON_READY_GLOW_MIN              0.1f
#define SPELL_ICON_READY_GLOW_MAX              0.6f
#define SPELL_ICON_GLOW_FULL_BRIGHTNESS        255.0f
#define SPELL_ICON_CHARGE_GLOW_RAMP_SECONDS    1.5f
#define SPELL_ICON_CHARGE_GLOW_WOBBLE_RATE     8.0f
#define SPELL_ICON_CHARGE_GLOW_RAMP_BRIGHTNESS 205.0f
#define SPELL_ICON_CHARGE_GLOW_BASE_BRIGHTNESS 50
#define SPELL_ICON_PULSE_START_FRACTION        0.1f
#define SPELL_ICON_PULSE_SECONDS               1.0f
#define SPELL_ICON_PULSE_START_SCALE           3.0f
#define SPELL_ICON_PULSE_LIFT                  0.1f
#define SPELL_ICON_PULSE_ALPHA_SHIFT           24
#define SPELL_ICON_COLOUR_MASK                 0xffffff
#define SPELL_ICON_MILLISECONDS_TO_SECONDS     0.001f

// BW1W120 00d9d3d0
LHListHead<SpellSeedGraphic> SpellSeedGraphic::List;

// BW1W120 00726f10 BW1M119 inlined
static void SetGraphicToZero(SpellSeedGraphic* graphic)
{
	graphic->next = NULL;
	graphic->Game3dObject = NULL;
	graphic->PUBand = NULL;
	graphic->UVFrame = 0.0f;
	graphic->PulsePhase = 0.0f;
	graphic->YAngle = 0.0f;
	graphic->BandSpinAngle = 0.0f;
	graphic->BandAngle = 0.0f;
	graphic->SeedType = SPELL_SEED_TYPE_NONE;
	graphic->Player = NULL;
	graphic->PSys = NULL;
	graphic->Size = 1.0f;
	graphic->BandScale = 1.0f;
	graphic->InterpolateParticles = true;
	graphic->power_up_type = POWER_UP_TYPE_NONE;
	graphic->BandPos = LHPoint(0.0f, 0.0f, 0.0f);
	graphic->BandAlpha = SPELL_SEED_GRAPHIC_DEFAULT_BAND_ALPHA;
}

// BW1W120 007273a0 BW1M119 inlined
static void ProcessParticles(SpellSeedGraphic* graphic)
{
	if (graphic->InterpolateParticles && graphic->PSys != NULL)
	{
		PSysProcessInfo info;
		graphic->PSys->Process(info);
	}
}

// BW1W120 00725ea0 BW1M119 0110bb30
void* SpellSeedGraphic::operator new(size_t size, const char* file_name, uint32_t line)
{
	return ::operator new(size);
}

// BW1W120 00725f30 BW1M119 0152c180
MESH_LIST GSpellIconInfo::GetMesh() const
{
	return (MESH_LIST)field_0x120;
}

// BW1W120 00725fb0 BW1M119 0152e340
GSpellIconInfo::~GSpellIconInfo() {}

// BW1W120 00725fe0 BW1M119 010179f0
void SpellIcon::UpdateChargingData() {}

// BW1W120 00725ff0 BW1M119 0152cd50
SpellIcon::SpellIcon(const MapCoords& coords, const GSpellIconInfo* icon_info, const GSpellSeedInfo* info,
                     float y_angle, float scale, float percent_built, int under_construction)
	: MultiMapFixed(coords, icon_info, y_angle, scale, percent_built, under_construction)
{
	graphic = NULL;
	seed_info = NULL;
	SpellCoords = LH3DMapCoords(0.0f, 0.0f);
	SetToZero();
	seed_info = info;
	SpellCoords = Pos;
}

// BW1W120 00726080 BW1M119 0152ccb0
SpellIcon::~SpellIcon() {}

// BW1W120 007260a0 BW1M119 0152cbe0
void SpellIcon::ToBeDeleted(int delete_now)
{
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	if (graphic.Get() != NULL)
	{
		graphic.Get()->ToBeDeleted(0);
		graphic.Clear();
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}

// BW1W120 007260f0 BW1M119 0152caf0
void SpellIcon::SetToZero()
{
	field_0x84 = 0;
	graphic = NULL;
	SpecularColor = 0;
	SpellCoords = LH3DMapCoords(0.0f, 0.0f);
}

// BW1W120 00726140 BW1M119 0152c9d0
void SpellIcon::GetSpellPos(MapCoords* pos)
{
	GetSpecialPos(0, pos);
	pos->altitude += SPELL_ICON_SPELL_POS_LIFT;
}

// BW1W120 00726160 BW1M119 0152c920
void SpellIcon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	Game3dObject->GetMesh()->flags |= LH3D_MESH_FLAGS_UNKNOWN_15;
	Game3dObject->SetShadowOnTexture(true);
}

// BW1W120 007261a0 BW1M119 0152c800
void SpellIcon::Create3DObject()
{
	const GObjectInfo* object_info = info;
	Game3dObject = Game3DObject::Create(Pos, LH3DObject::STATIC, object_info->GetMesh(), GetYAngle(), GetScale());
	if (Game3dObject != NULL)
	{
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		Create3DSpellObject();
	}
}

// BW1W120 00726210 BW1M119 0152c650
void SpellIcon::Create3DSpellObject()
{
	if (!IsAvailable())
	{
		return;
	}
	MapCoords coords;
	GetSpellPos(&coords);
	graphic = SpellSeedGraphic::Create(coords, GetSpellSeedType(), GetPlayer(), SPELL_ICON_SEED_GRAPHIC_SIZE,
	                                   POWER_UP_TYPE_NONE);
	if (graphic.Get() != NULL)
	{
		graphic.Get()->SetAutoUpdate(false);
	}
}

// BW1W120 00726280 BW1M119 0152c5e0
GMagicEffectInfo* SpellIcon::GetMagicEffectInfo(GESTURE_TYPE gesture)
{
	return GetMagicInfo(gesture)->GetMagicEffectInfo();
}

// BW1W120 007262a0 BW1M119 0152c560
GMagicInfo* SpellIcon::GetMagicInfoFromPULevel(POWER_UP_TYPE power_up)
{
	return seed_info->GetMagicInfoFromPULevel(power_up);
}

// BW1W120 007262c0 BW1M119 0152c4e0
GMagicInfo* SpellIcon::GetMagicInfo(GESTURE_TYPE gesture)
{
	return seed_info->GetMagicInfo(gesture);
}

// BW1W120 007262e0 BW1M119 0152c450
bool32_t SpellIcon::GetInteract()
{
	return (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && GGame::g_game->MyInterface()->GetInteractObject() == this;
}

// BW1W120 00726310 BW1M119 0152c2b0
bool32_t SpellIcon::IsSpellSeed(SPELL_SEED_TYPE type)
{
	return seed_info.Get() == &GSpellSeedInfo::Infos[type];
}

// BW1W120 00726360 BW1M119 0152c220
SPELL_SEED_TYPE SpellIcon::GetSpellSeedType()
{
	return GSpellSeedInfo::GetTypeFromInfo(seed_info.Get());
}

// BW1W120 00726380 BW1M119 0152c1c0
MAGIC_TYPE SpellIcon::GetMagicType()
{
	return seed_info->GetFirstMagicType();
}

// BW1W120 007263c0 BW1M119 0152c070
uint32_t SpellIcon::InterfaceValidToTap(GInterfaceStatus* status)
{
	if (!IsFunctional())
	{
		return false;
	}
	if ((GGame::g_game->GameFlags & GAME_FLAG_ACTIVATE_CREATURE_DESIRES) && GetPlayer()->IsNeutral())
	{
		return true;
	}
	return status->GetPlayer() == GetPlayer();
}

// BW1W120 00726420 BW1M119 0152c010
uint32_t SpellIcon::GetOverwriteTapToolTip()
{
	return seed_info->PickUpToolTip;
}

// BW1W120 00726430 BW1M119 0152bf30
uint32_t SpellIcon::InterfaceTap(GInterfaceStatus* status)
{
	WorshipSpellIcon* icon = GetWorshipSpellIcon();
	if (icon == NULL)
	{
		return false;
	}
	if (icon->ActualInterfaceTap(status) == true && status == GGame::g_game->MyInterfaceStatus())
	{
		PlayClickedOnSound(GetSpellIconPlacementIndex());
	}
	return true;
}

// BW1W120 00726490 BW1M119 0152be10
void SpellIcon::PlayClickedOnSound(long placement_index)
{
	static const uint32_t pitches[SPELL_ICON_CLICK_PITCH_COUNT] = {100, 115, 130, 145, 155, 175, 190};

	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.Positional = false;
	options.AttachedObject = NULL;
	options.SampleNumber = SPELL_ICON_CLICK_SAMPLE;
	options.Pitch = pitches[max(0L, min(placement_index, (long)SPELL_ICON_CLICK_PITCH_LAST_INDEX))];
	GGlobal::Global.audio->PlaySoundEffect(&options);
}

// BW1W120 00726540 BW1M119 0152bd70
GPlayer* SpellIcon::GetPlayer()
{
	if (GetWorshipSite() != NULL)
	{
		return GetWorshipSite()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

// BW1W120 00726570 BW1M119 0152bce0
void SpellIcon::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	if (graphic.Get() != NULL)
	{
		graphic.Get()->SetPlayer(player);
	}
}

// BW1W120 007265d0 BW1M119 0152bb70
int SpellIcon::MoveMapObject(const MapCoords& coords)
{
	int result = Object::MoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		float   scale = GetScale();
		float   y_angle = GetYAngle();
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
		Game3dObject->LH3DObject::SetPosition(point, y_angle, scale);
	}
	if (graphic.Get() != NULL)
	{
		MapCoords spell_pos;
		GetSpellPos(&spell_pos);
		graphic.Get()->MoveMapObject(spell_pos);
	}
	return result;
}

// BW1W120 00726690 BW1M119 0152bae0
SpellIcon::TChargingData::TChargingData()
{
	PulseObject = NULL;
	SheetInitialised = false;
	field_0x74 = 0;
	field_0x70 = -1;
}

// BW1W120 007266b0 BW1M119 0152ba10
SpellIcon::TChargingData::~TChargingData()
{
	if (PulseObject != NULL)
	{
		PulseObject->Release();
	}
	if (SheetInitialised)
	{
		Sheet.Close();
	}
}

// BW1W120 007266e0 BW1M119 0152b890
void SpellIcon::TChargingData::Init(SpellIcon* icon)
{
	PulseObject = LH3DObject::Create(LH3DObject::STATIC);
	if (PulseObject != NULL)
	{
		MaterialProperties props = {true, false, true, true, true};
		PulseObject->SetMesh(LH3DMesh::GetPackedMesh(MSH_S_PULSE_OUT), NULL, NULL);
		GJUtils::SetMaterialProperties(PulseObject->GetMesh(), props);
		PulseObject->SetDynamicLighting(false);
		PulseObject->SetCastDynamicShadow(false);
		PulseObject->SetShadowOnTexture(false);
	}
	field_0x70 = -1;
	field_0x74 = 0;
}

// BW1W120 007267a0 BW1M119 0152b170
void SpellIcon::TChargingData::Draw(SpellIcon* icon)
{
	unsigned long     colour = icon->GetPlayer()->GetPlayerColour();
	WorshipSpellIcon* worship = icon->GetWorshipSpellIcon();
	if (worship == NULL)
	{
		return;
	}
	if (PulseObject == NULL)
	{
		Init(icon);
		if (PulseObject == NULL)
		{
			return;
		}
	}

	float power = 0.0f;
	bool  ready = false;
	if (worship->GetHeldSpellSeed() != NULL)
	{
		power = 1.0f;
		ready = true;
	}
	else if (worship->GetChantStore() != 0.0f)
	{
		power = worship->GetPower();
		if (worship->GetChantNeededForSpellSeed() <= 0.0f)
		{
			ready = true;
		}
	}
	bool charging = worship->IsCharging(NULL);
	if (charging)
	{
		power = (SPELL_ICON_CHARGE_MIN_POWER + power) / (SPELL_ICON_CHARGE_MIN_POWER + 1.0f);
	}

	icon->SpecularColor = 0;
	if (ready)
	{
		float wave = (sin(PSysGlobal::GetTimerFraction() * SPELL_ICON_READY_GLOW_CYCLES * TWO_PI) + 1.0f) * 0.5f;
		float brightness =
			(SPELL_ICON_READY_GLOW_MIN + (SPELL_ICON_READY_GLOW_MAX - SPELL_ICON_READY_GLOW_MIN) * wave) *
			SPELL_ICON_GLOW_FULL_BRIGHTNESS;
		int scale = (int)brightness & 0xff;
		icon->SpecularColor = LH3D_SCALE_COLOR(colour, scale);
	}
	else if (charging)
	{
		float seconds =
			((float)(GGame::g_game->data.GameTurn - worship->GetTurnChargingStarted()) + GGame::g_game->TurnFraction) *
			GGameInfo::Info.MillisecondsPerGameTurn * SPELL_ICON_MILLISECONDS_TO_SECONDS;
		int scale = SPELL_ICON_CHARGE_GLOW_BASE_BRIGHTNESS;
		if (seconds < SPELL_ICON_CHARGE_GLOW_RAMP_SECONDS)
		{
			float ramp = (1.0f - cos(SPELL_ICON_CHARGE_GLOW_WOBBLE_RATE * seconds)) * 0.5f *
			             (1.0f - seconds / SPELL_ICON_CHARGE_GLOW_RAMP_SECONDS);
			ramp = max(0.0f, min(ramp, 1.0f));
			scale =
				((int)(ramp * SPELL_ICON_CHARGE_GLOW_RAMP_BRIGHTNESS) + SPELL_ICON_CHARGE_GLOW_BASE_BRIGHTNESS) & 0xff;
		}
		icon->SpecularColor = LH3D_SCALE_COLOR(colour, scale);
	}

	if (!SheetInitialised)
	{
		SheetInitialised = true;
		Sheet.Init(SPELL_ICON_CHARGE_RING_POINTS);
		for (int i = 0; i < SPELL_ICON_CHARGE_RING_POINTS; i++)
		{
			float   angle = (float)i * TWO_PI * (1.0f / (SPELL_ICON_CHARGE_RING_POINTS - 1));
			LHPoint point(cos(angle) * SPELL_ICON_CHARGE_RING_RADIUS, 0.0f, sin(angle) * SPELL_ICON_CHARGE_RING_RADIUS);
			Sheet.Points[i] = icon->Game3dObject->matrix * point;
		}
		Sheet.WaveHeight = SPELL_ICON_CHARGE_RING_WAVE_HEIGHT;
		Sheet.SetScaleFac(SPELL_ICON_CHARGE_RING_SCALE);
	}

	Sheet.Colour = colour & SPELL_ICON_COLOUR_MASK;
	Sheet.PulseLevel = power;
	Sheet.Update((float)LH3DTech::g_game_time_inc * SPELL_ICON_MILLISECONDS_TO_SECONDS);
	Sheet.Material = GlobalTextures::GetLightSheetMaterial();
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(&Sheet, (LH3DZSorter::DrawCallback)&LightSheet::Draw,
		                                  LH3DTech::GetValueForZSorter(Sheet.Centre), 0);
	}

	if (!charging)
	{
		return;
	}
	float elapsed =
		PSysGlobal::GetSecondsSinceTimerFraction(SPELL_ICON_PULSE_START_FRACTION) / SPELL_ICON_PULSE_SECONDS;
	if (elapsed < 0.0f || elapsed > 1.0f)
	{
		return;
	}
	float fade = 1.0f - elapsed;
	float scale = fade * SPELL_ICON_PULSE_START_SCALE;
	float lift = icon->Game3dObject->GetMesh()->BoundingBox.size.y * 2.0f * SPELL_ICON_PULSE_LIFT;
	PulseObject->matrix = icon->Game3dObject->matrix;
	LHMatrix& matrix = PulseObject->matrix;
	matrix._41 += matrix._21 * lift;
	matrix._42 += matrix._22 * lift;
	matrix._43 += matrix._23 * lift;
	matrix._11 *= scale;
	matrix._12 *= scale;
	matrix._13 *= scale;
	matrix._21 *= scale;
	matrix._22 *= scale;
	matrix._23 *= scale;
	matrix._31 *= scale;
	matrix._32 *= scale;
	matrix._33 *= scale;
	PulseObject->color = colour & SPELL_ICON_COLOUR_MASK;
	PulseObject->color |= ((long)(SPELL_ICON_GLOW_FULL_BRIGHTNESS * elapsed) & 0xff) << SPELL_ICON_PULSE_ALPHA_SHIFT;
	PulseObject->AddDrawing();
}

// BW1W120 00726d20 BW1M119 0152b110
void SpellIcon::DrawMagicSystem()
{
	ChargingData.Draw(this);
}

// BW1W120 00726d30 BW1M119 0152b050
void SpellIcon::DrawSpellSeedGraphic(uint8_t alpha)
{
	if (graphic.Get() != NULL && IsDrawSeedGraphic())
	{
		graphic.Get()->UpdateOnly(LH3DTech::g_game_time_inc);
		graphic.Get()->DrawSpellGraphic(this, false, true, alpha);
	}
}

// BW1W120 00726dc0 BW1M119 0152af50
SpellSeedGraphic::SpellSeedGraphic()
{
	SetGraphicToZero(this);
	next = List.head;
	List.head = this;
	List.count++;
}


uint32_t SpellSeedGraphic::GetSaveType()
{
	return GAME_THING_TYPE_SPELL_SEED_GRAPHIC;
}

char* SpellSeedGraphic::GetDebugText()
{
	return "SpellSeedGraphic:";
}

const char* SpellSeedGraphic::GetText()
{
	return "Seed Graphics";
}

bool SpellIcon::InteractsWithPhysicsObjects()
{
	return false;
}

uint32_t SpellIcon::Process()
{
	return 1;
}

int SpellIcon::GetSpellIconPlacementIndex()
{
	return 0;
}

GSpellSeedInfo* SpellIcon::GetSpellSeedInfo() const
{
	return (GSpellSeedInfo*)seed_info.Get();
}

GBaseInfo* GSpellIconInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPELL_ICON_INFO_LAST;
	return Infos;
}

// BW1W120 00726e50 BW1M119 01528be0
SpellSeedGraphic::~SpellSeedGraphic() {}

// BW1W120 00726e70 BW1M119 inlined
SpellSeedGraphic::SpellSeedGraphic(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                   POWER_UP_TYPE effect)
{
	SetGraphicToZero(this);
	SeedType = type;
	power_up_type = effect;
	next = List.head;
	List.head = this;
	List.count++;
	Player = player;
	Size = size;
	PSys = NULL;
	Pos = coords;
}

// BW1W120 00726f60 BW1M119 0152ac10
SpellSeedGraphic* SpellSeedGraphic::Create(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                           POWER_UP_TYPE effect)
{
	SpellSeedGraphic* graphic = NEW(623) SpellSeedGraphic(coords, type, player, size, effect);
	if (graphic != NULL)
	{
		graphic->CreateGraphic(graphic->Pos);
	}
	return graphic;
}

// BW1W120 00726fe0 BW1M119 0152a830
void SpellSeedGraphic::ToBeDeleted(bool32_t delete_now)
{
	if (List.head == this)
	{
		List.head = next;
		List.count--;
		next = NULL;
	}
	else
	{
		for (SpellSeedGraphic* graphic = List.head; graphic != NULL; graphic = graphic->next)
		{
			if (graphic->next == this)
			{
				graphic->next = next;
				List.count--;
				next = NULL;
				break;
			}
		}
	}
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (PUBand != NULL)
	{
		PUBand->Release();
		PUBand = NULL;
	}
	if (PSys != NULL)
	{
		delete PSys;
		PSys = NULL;
	}
	GameThingWithPos::ToBeDeleted(false);
}

// BW1W120 00727060 BW1M119 0152a7b0
void SpellSeedGraphic::SetPowerUpType(POWER_UP_TYPE type)
{
	power_up_type = type;
	if (type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

// BW1W120 00727080 BW1M119 0152a6d0
void SpellSeedGraphic::CreatePUBand()
{
	if (PUBand == NULL)
	{
		PUBand = Game3DObject::Create(LH3DObject::STATIC);
		MaterialProperties props = {true, false, true, true, true};
		PUBand->SetMesh(GJUtils::GetSharedMesh(SPELL_SEED_GRAPHIC_BAND_MESH, props), NULL, NULL);
	}
}

// BW1W120 007270e0 BW1M119 0152a530
void SpellSeedGraphic::ConvertFromCentrePos(const MapCoords& centre, MapCoords* coords, LHPoint* point)
{
	BandPos = centre.GetLHPoint();
	*coords = centre;
	GLandscape::ConvertMapCoordToLandscapePoint(centre, *point);
	GSpellSeedInfo* info = GetSpellSeedInfo();
	coords->altitude += info->MapHeightOffset * Size;
	point->y += info->LandscapeHeightOffset * Size;
}

// BW1W120 00726f00
void SpellSeedGraphic::CreateGraphic(const MapCoords& coords)
{
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		CreateGraphicObject();
	}
}

// BW1W120 00727190 BW1M119 0152a2c0
void SpellSeedGraphic::CreateGraphicObject()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	LHPoint   point;
	MapCoords centre = Pos;
	ConvertFromCentrePos(centre, &Pos, &point);
	MESH_LIST mesh = GetSpellSeedInfo()->Mesh;
	Game3dObject = Game3DObject::Create(Pos, Object::Get3DType(mesh), mesh, 0.0f, 1.0f);
	if (Game3dObject != NULL)
	{
		SpellSeed::ReplaceMeshGivenSeedType(SeedType, Game3dObject, GetPlayer());
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		LHPoint position;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, position);
		if (Size != 1.0f)
		{
			Game3dObject->matrix.SetScale(Size);
			Game3dObject->matrix.PostTranslation(position);
		}
		else
		{
			Game3dObject->matrix.Translation(position);
		}
		Game3dObject->scale = Size;
		Game3dObject->y_angle = 0.0f;
	}
	PARTICLE_TYPE particleType = GetParticleType();
	if (particleType != PARTICLE_TYPE_NONE)
	{
		PSys = PSysInterface::Create(NULL, particleType, point, LHPoint(0.0f, 0.0f, 0.0f), Size,
		                             PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->AddTarget(this);
			PSys->SetPlayer(GetPlayer());
		}
	}
	if (power_up_type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

// BW1W120 00727340 BW1M119 0152a280
float SpellSeedGraphic::GetScale()
{
	return Size;
}

// BW1W120 00727350 BW1M119 01084060
void SpellSeedGraphic::ProcessSpellSeedGraphics()
{
	for (SpellSeedGraphic* graphic = List.head; graphic != NULL; graphic = graphic->next)
	{
		ProcessParticles(graphic);
	}
	if (GGame::g_game->data.GameTurn % SPELL_SEED_GRAPHIC_MESH_UPDATE_INTERVAL == 0)
	{
		for (SpellSeedGraphic* graphic = List.head; graphic != NULL; graphic = graphic->next)
		{
			graphic->ChangeMeshIfNeeded();
		}
	}
}

// BW1W120 00727440 BW1M119 01529fd0
void SpellSeedGraphic::ChangeMeshIfNeeded()
{
	if (Game3dObject != NULL && SeedType == SPELL_SEED_TYPE_FLOCK_FLYING)
	{
		SpellSeed::ReplaceMeshGivenSeedType(SeedType, Game3dObject, GetPlayer());
	}
}

// BW1W120 007274d0 BW1M119 01529e80
void SpellSeedGraphic::Update(const LHPoint& point, float scale, long time)
{
	if (PSys != NULL)
	{
		PSys->SetOrigin(point);
		PSys->SetMagnitude(scale);
		PSysProcessInfo info;
		PSys->Process(info, time);
	}
}

// BW1W120 00727590 BW1M119 01529d70
void SpellSeedGraphic::UpdateOnly(long time)
{
	if (PSys != NULL)
	{
		PSysProcessInfo info;
		PSys->Process(info, time);
	}
}

// BW1W120 00727630 BW1M119 01529cb0
void SpellSeedGraphic::DrawUpdateAtPos(const LHMatrix& matrix, float scale)
{
	Size = scale;
	LHPoint point;
	ConvertFromCentrePos(MapCoords(matrix.GetPos()), &Pos, &point);
	Update(point, scale, LH3DTech::g_game_time_inc);
}

// BW1W120 00727680 BW1M119 01529c60
void SpellSeedGraphic::SetAutoUpdate(bool auto_update)
{
	InterpolateParticles = auto_update;
}

// BW1W120 00727690 BW1M119 01529be0
bool32_t SpellSeedGraphic::IsSpellG3DObjectDrawn()
{
	return GetSpellSeedInfo()->DrawsMesh;
}

// BW1W120 007276a0 BW1M119 01529ba0
GPlayer* SpellSeedGraphic::GetPlayer()
{
	return Player;
}

// BW1W120 007276b0 BW1M119 01529af0
void SpellSeedGraphic::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	Player = player;
	if (PSys != NULL)
	{
		PSys->SetPlayer(player);
	}
}

// BW1W120 007276e0 BW1M119 01529a70
PARTICLE_TYPE SpellSeedGraphic::GetParticleType()
{
	return GetSpellSeedInfo()->ParticleType;
}

// BW1W120 00727700 BW1M119 015299f0
GSpellSeedInfo* SpellSeedGraphic::GetSpellSeedInfo() const
{
	return GSpellSeedInfo::GetInfo() + SeedType;
}

// BW1W120 00727720 BW1M119 01529850
void SpellSeedGraphic::MoveMapObject(const MapCoords& coords)
{
	Pos = coords;
	if (PSys != NULL)
	{
		MapCoords lifted = coords;
		lifted.altitude += SPELL_SEED_GRAPHIC_PSYS_LIFT;
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(lifted, point);
		PSys->SetOriginAndMoveAllAtoms(point);
	}
}

// BW1W120 007277b0 BW1M119 01529770
int SpellSeedGraphic::ForDrawFXGetNumVertices()
{
	if (Game3dObject != NULL)
	{
		return Game3dObject->GetMesh()->GetVerticesCount();
	}
	return 0;
}

// BW1W120 00727800 BW1M119 01529580
bool SpellSeedGraphic::ForDrawFXGetVertexPos(int index, LHPoint* pos)
{
	if (Game3dObject != NULL)
	{
		LH3DMesh* mesh = Game3dObject->GetMesh();
		if (mesh != NULL)
		{
			if (index > mesh->GetVerticesCount())
			{
				return false;
			}
			LH3DSubMesh** submesh = mesh->GetListPtrSubmesh();
			LH3DSubMesh** submeshEnd = submesh + mesh->GetSubmeshCount();
			for (; submesh < submeshEnd; submesh++)
			{
				LH3DPrimitive** primitive = (*submesh)->GetListPtrPrimitive();
				LH3DPrimitive** primitiveEnd = primitive + (*submesh)->GetPrimitiveCount();
				for (; primitive < primitiveEnd; primitive++)
				{
					int count = (*primitive)->GetVerticesCount();
					if (index < count)
					{
						LH3DVertex* vertex = (*primitive)->GetListVertex() + index;
						pos->Set(vertex->position);
						Game3dObject->matrix.TransformPoint(*pos);
						return true;
					}
					index -= count;
				}
			}
		}
	}
	return false;
}

// BW1W120 00727940 BW1M119 01529440
bool32_t SpellIcon::Save(GameOSFile& file)
{
	if (!MultiMapFixed::Save(file))
	{
		return false;
	}
	file.WriteInfo((const GBaseInfo*)seed_info.Get());
	file.WriteIt(SpellCoords);
	file.WriteIt(SpecularColor);
	return true;
}

// BW1W120 00727a00 BW1M119 01529310
bool32_t SpellIcon::Load(GameOSFile& file)
{
	if (!MultiMapFixed::Load(file))
	{
		return false;
	}
	file.ReadInfo((const GBaseInfo**)&seed_info);
	file.ReadIt(SpellCoords);
	file.ReadIt(SpecularColor);
	return true;
}

// BW1W120 00727ac0 BW1M119 01529070
bool32_t SpellSeedGraphic::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	file.ReadIt(BandAlpha);
	file.ReadIt(BandScale);
	file.ReadIt(BandPos);
	file.ReadIt(InterpolateParticles);
	file.ReadIt(SeedType);
	file.ReadPtr((GameThing**)&Player);
	file.ReadIt(Size);
	file.ReadIt(power_up_type);
	return true;
}

// BW1W120 00727c70 BW1M119 01528db0
bool32_t SpellSeedGraphic::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WriteIt(BandAlpha);
	file.WriteIt(BandScale);
	file.WriteIt(BandPos);
	file.WriteIt(InterpolateParticles);
	file.WriteIt(SeedType);
	file.WritePtr(Player);
	file.WriteIt(Size);
	file.WriteIt(power_up_type);
	return true;
}

// BW1W120 00727e30 BW1M119 01528d50
void SpellSeedGraphic::ResolveLoad()
{
	CreateGraphic(Pos);
}
