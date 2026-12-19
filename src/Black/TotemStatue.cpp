#include "MapCellConstants.h"
#include "CreatureAttitudeConstants.h"
#include "GameTimeConstants.h"
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string> /* For the std::ctype<unsigned short>::id guard */
#endif
#include "TotemStatue.h"

#include <math.h> /* For fabs */
#include <float.h>
#include <string.h>
#include <windows.h> /* For GetTickCount */
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHTimer.h>

#include "Audio.h"        /* For GAudio */
#include "Game3DObject.h" /* For Game3DObject */
#include "Global.h"       /* For GGlobal */
#include "SoundTag.h"     /* For SoundTag */
#include "TotemStatueInfo.h"
#include "Town.h"
#include "TownCentre.h"

#include "ColourConstants.h" /* For White */
#include "Citadel.h"
#include "ControlHand.h"
#include "Creature.h"
#include "Interface.h"
#include "Packet.h"
#include "Reaction.h"
#include "SoundGuidance.h"
#include "CitadelHeart.h"
#include "Game.h"
#include "GameOSFile.h"
#include "HelpSystem.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "Player.h"
#include "ToolTips.h"
#include "Utils.h"
#include "WorshipSite.h"

#define TOTEM_STATUE_ZOOM_TURNS_PER_PERCENTAGE  5200.0f
#define TOTEM_STATUE_MIN_ZOOM_TURNS             0.001f
#define TOTEM_STATUE_SETTLED_DISTANCE           0.005f
#define TOTEM_STATUE_RISE_METRES_PER_PERCENTAGE 8.0f
#define TOTEM_STATUE_CREATURE_TOTEM_HEIGHT      2.729f
#define TOTEM_STATUE_PERCENTAGE_SCALE           100.0f
#define TOTEM_STATUE_MOVING_ALPHA               0x80
#define TOTEM_STATUE_ALPHA_SHIFT                24

GTotemStatueInfo GTotemStatueInfo::Infos[TRIBE_TYPE_LAST];

static MapCoords GetTotemCoords(TownCentre* town_centre)
{
	MapCoords coords;
	town_centre->GetTotemPos(&coords);
	return coords;
}

static void SetColorAlpha(Game3DObject* object, uint32_t alpha)
{
	object->color = (object->color & ~(0xffu << TOTEM_STATUE_ALPHA_SHIFT)) | (alpha << TOTEM_STATUE_ALPHA_SHIFT);
}

static float BaseRiseOf(const TotemStatue* statue)
{
	float rise;
	memcpy(&rise, &statue->field_0x98, sizeof(rise));
	return rise;
}

static void PlaceStatueObjects(TotemStatue* statue, LHPoint& pos, float rise_change)
{
	pos.y += rise_change;
	MapCoords coords(pos);
	SetPositionOnMap(statue->Game3dObject, coords, statue->GetYAngle(), statue->GetScale());
	coords.SetAltitude(coords.Altitude() + TOTEM_STATUE_CREATURE_TOTEM_HEIGHT);
	SetPositionOnMap(statue->Object::Game3dObject, coords, statue->GetYAngle(), statue->GetScale());
}

static void DrawTranslucent(Game3DObject* object)
{
	object->SetDrawWithGlobalAlpha(true);
	SetColorAlpha(object, TOTEM_STATUE_MOVING_ALPHA);
	object->AddForDrawing(NULL);
	object->SetDrawWithGlobalAlpha(false);
}

TotemStatue::~TotemStatue()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

TotemStatue* TotemStatue::Create(TownCentre* town_centre)
{
	TRIBE_TYPE   tribe = town_centre->GetTribeType();
	TotemStatue* totem = NEW(104) TotemStatue(town_centre, &GTotemStatueInfo::Infos[tribe]);
	if (totem != NULL)
	{
		MapCoords coords;
		town_centre->GetTotemPos(&coords);
		totem->CallVirtualFunctionsForCreation(coords);
		totem->AddToPlayer();
	}
	return totem;
}

void TotemStatue::CallVirtualFunctionsForCreation(const MapCoords&)
{
	MapCoords special_pos;
	Game3dObject = Game3DObject::Create(Get3DType());
	Game3dObject->SetShadowOnTexture(false);
	GetWorldMatrix(&Game3dObject->matrix);
	Game3dObject->scale = GetScale();
	Game3dObject->y_angle = GetYAngle();
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	if (Game3dObject->GetSpecialPos(0, special_pos) == 1)
	{
		MultiMapFixed::CallVirtualFunctionsForCreation(special_pos);
		Object::Game3dObject->SetShadowOnTexture(false);
	}
	else
	{
		InitialiseIsFixedForMapList();
	}
	WorshipSpeed2 = zoomer.GetCurrentValue();
	field_0x90 = WorshipSpeed2;
	field_0xd4 = 0;
	field_0x94 = WorshipSpeed2;
}

