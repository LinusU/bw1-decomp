// Native implementation of the town totem statue that upstream has not decompiled yet.
#include <Black/GameOSFile.h>
#include <Black/TotemStatue.h>

#include <Black/Audio.h>
#include <Black/Citadel.h>
#include <Black/CitadelHeart.h>
#include <Black/InterfaceStatus.h>
#include <Black/Game3DObject.h>
#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/HelpSystem.h>
#include <Black/Landscape.h>
#include <Black/Player.h>
#include <Black/SoundTag.h>
#include <Black/ToolTips.h>
#include <Black/TotemStatueInfo.h>
#include <Black/Town.h>
#include <Black/TownCentre.h>
#include <Black/Utils.h>
#include <Black/WorshipSite.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHTimer.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include <windows.h> /* For GetTickCount */

#include <float.h>
#include <math.h>
#include <string.h>

// How long, in game turns, the statue takes to rise or sink across the whole worship range.
static const float TOTEM_STATUE_ZOOM_TURNS_PER_PERCENTAGE = 5200.0f;
static const float TOTEM_STATUE_MIN_ZOOM_TURNS = 0.001f;

// The statue has settled once it is this close to where it is heading.
static const float TOTEM_STATUE_SETTLED_DISTANCE = 0.005f;

static MapCoords GetTotemCoords(TownCentre* town_centre)
{
	MapCoords coords;
	town_centre->GetTotemPos(&coords);
	return coords;
}

// BW1W120 00737b20 BW1M119 0154f2c0
TotemStatue::TotemStatue(TownCentre* tc, const GTotemStatueInfo* info)
	: MultiMapFixed(GetTotemCoords(tc), info, tc->GetYAngle(), tc->GetScale(), 1.0f,
	                (tc->FixedFlags & FIXED_FLAG_UNDER_CONSTRUCTION) == FIXED_FLAG_UNDER_CONSTRUCTION)
{
	town_centre = tc;
	zoomer.SetPosition(WorshipSpeed);
	field_0x98 = 0;
	field_0xcc = 0;
	field_0xd0 = 0;
}

// BW1W120 00737bf0 BW1M119 0154f210
TotemStatue::~TotemStatue()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
}

// BW1W120 00737cc0 BW1M119 0154ec50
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

// BW1W120 00737d60 BW1M119 0154e980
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

// BW1W120 00737a70 BW1M119 0154c6e0
MESH_LIST GTotemStatueInfo::GetMesh() const
{
	return (MESH_LIST)field_0x120;
}

// BW1W120 00738270 BW1M119 0154e350
void TotemStatue::SetWorshipPercentage(float percentage)
{
	float zoom_turns = (float)fabs(WorshipSpeed - percentage) * TOTEM_STATUE_ZOOM_TURNS_PER_PERCENTAGE;
	WorshipSpeed = percentage;
	if (zoom_turns < TOTEM_STATUE_MIN_ZOOM_TURNS)
	{
		zoomer.SetPosition(percentage);
	}
	else
	{
		zoomer.SetDestination(percentage, zoom_turns);
	}
	field_0xcc = 1;
	GGlobal::Global.audio->ReleaseLoopOnSoundEffect(this, LH_SAMPLE_G_VILLAGEBELL, AUDIO_SFX_BANK_TYPE_IN_GAME);
	SoundTag::Create(this, LH_SAMPLE_G_TOTUMMOVE, false, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, true,
	                 AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
}

// BW1W120 007381c0 BW1M119 0154e470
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

// BW1W120 00738130 BW1M119 0154e590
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

// BW1W120 00738500 BW1M119 0154dfa0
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

// BW1W120 00738490 BW1M119 0154e1c0
GPlayer* TotemStatue::GetPlayer()
{
	if (GetTown() != NULL)
	{
		return GetTown()->GetPlayer();
	}
	return GameThing::GetPlayer();
}

// BW1W120 00737f40 BW1M119 0107a4d0
uint32_t TotemStatue::Process()
{
	int now = (int)((float)(GetTickCount() - LH3DTech::g_timer.TickCount) * LH3DTech::g_timer.SpeedUpFactor +
	                (float)LH3DTech::g_timer.ElapsedTime);
	zoomer.Update((float)(uint32_t)(now - field_0xd0));
	field_0xd0 = now;
	if (fabsf(zoomer.GetCurrentValue() - zoomer.GetDestination()) < TOTEM_STATUE_SETTLED_DISTANCE && field_0xcc != 0)
	{
		field_0xcc = 0;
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

// How far the statue rises out of the ground, in metres, when the whole worship range is filled.
static const float TOTEM_STATUE_RISE_METRES_PER_PERCENTAGE = 8.0f;

// The player's creature totem stands this far above the base of the statue.
static const float TOTEM_STATUE_CREATURE_TOTEM_HEIGHT = 2.729f;

// Worship percentages are shown to the player as a percentage of the whole range.
static const float TOTEM_STATUE_PERCENTAGE_SCALE = 100.0f;

// Opacity used while the statue is drawn as it moves.
static const uint32_t TOTEM_STATUE_MOVING_ALPHA = 0x80;
static const int      TOTEM_STATUE_ALPHA_SHIFT = 24;

namespace
{
void SetColorAlpha(Game3DObject* object, uint32_t alpha)
{
	object->color = (object->color & ~(0xffu << TOTEM_STATUE_ALPHA_SHIFT)) | (alpha << TOTEM_STATUE_ALPHA_SHIFT);
}

// The header stores the rise the objects were last placed at as raw bits.
float BaseRiseOf(const TotemStatue* statue)
{
	float rise;
	memcpy(&rise, &statue->field_0x98, sizeof(rise));
	return rise;
}

// Puts the statue and its creature totem on the landscape under pos, moved up by the given amount.
void PlaceStatueObjects(TotemStatue* statue, LHPoint& pos, float rise_change)
{
	pos.y += rise_change;
	MapCoords coords(pos);
	SetPositionOnMap(statue->Game3dObject, coords, statue->GetYAngle(), statue->GetScale());
	coords.SetAltitude(coords.Altitude() + TOTEM_STATUE_CREATURE_TOTEM_HEIGHT);
	SetPositionOnMap(statue->Object::Game3dObject, coords, statue->GetYAngle(), statue->GetScale());
}

void DrawTranslucent(Game3DObject* object)
{
	object->SetDrawWithGlobalAlpha(true);
	SetColorAlpha(object, TOTEM_STATUE_MOVING_ALPHA);
	object->AddForDrawing(NULL);
	object->SetDrawWithGlobalAlpha(false);
}
} // namespace

// BW1W120 00738960 BW1M119 01027750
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

// BW1W120 00738700 BW1M119 0154dab0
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

// BW1W120 00738800 BW1M119 0154d8f0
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

// BW1W120 00738940 BW1M119 0154d880
void TotemStatue::ResolveLoad()
{
	Object::ResolveLoad();
	SetPlayersCreature();
}
