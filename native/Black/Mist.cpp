// Native, non-matching implementations of the Mist functions that upstream has not decompiled yet.
#include <Black/Mist.h>

#include <Black/Game.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMist.h>

#define MIST_ALLOCATION_LINE      84
#define MIST_COLOUR_CHANNEL_SHIFT 8
#define MIST_ALPHA_SHIFT          24
#define MIST_DEFAULT_HEIGHT_SCALE 1.0f
#define MIST_VISIBLE_FLAG         0x1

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

// BW1W120 00606380 BW1M119 0110ee80
Mist* Mist::Create(const MapCoords& coords, float scale, uint8_t red, uint8_t blue, uint8_t green, uint8_t alpha,
                   float height_scale)
{
	unsigned long colour = alpha;
	colour = (colour << MIST_COLOUR_CHANNEL_SHIFT) + red;
	colour = (colour << MIST_COLOUR_CHANNEL_SHIFT) + green;
	colour = (colour << MIST_COLOUR_CHANNEL_SHIFT) + blue;
	return Create(coords, scale, colour, height_scale);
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