uint32_t TotemStatue::Process()
{
	int now = (int)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
	                (float)LH3DTech::g_timer.ElapsedTime);
	zoomer.Update((float)(uint32_t)(now - field_0xd0));
	field_0xd0 = now;
	if (fabsf(zoomer.GetCurrentValue() - zoomer.GetDestination()) < TOTEM_STATUE_SETTLED_DISTANCE && Moving != 0)
	{
		Moving = 0;
		SoundTag::Remove(this, LH_SAMPLE_G_TOTUMMOVE, AUDIO_SFX_BANK_TYPE_IN_GAME, true);
		LH_SamplePlayOptions options;
		LHPoint              pos = GetPos().GetLHPoint();
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_VILLAGEBELL;
		options.AttachedObject = this;
		options.Positional = true;
		options.XPos = pos.x;
		options.YPos = pos.y;
		options.ZPos = pos.z;
		options.Follow = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	return true;
}

void TotemStatue::AddToPlayer()
{
	if (GetTown() == NULL)
	{
		SetWorshipPercentage(0.0f);
		return;
	}
	if (GetTown()->GetWorshipSite() != NULL)
	{
		SetYAngle(GUtils::Get3DAngleFromXZ(Pos, GetTown()->GetWorshipSite()->Pos) + HALF_PI_F);
	}
	SetPlayersCreature();
	GetTown()->SetWorshipPercentage(0.0f);
}

void TotemStatue::SetPlayersCreature()
{
	if (Object::Game3dObject == NULL)
	{
		return;
	}
	RemoveMapObject();
	Object::Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetPlayer()->GetPlayerTotemForTown()), NULL, NULL);
	InsertMapObject();
	field_0x90 = FLT_MAX;
	field_0x94 = FLT_MAX;
	field_0xd4 = 1;
}

void TotemStatue::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	MultiMapFixed::ToBeDeleted(delete_now);
}

void TotemStatue::DeleteDependancys()
{
	if (town_centre.Get())
	{
		town_centre->totem_statue.Clear();
	}
}

bool TotemStatue::InteractsWithPhysicsObjects()
{
	return false;
}

SCRIPT_OBJECT_TYPE TotemStatue::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_TOTEM_STATUE;
}

void TotemStatue::ReactToPhysicsImpact(PhysicsObject* param_1, bool param_2) {}

float TotemStatue::IncreaseLife(float value)
{
	if (town_centre.Get())
	{
		return town_centre->IncreaseLife(value);
	}
	return Object::IncreaseLife(value);
}

float TotemStatue::ReduceLife(float value, GPlayer* player)
{
	if (town_centre.Get())
	{
		return town_centre->ReduceLife(value, player);
	}
	return MultiMapFixed::ReduceLife(value, player);
}

float TotemStatue::GetWorshipPercentage()
{
	return WorshipSpeed;
}

bool32_t TotemStatue::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	Creature* creature = status->GetPlayer()->GetCreature();
	if (creature)
	{
		creature->UpdateDesiresAfterObservingPlayerAction(CREATURE_DESIRE_TO_IMPRESS);
	}
	Reaction::CreateReaction(this, REACTION_REACT_TO_HAND_USING_TOTEM, status->GetPlayer(), true);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyStartLockedSelect()
{
	WorshipSpeed2 = GetWorshipSpeed();
	GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_HEAVY, 0x80000000);
	GGuidance::StartRaiseTotemSFX(*GGame::g_game->MyInterface()->status, WorshipSpeed2);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyEndLockedSelect()
{
	GGame::g_game->SetPacket(PACKET_TYPE_SET_WORSHIP_PERCENTAGE, GetIndexOffset(), WorshipSpeed2);
	GGuidance::EndRaiseTotemSFX(*GGame::g_game->MyInterface()->status, WorshipSpeed2);
	GGame::g_game->MyInterface()->StopImmersion(IMMERSION_EFFECT_TYPE_HEAVY);
	return true;
}

bool32_t TotemStatue::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		float value = info->HeightChange * 0.1f + WorshipSpeed2;
		if (value < 0.0f)
		{
			WorshipSpeed2 = 0.0f;
			return true;
		}
		if (value > 1.0f)
		{
			value = 1.0f;
		}
		WorshipSpeed2 = value;
	}
	return true;
}

float TotemStatue::GetWorshipSpeed()
{
	return WorshipSpeed;
}

