// Native implementation of the town totem statue that upstream has not decompiled yet.
#include <Black/TotemStatue.h>

#include <Black/Audio.h>
#include <Black/Game3DObject.h>
#include <Black/Global.h>
#include <Black/Landscape.h>
#include <Black/Player.h>
#include <Black/SoundTag.h>
#include <Black/TotemStatueInfo.h>
#include <Black/Town.h>
#include <Black/TownCentre.h>
#include <Black/Utils.h>
#include <Black/WorshipSite.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHTimer.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include <windows.h> /* For GetTickCount */

#include <float.h>
#include <math.h>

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
