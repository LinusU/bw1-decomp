// Native implementation of the street and country lanterns that upstream has not decompiled yet.
#include <Black/StreetLantern.h>

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameOSFile.h>
#include <Black/MobileStaticInfo.h>
#include <Black/Setup.h>
#include <Black/SoundTag.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/EclairagePublic.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <stdio.h>
#include <string.h>

#define STREET_LANTERN_ALLOCATION_LINE 30
// Lanterns closer together than this, in metres, count as the same lantern.
#define STREET_LANTERN_MIN_SPACING 0.5f

// BW1W120 00da0a10
bool GStreetLantern::LanternsOn;

// BW1W120 007346e0 BW1M119 0153e170
GStreetLantern* GStreetLantern::Create(const MapCoords& coords, const GMobileStaticInfo* info)
{
	for (Object* existing = coords.FindType(OBJECT_TYPE_MOBILE_STATIC, NULL); existing != NULL;
	     existing = coords.FindType(OBJECT_TYPE_MOBILE_STATIC, existing))
	{
		if (GUtils::GetDistanceInMetres(coords, existing->Pos) < STREET_LANTERN_MIN_SPACING)
		{
			return NULL;
		}
	}
	GStreetLantern* lantern = NEW(STREET_LANTERN_ALLOCATION_LINE) GStreetLantern(coords, (const GObjectInfo*)info);
	if (lantern != NULL)
	{
		GGame::g_game->GameLists.StreetLanterns.AddToFirst(lantern);
		lantern->IsCountryLantern = info != &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN];
		lantern->CallVirtualFunctionsForCreation(coords);
	}
	return lantern;
}

// BW1W120 inlined BW1M119 inlined
GStreetLantern::GStreetLantern(const MapCoords& coords, const GObjectInfo* info) : Object(coords, info)
{
	SetToZero();
}

// BW1W120 00734800 BW1M119 0153e060
void GStreetLantern::SetToZero()
{
	Light = NULL;
	Sound = NULL;
}

// BW1W120 007347c0 BW1M119 0153e0a0
GStreetLantern::~GStreetLantern()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
	}
	Game3dObject = NULL;
	if (Light != NULL)
	{
		Light->Release();
	}
	Light = NULL;
}

// BW1W120 00734810 BW1M119 0153dd60
void GStreetLantern::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(LH3DObject::STATIC);
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(IsCountryLantern ? MSH_B_CAMPFIRE : MSH_O_TOWNLIGHT), NULL, NULL);
	LHPoint position(GUtils::ConvertWholeDistanceToMeters(coords.x), LH3DIsland::GetAltitude(coords) + coords.altitude,
	                 GUtils::ConvertWholeDistanceToMeters(coords.z));
	Game3dObject->LH3DObject::SetPosition(position, 0.0f, 1.0f);
	InitialiseIsFixedForMapList();
	if ((Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE) == 0 &&
	    (GameThing::Flags & (GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_PSYS_FLYING)) == 0)
	{
		InsertMapObject();
	}
	LHPoint light_position(GUtils::ConvertWholeDistanceToMeters(coords.x),
	                       LH3DIsland::GetAltitude(coords) + coords.altitude,
	                       GUtils::ConvertWholeDistanceToMeters(coords.z));
	Light = EclairagePublic::Create(&light_position, IsCountryLantern);
	if ((GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) == 0)
	{
		LHPoint sound_offset(0.0f, GetHeight(), 0.0f);
		Sound = SoundTag::Create(this, sound_offset, LH_SAMPLE_G_LANTERN_01, false, LH_SAMPLE_PLAY_TYPE_ONCE,
		                         LH_SAMPLE_LOOP_FOREVER, false, true, AUDIO_SFX_BANK_TYPE_IN_GAME, 0);
		Sound->SetActive(LanternsOn);
	}
}

// BW1W120 00734a70 BW1M119 01030370
void GStreetLantern::Draw()
{
	LH3DIsland::GetColorAndSpecularWithFog(&Game3dObject->matrix.GetPos(), &Game3dObject->color,
	                                       &Game3dObject->specular);
	Game3dObject->AddForDrawing(this);
}

// BW1W120 00734ab0 BW1M119 0153d830
void GStreetLantern::ToBeDeleted(int param_1)
{
	Sound = NULL;
	GGame::g_game->GameLists.StreetLanterns.Remove(this);
	Object::ToBeDeleted(param_1);
}

// BW1W120 007349e0 BW1M119 01090430
void GStreetLantern::SetLanternsOn(bool on)
{
	if (LanternsOn == on)
	{
		return;
	}
	LanternsOn = on;
	FOREACH_LH_LIST_HEAD(GStreetLantern, lantern, GGame::g_game->GameLists.StreetLanterns)
	{
		if (lantern->Sound != NULL)
		{
			lantern->Sound->SetActive(on);
		}
	}
}

// BW1W120 00734a30 BW1M119 0153da00
uint32_t GStreetLantern::IsALaternWithinDistance(MapCoords coords, float max_dist)
{
	FOREACH_LH_LIST_HEAD(GStreetLantern, lantern, GGame::g_game->GameLists.StreetLanterns)
	{
		if (GUtils::GetDistanceInMetres(coords, lantern->Pos) <= max_dist)
		{
			return true;
		}
	}
	return false;
}

// BW1W120 00734be0 BW1M119 0153d590
bool32_t GStreetLantern::Load(GameOSFile& file)
{
	if (Object::Load(file))
	{
		file.ReadIt(IsCountryLantern);
		file.ReadIt(LanternsOn);
		return true;
	}
	return false;
}

// BW1W120 00734c90 BW1M119 0153d460
bool32_t GStreetLantern::Save(GameOSFile& file)
{
	if (Object::Save(file))
	{
		file.WriteIt(IsCountryLantern);
		file.WriteIt(LanternsOn);
		return true;
	}
	return false;
}

// BW1W120 00734b10 BW1M119 0153d6c0
uint32_t GStreetLantern::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char     text[200];
	char     coord_text[200];
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		uint32_t  type_index = (uint32_t)((const GMobileStaticInfo*)info - GMobileStaticInfo::Infos);
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_STREET_LANTERN),
		        relative.ConvertToText(coord_text), type_index);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}
