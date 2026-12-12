// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Temple.h>

// BW1W120 00e05fe4
LH3DColor Temple::CitadelSpecular(0);
// BW1W120 00e05fe8
LH3DColor Temple::CitadelColour(0xffffffff);
// BW1W120 00e05ff0
LHPoint Temple::ExitCameraFocus(0.0f, 0.0f, 0.0f);
// BW1W120 00e06000
LHPoint Temple::ExitCameraPos(0.0f, 0.0f, 0.0f);
// BW1W120 00e06024
LH3DColor Temple::FadeColour;

#include <Black/Audio.h>
#include <Black/ChallengeRoom.h>
#include <Black/CreatureRoom.h>
#include <Black/CreditsRoom.h>
#include <Black/Game.h>
#include <Black/GameOptionsRoom.h>
#include <Black/Global.h>
#include <Black/LoadingScreen.h>
#include <Black/SaveGameRoom.h>
#include <Black/UniverseRoom.h>
#include <Black/WorldRoom.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <chlasm/LHSample.h>

Temple::Temple()
{
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_WORLD] = NEW(52) WorldRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREATURE] = NEW(54) CreatureRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CHALLENGE] = NEW(56) ChallengeRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_UNIVERSE] = NEW(58) UniverseRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_GAME_OPTIONS] = NEW(60) GameOptionsRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_SAVE_GAME] = NEW(62) SaveGameRoom;
	RenderLoadingFrame(true);
	rooms[TEMPLE_ROOM_CREDITS] = NEW(64) CreditsRoom;
	RenderLoadingFrame(true);
	ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	field_0x20 = 0;
	field_0x24 = 0;
	field_0x50 = 0;
}

Temple::~Temple()
{
	CloseEngine();
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		if (rooms[i] != NULL)
		{
			delete rooms[i];
		}
	}
}

void Temple::CloseEngine()
{
	if (field_0x24 == 0)
	{
		return;
	}
	field_0x24 = 0;
	LH3DTech::ChangeFov(fov);
	FadeTarget = 0.0f;
	for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
	{
		rooms[i]->CloseEngine();
	}
	TempleRoom::ScrollFont = NULL;
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_FIRE_01, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	GGlobal::Global.audio->StopPlayingSoundEffect(LH_SAMPLE_G_WATERFLOW, 0, AUDIO_SFX_BANK_TYPE_IN_GAME);
	FadeLevel = 1.0f;
	FadeTarget = 0.0f;
	FadeColour = LH3DColor(0xffffffff);
	FadeCount = 0;
}

void Temple::CalculateTooltipsInsideCitadel(BINDABLE_ACTIONS* action, unsigned long* text, KEYALIGN* align)
{
	if (ActiveRoom != NULL)
	{
		ActiveRoom->CalculateTooltipsInsideCitadel(action, text, align);
	}
}