void TotemStatue::SetWorshipPercentage(float percentage)
{
	float moveTime = (float)fabs(WorshipSpeed - percentage) * TOTEM_STATUE_ZOOM_TIME_PER_PERCENTAGE;
	WorshipSpeed = percentage;
	zoomer.SetDestination(percentage, moveTime);
	Moving = true;
	GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, LH_SAMPLE_G_VILLAGEBELL, AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundTag::Create(this, LH_SAMPLE_G_TOTUMMOVE, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
}

GPlayer* TotemStatue::GetPlayer()
{
	if (GetTown() != NULL)
	{
		return GetTown()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

bool32_t TotemStatue::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	if (status->GetPlayer() != GetPlayer() || !IsFunctional())
	{
		return false;
	}
	Citadel* citadel = GetPlayer()->GetCitadel();
	if (citadel == NULL || citadel->GetCitadelHeart() == NULL || !citadel->GetCitadelHeart()->IsBuilt())
	{
		return false;
	}
	Town* town = GetTown();
	if (town == NULL || town->GetWorshipSite() == NULL || !town->GetWorshipSite()->IsBuilt())
	{
		return false;
	}
	return true;
}

bool32_t TotemStatue::Save(GameOSFile& file)
{
	if (!MultiMapFixed::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)town_centre.Get());
	file.WriteIt(WorshipSpeed);
	file.WriteIt(field_0x84);
	file.WriteIt(WorshipSpeed2);
	return true;
}

bool32_t TotemStatue::Load(GameOSFile& file)
{
	if (!MultiMapFixed::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&town_centre);
	file.ReadIt(WorshipSpeed);
	zoomer.SetPosition(WorshipSpeed);
	file.ReadIt(field_0x84);
	file.ReadIt(WorshipSpeed2);
	Game3dObject = NULL;
	return true;
}

Town* TotemStatue::GetTown()
{
	if (town_centre.Get() != NULL)
	{
		return town_centre.Get()->GetTown();
	}
	return NULL;
}

WorshipSite* TotemStatue::GetWorshipSite()
{
	if (GetTown())
	{
		return GetTown()->GetWorshipSite();
	}
	return NULL;
}

bool32_t TotemStatue::NetworkFriendlyEndLockedSelect(GInterfaceStatus* param_1)
{
	return true;
}

void TotemStatue::ResolveLoad()
{
	Object::ResolveLoad();
	SetPlayersCreature();
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

void TotemStatue::Draw()
{
	int now = (int)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
	                (float)LH3DTech::g_timer.ElapsedTime);
	zoomer.Update((float)(uint32_t)(now - field_0xd0));
	field_0xd0 = now;
	if (!IsBuilt() || GetLife() <= 0.0f)
	{
		return;
	}

	float rise = WorshipSpeed2 * TOTEM_STATUE_RISE_METRES_PER_PERCENTAGE;
	float current_rise = zoomer.GetCurrentValue() * TOTEM_STATUE_RISE_METRES_PER_PERCENTAGE;
	if (Flags & GAME_THING_WITH_POS_FLAG_INTERACTING)
	{
		float swapped = rise;
		rise = current_rise;
		current_rise = swapped;
	}

	Game3DObject* creature_totem = Game3dObject;
	Game3DObject* statue = Object::Game3dObject;
	LHPoint       pos = creature_totem->matrix.GetPos();
	bool          moved = false;

	if (rise != current_rise)
	{
		float base_y = pos.y;
		PlaceStatueObjects(this, pos, rise - BaseRiseOf(this));
		field_0x94 = current_rise;
		Object::Game3dObject = creature_totem;
		DrawTranslucent(Object::Game3dObject);
		Object::Game3dObject = statue;
		DrawTranslucent(Object::Game3dObject);
		pos.y = base_y;
		moved = true;
	}

	if (current_rise != field_0x90 || moved)
	{
		if (field_0xd4 == 0 && GetPlayer() == GGame::g_game->MyPlayer())
		{
			ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_PEOPLE_WORSHIPPING,
			                        WorshipSpeed2 * TOTEM_STATUE_PERCENTAGE_SCALE);
		}
		field_0xd4 = 0;
		PlaceStatueObjects(this, pos, current_rise - BaseRiseOf(this));
		memcpy(&field_0x98, &current_rise, sizeof(field_0x98));
		field_0x90 = current_rise;
	}

	Object::Game3dObject = creature_totem;
	LH3DIsland::GetColorAndSpecularWithFog(&creature_totem->matrix.GetPos(), &creature_totem->color,
	                                       &creature_totem->specular);
	creature_totem->AddForDrawing(this);
	bool32_t on_screen = LH3DObject::g_b_last_on_screen;
	Object::Game3dObject = statue;
	LH3DIsland::GetColorAndSpecularWithFog(&statue->matrix.GetPos(), &statue->color, &statue->specular);
	statue->AddForDrawing(this);
	LH3DObject::g_b_last_on_screen |= on_screen;
}

MESH_LIST GTotemStatueInfo::GetMesh() const
{
	return Mesh;
}

GTotemStatueInfo::~GTotemStatueInfo() {}

TotemStatue::TotemStatue(TownCentre* tc, const GTotemStatueInfo* info)
	: MultiMapFixed(GetTotemCoords(tc), info, tc->GetYAngle(), tc->GetScale(), 1.0f,
                    (tc->FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
{
	town_centre = tc;
	zoomer.SetPosition(WorshipSpeed);
	field_0x98 = 0;
	Moving = 0;
	field_0xd0 = 0;
}

GBaseInfo* GTotemStatueInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = TRIBE_TYPE_LAST;
	return Infos;
}
