#include "Mist.h"
#include "Game.h" /* For class GGame */

#include <stdio.h>  /* For sprintf */
#include <string.h> /* For strlen */

#include "Setup.h" /* For GSetup */
#include "MapCoords.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include "GameOSFile.h"                             /* For class GameOSFile */
#include <Lionhead/LH3DLib/development/LH3DColor.h> /* For LH3D_PACK_COLOR */
#include <Lionhead/LH3DLib/development/LH3DMist.h>  /* For class LH3DMist */

void Mist::SaveAllMists(LHOSFile& file, const MapCoords& coords)
{
	for (Mist* mist = GGame::g_game->GameLists.mist.Get(); mist != NULL;
	     mist = GGame::g_game->GameLists.mist.GetNext(mist))
	{
		mist->SaveObject(file, coords);
	}
}

void Mist::SaveObject(LHOSFile& file, const MapCoords& coords)
{
	char text[200];
	char coordText[100];

	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (&coords != NULL) ? (Pos - coords) : Pos;
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_MIST), relative.ConvertToText(coordText),
		        (double)Pos.altitude, Colour, (double)Scale, (double)HeightScale);
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
}

SCRIPT_OBJECT_TYPE Mist::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MIST;
}

bool32_t Mist::Load(GameOSFile& file)
{
	if (GameThingWithPos::Load(file))
	{
		file.ReadIt(Scale);
		file.ReadIt(Colour);
		file.ReadIt(HeightScale);
		return true;
	}
	return false;
}

bool32_t Mist::Save(GameOSFile& file)
{
	if (GameThingWithPos::Save(file))
	{
		file.WriteIt(Scale);
		file.WriteIt(Colour);
		file.WriteIt(HeightScale);
		return true;
	}
	return false;
}

#define MIST_ALLOCATION_LINE      84
#define MIST_ALPHA_SHIFT          24
#define MIST_DEFAULT_HEIGHT_SCALE 1.0f
#define MIST_VISIBLE_FLAG         0x1
#define MIST_FADING_FLAG          0x1

// BW1W120 00606270 BW1M119 0110f140
Mist::Mist(const MapCoords& coords, float scale, uint32_t colour, float height_scale)
{
	Pos = coords;
	MistObject = NULL;
	Scale = scale;
	Colour = colour;
	HeightScale = height_scale;
	GGame::g_game->GameLists.mist.AddToFirst(this);
	field_0x4c &= ~MIST_VISIBLE_FLAG;
}

// BW1W120 006063d0 BW1M119 0110ed70
Mist* Mist::Create(const MapCoords& coords, float scale, unsigned long colour, float height_scale)
{
	Mist* mist = NEW(MIST_ALLOCATION_LINE) Mist(coords, scale, colour, height_scale);
	if (mist != NULL)
	{
		mist->CallVirtualFunctionsForCreation(coords);
	}
	return mist;
}

Mist* Mist::Create(const MapCoords& coords, float scale, uint8_t red, uint8_t blue, uint8_t green, uint8_t alpha,
                   float height_scale)
{
	return Create(coords, scale, LH3D_PACK_COLOR(red, green, blue, alpha), height_scale);
}

// BW1W120 00606420 BW1M119 0110eb40
void Mist::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	if (Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	MistObject = (LH3DMist*)LH3DObject::Create(LH3DObject::MIST);
	if (MistObject.Get() == NULL)
	{
		return;
	}
	LHPoint position(GUtils::ConvertWholeDistanceToMeters(Pos.x), LH3DIsland::GetAltitude(Pos) + Pos.altitude,
	                 GUtils::ConvertWholeDistanceToMeters(Pos.z));
	MistObject->SetPosition(position, 0.0f, 1.0f);
	MistObject->Scale = Scale;
	MistObject->SetColorSpecular(Colour, 0);
	MistObject->Flags |= LH3D_MIST_FLAG_VISIBLE;
	MistObject->Alpha = Colour >> MIST_ALPHA_SHIFT;
	if (HeightScale != MIST_DEFAULT_HEIGHT_SCALE)
	{
		MistObject->Ratio = HeightScale;
		MistObject->Flags |= LH3D_MIST_FLAG_ANIMATED;
	}
}

// BW1W120 00606800 BW1M119 0110e630
void Mist::SetFade(float start_scale, float end_scale, float start_alpha, float end_alpha, float duration)
{
	FadeDuration = duration * MIST_FADE_TURNS_PER_SECOND;
	field_0x4c |= MIST_FADING_FLAG;
	Scale = start_scale;
	FadeTime = 0.0f;
	MistObject->Scale = start_scale;
	ScaleStep = (end_scale - Scale) / FadeDuration;
	MistObject->Alpha = (uint32_t)start_alpha;
	AlphaStep = (end_alpha - start_alpha) / FadeDuration;
	Alpha = start_alpha;
}

// BW1W120 00606870 BW1M119 0110e5f0
float Mist::GetFadePercentage()
{
	return FadeTime / FadeDuration;
}

// BW1W120 00606880 BW1M119 01065070
void Mist::Process()
{
	if (!(field_0x4c & MIST_FADING_FLAG))
	{
		return;
	}
	float time = FadeTime + 1.0f;
	if (time > FadeDuration)
	{
		field_0x4c &= ~MIST_FADING_FLAG;
		return;
	}
	FadeTime = time;
	Scale += ScaleStep;
	MistObject->Scale = Scale;
	Alpha += AlphaStep;
	if (Alpha < 0.0f)
	{
		Alpha = 0.0f;
	}
	if (Alpha > MIST_OPACITY_RANGE)
	{
		Alpha = MIST_OPACITY_RANGE;
	}
	MistObject->Alpha = (uint32_t)Alpha;
}

void Mist::ResolveLoad()
{
	CallVirtualFunctionsForCreation(Pos);
#ifdef VERSION_BW1WCI
	SetDiseapearFlag();
#endif
}

void Mist::ToBeDeleted(bool32_t delete_now)
{
	if (MistObject.Get() != NULL)
	{
		MistObject->Release();
		MistObject = NULL;
	}
	GGame::g_game->GameLists.mist.Remove(this);
	GameThingWithPos::ToBeDeleted(delete_now);
}

float Mist::GetDistanceFromObject(const MapCoords& coords)
{
	return GUtils::GetDistanceInMetres(Pos, coords) - Get2DRadius();
}

float Mist::Get2DRadius() const
{
	LH3DMesh* mesh = MistObject->GetMesh();
	if (mesh->BoundingBox.size.x > MistObject->GetMesh()->BoundingBox.size.z)
	{
		return MistObject->GetMesh()->BoundingBox.size.x * Scale;
	}
	return MistObject->GetMesh()->BoundingBox.size.z * Scale;
}
