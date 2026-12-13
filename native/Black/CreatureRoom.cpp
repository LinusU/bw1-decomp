// Native implementation of the creature room that upstream has not recovered: the scene it builds and tears down, the
// belts and medals, the four scrolls and the screen shot.
#include <Black/CreatureRoom.h>

#include <Black/Audio.h>
#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/SpellSeedGraphic.h>
#include <Black/Temple.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSmoke.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/ScriptedScreenShot.h>
#include <Lionhead/LHAudio/ver7.0/LH_AudioSystem.h>
#include <chlasm/LHSample.h>

#include <Black/Creature3D.h>

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

#define CREATURE_ROOM_SCROLL_TEXT_LENGTH 0x2000

// The four scrolls of the room, each with the texture its text is drawn on. They are in the order the room creates
// them in.
enum CREATURE_ROOM_SCROLL_VIEW
{
	CREATURE_ROOM_SCROLL_VIEW_CREATURE = 0,
	CREATURE_ROOM_SCROLL_VIEW_FIGHT = 1,
	CREATURE_ROOM_SCROLL_VIEW_LIKES = 2,
	CREATURE_ROOM_SCROLL_VIEW_MAGIC = 3,
	CREATURE_ROOM_SCROLL_VIEW_COUNT = 4,
};

struct CreatureRoomScrollView
{
	LH3DTexture*  Texture;
	LH3DMaterial* Material;
	SubmeshName*  SubMesh;
	long          Offset;
	bool32_t      SoundPlayed;
	unsigned long NumLines;
	wchar_t       Text[CREATURE_ROOM_SCROLL_TEXT_LENGTH];
};

// BW1W120 00dd0d14 to 00ddf4a8 and 00de0fa4 to 00de0fe4
static CreatureRoomScrollView ScrollViews[CREATURE_ROOM_SCROLL_VIEW_COUNT];

void CreatureRoom::CloseEngine()
{
	if (!EngineInitialised)
	{
		return;
	}
	TempleRoom::CloseEngine();
	GAudio* audio = GGlobal::Global.audio;
	audio->AudioSystem->LHSampleStop(audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 0,
	                                 LH_SAMPLE_G_FIRECREATURECAVE_01);
	audio->AudioSystem->LHSampleStop(audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME], 0,
	                                 LH_SAMPLE_G_WATERCREATURECAVE_01);
	if (C3D != NULL)
	{
		delete C3D;
		C3D = NULL;
	}
	WaterMesh->Release();
	WaterObject->Release();
	FlameSprite->Release();
	FlameMaterial->texture = NULL;
	for (int i = 0; i < CREATURE_ROOM_NUM_SPELL_SEEDS; i++)
	{
		if (SpellSeeds[i] != NULL)
		{
			SpellSeeds[i]->ToBeDeleted(false);
		}
		SpellSeeds[i] = NULL;
	}
	for (int i = 0; i < CREATURE_ROOM_NUM_ICON_MESHES; i++)
	{
		if (IconMeshes[i] != NULL)
		{
			IconMeshes[i]->Release();
		}
		IconMeshes[i] = NULL;
	}
	for (int i = 0; i < CREATURE_ROOM_NUM_OBJECTS; i++)
	{
		if (Objects[i] != NULL)
		{
			Objects[i]->SetMesh(NULL, NULL, NULL);
			Objects[i]->Release();
			Objects[i] = NULL;
		}
	}
	for (int i = 0; i < CREATURE_ROOM_NUM_SMOKES; i++)
	{
		Smokes[i]->Release();
	}
	for (int i = 0; i < CREATURE_ROOM_NUM_FIRE_SMOKES; i++)
	{
		FireSmokes[i]->Release();
	}
	for (int i = 0; i < CREATURE_ROOM_NUM_MISTS; i++)
	{
		Mists[i]->Release();
	}
	for (int i = 0; i < CREATURE_ROOM_SCROLL_VIEW_COUNT; i++)
	{
		ScrollViews[i].Texture->Release();
		ScrollViews[i].Material->texture = NULL;
	}
}

void CreatureRoom::Clear()
{
	ScrollToolTipSet = false;
	SelectedScroll = CREATURE_ROOM_SCROLL_NONE;
	ScrollZoomedIn = false;
}

void CreatureRoom::Update()
{
	TempleRoom::Update();
	if (Temple::LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		Temple::LeaveCitadel = false;
		return;
	}
	UpdateBeltsAndMedals();
}

void CreatureRoom::UpdateMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	TempleRoom::UpdateMouse(coord, message);
}

void CreatureRoom::UpdateKeyboard(LH_KEY key, uint16_t modifiers)
{
	TempleRoom::UpdateKeyboard(key, modifiers);
}

// Saving the screen shot as a JPEG is not native yet, so only the case of no screen shot waiting is.
// BW1W120 007899f0 BW1M119 01093ca0
void CreatureRoom::ProcessScreenShot()
{
	if (ScriptedScreenShot::g_b_fullscreen_ready == true)
	{
		bw1_trap_missing_function("CreatureRoom::ProcessScreenShot saving a JPEG [BW1W120 007899f0]");
	}
}
