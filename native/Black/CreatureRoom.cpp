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

#include <stdio.h>
#include <windows.h>

#include <Black/Creature.h>
#include <Black/Creature3D.h>
#include <Black/HelpText.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DBoundingBox.h>
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include <Lionhead/LHLib/ver5.0/LHJpeg.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Black/CitadelPeople.h>
#include <Black/CreatureCitadel.h>
#include <Black/CreatureRoomCamera.h>
#include <Black/GJUtils.h>
#include <Black/Rand.h>
#include <Lionhead/LH3DLib/development/LH3DLevelOfDetail.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <chlasm/CreatureSpec.h>
#include <Black/CreatureRoomScreenShots.h>
#include <Black/WorldRoom.h>
#include <Black/InnerCamera.h>
#include <Black/CreatureAttitudeToCreature.h>
#include <Black/CreatureMental.h>
#include <Black/CreaturePhysical.h>
#include <Black/Landscape.h>
#include <Black/MapCoords.h>
#include <Black/Player.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>
#include <chlasm/HelpTextEnums.h>
#include <Black/MagicEffectInfo.h>
#include <Black/MagicInfo.h>

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

#define CREATURE_ROOM_SCROLL_TEXT_LENGTH 0x2000

#define CREATURE_ROOM_SCROLL_CAMERA_PITCH      -30.0f
#define CREATURE_ROOM_NUM_SCROLL_SQUEAKS       (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)
#define CREATURE_ROOM_CREATURE_SCROLL_SCRIPT   (char*)"CitadelCreatureRoomAttributesScroll"
#define CREATURE_ROOM_FIGHT_SCROLL_SCRIPT      (char*)"CitadelCreatureRoomActionsLearntScroll"
#define CREATURE_ROOM_LIKES_SCROLL_SCRIPT      (char*)"CitadelCreatureRoomLikesScroll"
#define CREATURE_ROOM_MAGIC_SCROLL_SCRIPT      (char*)"CitadelCreatureRoomMagicScroll"
#define CREATURE_ROOM_SCREEN_SHOT_WIDTH        400
#define CREATURE_ROOM_SCREEN_SHOT_HEIGHT       300
#define CREATURE_ROOM_SCREEN_SHOT_SIZE         0x57e40
#define CREATURE_ROOM_SCREEN_SHOT_PATH_FORMAT  "%s\\creatureshot_%i.jpg"
#define CREATURE_ROOM_SCREEN_SHOT_PATH_LENGTH  0x104
#define CREATURE_ROOM_CREATURE_MESH_LOW_DETAIL "data\\citadel\\engine\\creaturelo.l3d"
#define CREATURE_ROOM_CREATURE_MESH            "data\\citadel\\engine\\creature.l3d"
#define CREATURE_ROOM_WATER_MESH_LOW_DETAIL    "data\\citadel\\engine\\creaturewaterlo.l3d"
#define CREATURE_ROOM_WATER_MESH               "data\\citadel\\engine\\creaturewater.l3d"
#define CREATURE_ROOM_LIGHTS_PATH              "data\\citadel\\engine\\creature.glw"
#define CREATURE_ROOM_CAMERA_PATH              "data\\citadel\\engine\\creature.cam"
#define CREATURE_ROOM_FLAME_TEXTURE_PATH       ".\\data\\textures\\S_Fire.raw"
#define CREATURE_ROOM_SCROLL_TEXTURE_PATH      "Data\\Textures\\ChallengeScroll.raw"
#define CREATURE_ROOM_SCROLL_TEXTURE_FLAGS     (LH3D_TEXTURE_TYPE_SYSTEM_MEMORY | LH3D_TEXTURE_FLAGS_ALPHA)
#define CREATURE_ROOM_POSITION_X               120.0f
#define CREATURE_ROOM_POSITION_Z               -120.0f
#define CREATURE_ROOM_RADIUS                   45.0f
#define CREATURE_ROOM_NUM_FLAMES               4
#define CREATURE_ROOM_FLAME_COLOUR             0x80ff8040
#define CREATURE_ROOM_FLAME_FRAMES_PER_ROW     8
#define CREATURE_ROOM_FLAME_MIN_SIZE           0.8f
#define CREATURE_ROOM_FLAME_MAX_SIZE           1.2f
#define CREATURE_ROOM_FLAME_SIZE_STEP          0.5f
#define CREATURE_ROOM_FLAME_BASE_SIZE          2.0f
#define CREATURE_ROOM_FLAME_MAX_LIFT           2.0f
#define CREATURE_ROOM_ASLEEP_CHANCES           2
#define CREATURE_ROOM_LARGE_CREATURE_SIZE      1.25f
#define CREATURE_ROOM_SLEEP_SIZE_RANGE         2.0f
#define CREATURE_ROOM_SIZE_TO_CAMERA_SCALE     15.0f
#define CREATURE_ROOM_MIN_CAMERA_SCALE         1.0f
#define CREATURE_ROOM_MAX_CAMERA_SCALE         20.0f
#define CREATURE_ROOM_CAMERA_FOCUS_HEIGHT      0.5f
#define CREATURE_ROOM_CAMERA_DISTANCE          -1.5f
#define CREATURE_ROOM_CAMERA_HEIGHT            0.75f
#define CREATURE_ROOM_SMOKE_COLOUR_STEPS       16
#define CREATURE_ROOM_SMOKE_COLOUR_RANGE       255
#define CREATURE_ROOM_SMOKE_X                  123.0f
#define CREATURE_ROOM_SMOKE_Y                  25.0f
#define CREATURE_ROOM_SMOKE_Y_SPREAD           18.0f
#define CREATURE_ROOM_SMOKE_Z                  115.0f
#define CREATURE_ROOM_SMOKE_PUFF_GROWTH        4.0f
#define CREATURE_ROOM_FIRE_SMOKE_COLOUR        0x404040
#define CREATURE_ROOM_FIRE_SMOKE_LIFT          2.0f
#define CREATURE_ROOM_FIRE_SMOKE_PUFF_GROWTH   2.0f
#define CREATURE_ROOM_MIST_COLOUR              0x204080c0
#define CREATURE_ROOM_MIST_X                   160.0f
#define CREATURE_ROOM_MIST_Y                   -45.0f
#define CREATURE_ROOM_MIST_Y_SPREAD            8.0f
#define CREATURE_ROOM_MIST_Z                   30.0f
#define CREATURE_ROOM_MIST_SCALE_FIRST         10
#define CREATURE_ROOM_OBJECT_DEFAULT_COLOUR    0xff808080
#define CREATURE_ROOM_HALF_SMOKE               0.5f
#define CREATURE_ROOM_NUM_NAME_SCROLLS         4
#define CREATURE_ROOM_WATER_SAMPLE_X           160.0f
#define CREATURE_ROOM_WATER_SAMPLE_Y           -45.0f
#define CREATURE_ROOM_WATER_SAMPLE_Z           -30.0f
#define CREATURE_ROOM_NAME_SCROLL_FADE         0x3fc
#define CREATURE_ROOM_NAME_SCROLL_NO_HIGHLIGHT (-1)
#define CREATURE_ROOM_NAME_SCROLL_TEXT_SIZE    1.3f
#define CREATURE_ROOM_NAME_SCROLL_WIDTH        1.0f
#define CREATURE_ROOM_YAWN_CHANCES             1000
#define CREATURE_ROOM_YAWN_ROLL                23
#define CREATURE_ROOM_MAX_FRAME_TIME           200
#define CREATURE_ROOM_CREATURE_COLOUR          0xffe0e0e0
#define CREATURE_ROOM_FLAME_FRAMES             0x20
#define CREATURE_ROOM_FLAME_FRAME_SHIFT        5
#define CREATURE_ROOM_FLAME_FRAME_STAGGER      8
#define CREATURE_ROOM_PERCENT_FORMAT           L"%i%%"
#define CREATURE_ROOM_PERCENT_TEXT_LENGTH      16
#define CREATURE_ROOM_FULL_PERCENT             100.0f
#define CREATURE_ROOM_FIRST_ACTION             1
#define CREATURE_ROOM_LAST_ACTION              5
#define CREATURE_ROOM_NO_DESIRE                NUM_CREATURE_DESIRES
#define CREATURE_ROOM_ICON_TEXTURE_PATH        ".\\data\\Textures\\icons.raw"
#define CREATURE_ROOM_ICON_PATH_FORMAT         "data\\citadel\\icons\\%s"
#define CREATURE_ROOM_ICON_TEXTURE_FLAGS       (LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA)
#define CREATURE_ROOM_ICON_TEXTURE_ID          0xffffffff
#define CREATURE_ROOM_BELT_FIRST_OBJECT        16
#define CREATURE_ROOM_BELT_COUNT               14
#define CREATURE_ROOM_BELT_COLOURS             7
#define CREATURE_ROOM_BELT_STRIPES             4
#define CREATURE_ROOM_BELT_STEPS               5
#define CREATURE_ROOM_BELT_SCALE               34.0
#define CREATURE_ROOM_BELT_UNKNOWN_LEVEL       24
#define CREATURE_ROOM_BELT_COLOUR              0xffa0a0a0
#define CREATURE_ROOM_MEDAL_FIRST_OBJECT       6
#define CREATURE_ROOM_MEDAL_COUNT              5
#define CREATURE_ROOM_MEDAL_FIRST_ICON         27
#define CREATURE_ROOM_MEDAL_LEVELS             25
#define CREATURE_ROOM_MEDAL_PERCENT_SCALE      0.01f
#define CREATURE_ROOM_MEDAL_WOOD_LEVELS        5
#define CREATURE_ROOM_MEDAL_COLOUR             0xff808080
#define CREATURE_ROOM_SPIN_OBJECT_LIFT         1.5f
#define CREATURE_ROOM_SPIN_OBJECT_COLOUR       0xffa0a0a0
#define CREATURE_ROOM_SEED_FIRST_EXTRA_POS     7
#define CREATURE_ROOM_SEED_EXTRA_POS_STEP      2
#define CREATURE_ROOM_SEED_SIZE                1.0f
#define CREATURE_ROOM_NO_SPELL_SEED            (-1)
#define CREATURE_ROOM_NO_POWER_UP              (-1)

// BW1W120 00c26f38
static const char* IconNames[CREATURE_ROOM_NUM_ICON_MESHES] = {
	"I_BELT_WHITE_01.l3d",  "I_BELT_WHITE_02.l3d",  "I_BELT_WHITE_03.l3d",  "I_BELT_WHITE_04.l3d",
	"I_BELT_YELLOW_01.l3d", "I_BELT_YELLOW_02.l3d", "I_BELT_YELLOW_03.l3d", "I_BELT_YELLOW_04.l3d",
	"I_BELT_BLUE_01.l3d",   "I_BELT_BLUE_02.l3d",   "I_BELT_BLUE_03.l3d",   "I_BELT_BLUE_04.l3d",
	"I_BELT_GREEN_01.l3d",  "I_BELT_GREEN_02.l3d",  "I_BELT_GREEN_03.l3d",  "I_BELT_GREEN_04.l3d",
	"I_BELT_RED_01.l3d",    "I_BELT_RED_02.l3d",    "I_BELT_RED_03.l3d",    "I_BELT_RED_04.l3d",
	"I_BELT_PURPLE_01.l3d", "I_BELT_PURPLE_02.l3d", "I_BELT_PURPLE_03.l3d", "I_BELT_PURPLE_04.l3d",
	"I_BELT_BLACK_01.l3d",  "I_BELT_BLACK_02.l3d",  "I_BELT_BLACK_03.l3d",  "I_BELT_BLACK_04.l3d",
	"I_MEDAL_WOOD01.l3d",   "I_MEDAL_WOOD02.l3d",   "I_MEDAL_WOOD03.l3d",   "I_MEDAL_WOOD04.l3d",
	"I_MEDAL_WOOD05.l3d",   "I_MEDAL_BRONZE01.l3d", "I_MEDAL_BRONZE02.l3d", "I_MEDAL_BRONZE03.l3d",
	"I_MEDAL_BRONZE04.l3d", "I_MEDAL_BRONZE05.l3d", "I_MEDAL_SILVER01.l3d", "I_MEDAL_SILVER02.l3d",
	"I_MEDAL_SILVER03.l3d", "I_MEDAL_SILVER04.l3d", "I_MEDAL_SILVER05.l3d", "I_MEDAL_GOLD01.l3d",
	"I_MEDAL_GOLD02.l3d",   "I_MEDAL_GOLD03.l3d",   "I_MEDAL_GOLD04.l3d",   "I_MEDAL_GOLD05.l3d",
	"I_MEDAL_GEM01.l3d",    "I_MEDAL_GEM02.l3d",    "I_MEDAL_GEM03.l3d",    "I_MEDAL_GEM04.l3d",
	"I_MEDAL_GEM05.l3d",
};

// BW1W120 00de0f88
static LH3DTexture* IconTexture;
// BW1W120 00de0d28 and 00de0d38: the spell seeds on the plinths, from the most learnt spell down, and how much of
// each is learnt.
static int   SpellSeedTypes[CREATURE_ROOM_NUM_SPELL_SEEDS];
static float SpellSeedProgress[CREATURE_ROOM_NUM_SPELL_SEEDS];
// BW1W120 00de0fe8
static float MagicLearnt;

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

// BW1W120 00de0fc4
static uint8_t* ScreenShotBuffer;
// BW1W120 00dd0c10
static char ScreenShotPath[CREATURE_ROOM_SCREEN_SHOT_PATH_LENGTH];

// Writes the screen shot that has been taken as the JPEG a creature's portrait is shown from.
// BW1W120 007899f0 BW1M119 01093ca0
void CreatureRoom::ProcessScreenShot()
{
	if (ScriptedScreenShot::g_b_fullscreen_ready == true)
	{
		LHJpeg jpeg;
		jpeg.SetFilename(ScreenShotPath);
		jpeg.SetImageHeader(CREATURE_ROOM_SCREEN_SHOT_WIDTH, CREATURE_ROOM_SCREEN_SHOT_HEIGHT);
		jpeg.SetSourceBuffer((char*)ScreenShotBuffer);
		jpeg.Compress();
		delete[] ScreenShotBuffer;
		ScreenShotBuffer = NULL;
		ScriptedScreenShot::g_b_fullscreen_ready = false;
	}
}

void CreatureRoom::TakeScreenShot(uint8_t index, wchar_t* name)
{
	ScreenShotBuffer = NEW(1837) uint8_t[CREATURE_ROOM_SCREEN_SHOT_SIZE];
	ScriptedScreenShot::Shot shot;
	shot.FullScreen = ScreenShotBuffer;
	char userPath[CREATURE_ROOM_SCREEN_SHOT_PATH_LENGTH];
	GGame::g_game->path_creator.GetCurrentUserPath(userPath);
	sprintf(ScreenShotPath, CREATURE_ROOM_SCREEN_SHOT_PATH_FORMAT, userPath, index);
	ScriptedScreenShot::Request(&shot, true, NULL, NULL);
	wcscpy(CreatureRoomScreenShots::Names[index], name);
}

bool32_t CreatureRoom::IsAvailable()
{
	if (GGame::g_game->IsMultiplayerGame() || GGame::g_game->SkirmishGame)
	{
		if (GGame::g_game->MyPlayer()->GetCreature() != NULL)
		{
			return true;
		}
	}
	return GGame::g_game->MyPlayer()->GetCreature() != NULL && WorldRoom::RoomsAvailable;
}

LH3DMesh* CreatureRoom::GetIconMesh(int index)
{
	if (IconTexture == NULL)
	{
		IconTexture = LH3DTexture::Create((void*)CREATURE_ROOM_ICON_TEXTURE_PATH, CREATURE_ROOM_ICON_TEXTURE_FLAGS,
		                                  CREATURE_ROOM_ICON_TEXTURE_ID, NULL);
	}
	if (index < 0 || index >= CREATURE_ROOM_NUM_ICON_MESHES)
	{
		return NULL;
	}
	if (IconMeshes[index] == NULL)
	{
		char path[MAX_PATH];
		sprintf(path, CREATURE_ROOM_ICON_PATH_FORMAT, IconNames[index]);
		IconMeshes[index] = LH3DMesh::CreateFromHD(path, true);
		if (IconMeshes[index] != NULL)
		{
			IconMeshes[index]->SetAllTextures(IconTexture);
		}
	}
	return IconMeshes[index];
}

// BW1W120 00787420 BW1M119 01289ad0
void CreatureRoom::UpdateBeltsAndMedals()
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	for (int belt = 0; belt < CREATURE_ROOM_BELT_COUNT; belt++)
	{
		int  group = belt / CREATURE_ROOM_BELT_COLOURS;
		int  colour = belt % CREATURE_ROOM_BELT_COLOURS;
		long level;
		switch (group)
		{
		case 0:
			level = (long)(((creature->mind->learning.field_0x1522c + 1.0f) * 0.5f) * CREATURE_ROOM_BELT_SCALE);
			break;
		case 1:
			level = (long)((1.0 - (creature->mind->learning.field_0x1522c + 1.0f) * 0.5f) * CREATURE_ROOM_BELT_SCALE);
			break;
		case 3:
			level = (long)(creature->physical->strength * CREATURE_ROOM_BELT_SCALE);
			break;
		default:
			level = CREATURE_ROOM_BELT_UNKNOWN_LEVEL;
			break;
		}
		level -= colour * CREATURE_ROOM_BELT_STEPS;
		LH3DObject*& object = Objects[CREATURE_ROOM_BELT_FIRST_OBJECT + belt];
		if (level > 0)
		{
			if (level >= CREATURE_ROOM_BELT_STRIPES)
			{
				level = CREATURE_ROOM_BELT_STRIPES;
			}
			object->SetMesh(GetIconMesh(level + colour * CREATURE_ROOM_BELT_STRIPES - 1), NULL, NULL);
		}
		else
		{
			object->SetMesh(NULL, NULL, NULL);
		}
		Colours[CREATURE_ROOM_BELT_FIRST_OBJECT + belt] = CREATURE_ROOM_BELT_COLOUR;
	}

	for (int medal = 0; medal < CREATURE_ROOM_MEDAL_COUNT; medal++)
	{
		int         objectIndex = CREATURE_ROOM_MEDAL_FIRST_OBJECT + medal * 2;
		LH3DObject* object = Objects[objectIndex];
		float       learnt = medal == 0 ? MagicLearnt : SpellSeedProgress[medal - 1];
		long        level = (long)(learnt * CREATURE_ROOM_MEDAL_PERCENT_SCALE * CREATURE_ROOM_MEDAL_LEVELS);
		if (level > 0)
		{
			if (level >= CREATURE_ROOM_MEDAL_LEVELS)
			{
				level = CREATURE_ROOM_MEDAL_LEVELS;
			}
			object->SetMesh(GetIconMesh(level + CREATURE_ROOM_MEDAL_FIRST_ICON), NULL, NULL);
			EnvMaps[objectIndex] = level > CREATURE_ROOM_MEDAL_WOOD_LEVELS ? LH3DObject::ENV_MAP_TYPE_DEFAULT
			                                                               : LH3DObject::ENV_MAP_TYPE_NONE;
		}
		else
		{
			object->SetMesh(NULL, NULL, NULL);
		}
		Colours[objectIndex] = CREATURE_ROOM_MEDAL_COLOUR;
	}

	for (int spin = CREATURE_ROOM_FIRST_SPIN_OBJECT; spin <= CREATURE_ROOM_LAST_SPIN_OBJECT; spin++)
	{
		Objects[spin]->SetMesh(NULL, NULL, NULL);
		inner_room->Object->GetExtraPos(spin, &Objects[spin]->matrix);
		Objects[spin]->matrix.NormaliseMatrixOnly();
		Objects[spin]->matrix.RotateX(-HALF_PI_F);
		Objects[spin]->matrix.GetPos().y += CREATURE_ROOM_SPIN_OBJECT_LIFT;
		Colours[spin] = CREATURE_ROOM_SPIN_OBJECT_COLOUR;
	}

	for (int seed = 0; seed < CREATURE_ROOM_NUM_SPELL_SEEDS; seed++)
	{
		LHPoint position;
		inner_room->Object->GetExtraPos(CREATURE_ROOM_SEED_FIRST_EXTRA_POS + seed * CREATURE_ROOM_SEED_EXTRA_POS_STEP,
		                                &position);
		MapCoords coords;
		GLandscape::ConvertLHPointToMapCoord(position, coords);
		if (SpellSeeds[seed] == NULL && SpellSeedTypes[seed] != CREATURE_ROOM_NO_SPELL_SEED)
		{
			SpellSeeds[seed] = SpellSeedGraphic::Create(coords, static_cast<SPELL_SEED_TYPE>(SpellSeedTypes[seed]),
			                                            GGame::g_game->MyPlayer(), CREATURE_ROOM_SEED_SIZE,
			                                            static_cast<POWER_UP_TYPE>(CREATURE_ROOM_NO_POWER_UP));
			SpellSeeds[seed]->SetAutoUpdate(false);
		}
	}
}

static void FormatScrollView(CreatureRoomScrollView& view, bool32_t use_scroll_submesh)
{
	view.NumLines = TempleRoom::FormatTextureForScroll(view.Texture, TempleRoom::ScrollFont, view.Text, view.Offset,
	                                                   use_scroll_submesh ? view.SubMesh : NULL);
	LH3DTexture* texture = view.Material->texture;
	uint32_t     textureType = texture->GetType();
	if (textureType == LH3D_TEXTURE_TYPE_NAMED || textureType == LH3D_TEXTURE_TYPE_SYSTEM_MEMORY)
	{
		texture->ReloadPending = true;
	}
}

void CreatureRoom::MakeCreatureScrollText(int param_1)
{
	CreatureRoomScrollView& view = ScrollViews[CREATURE_ROOM_SCROLL_VIEW_CREATURE];
	ClearText(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_TITLE, 0);
	AddNewLine(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NAME, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_AGE, 0);
	AddNewLine(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_HEALTH, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_ALIGNMENT, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_ENERGY, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_STRENGTH, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_FATNESS, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_EXHAUSTION, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_DEHYDRATION, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_WARMTH, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_ILLNESS, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_SPELLS_RECEIVED, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_AMOUNTOFPOO, 0);
	AddNewLine(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPEOPLEKILLED, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFANIMALSKILLED, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFCREATURESKILLED, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESFOUGHT, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFBATTLESWON, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFPOOS, 0);
	AddText(view.Text, HELP_TEXT_ROOM_CREATURE_SCROLL_NUMBEROFMUSHROOMSEATEN, 0);
	EndText(view.Text);
	FormatScrollView(view, param_1);
}

void CreatureRoom::MakeActionsLearntScrollText(int param_1)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL)
	{
		return;
	}
	CreatureRoomScrollView& view = ScrollViews[CREATURE_ROOM_SCROLL_VIEW_FIGHT];
	ClearText(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_ACTIONS_LEARNT_SCROLL_TITLE, 0);
	AddNewLine(view.Text);
	for (unsigned long action = CREATURE_ROOM_FIRST_ACTION; action <= CREATURE_ROOM_LAST_ACTION; action++)
	{
		bool32_t known = creature->mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_NORMAL, action);
		AddText(view.Text,
		        known ? HELP_TEXT_CREATURE_LESSON_LEARN_NORMAL_ACTION_01 + action
		              : HELP_TEXT_CREATURE_LESSON_HASNT_LEARN_NORMAL_ACTION_01 + action,
		        0);
		AddNewLine(view.Text);
	}
	EndText(view.Text);
	FormatScrollView(view, param_1);
}

void CreatureRoom::MakePersonalityScrollText(int param_1)
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL)
	{
		return;
	}
	CreatureRoomScrollView& view = ScrollViews[CREATURE_ROOM_SCROLL_VIEW_LIKES];
	CreatureMental*         mind = creature->mind;
	ClearText(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_LIKES_SCROLL_TITLE, 0);
	AddNewLine(view.Text);
	if (mind->desires.IsActivated(CREATURE_DESIRE_HUNGER))
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_GREEDY, 0);
	}
	if (mind->desires.IsActivated(CREATURE_DESIRE_TIREDNESS))
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_LETHARGIC, 0);
	}
	float compassion = mind->desires.Levels[CREATURE_DESIRE_COMPASSION];
	float anger = mind->desires.Levels[CREATURE_DESIRE_ANGER];
	if (mind->desires.IsActivated(CREATURE_DESIRE_ANGER) && compassion < anger)
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_ANGRY, 0);
	}
	if (mind->desires.IsActivated(CREATURE_DESIRE_COMPASSION) && anger < compassion)
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_COMPASSIONATE, 0);
	}
	if (mind->desires.IsActivated(CREATURE_DESIRE_FEAR))
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_TERRIFIED, 0);
	}
	if (mind->desires.IsActivated(CREATURE_DESIRE_TO_PLAY))
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_PLAYFUL, 0);
	}
	AddNewLine(view.Text);
	if (creature->physical->NumGameTicksAlive != 0 &&
	    (double)mind->AttitudeToPlayer.TicksSinceInteraction / creature->physical->NumGameTicksAlive > 0.0)
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_PLAYER, 0);
	}
	AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_HOW_MUCH_ATTENTION_PLAYER_HAS_GIVEN_ME, 0);
	if (mind->AttitudeToPlayer.PerceivedPlayerDesires.GetDominantDesire(creature) < CREATURE_ROOM_NO_DESIRE)
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_PERCEIVED_PLAYER_DESIRE, 0);
	}
	AddNewLine(view.Text);
	unsigned long index = 0;
	for (LHLinkedNode<CreatureAttitudeToCreature*>* node = mind->AttitudesToCreatures.GetStart(); node != NULL;
	     node = node->next.Get())
	{
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_START, index);
		AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_END, index);
		if (node->payload->HowMuchAttentionPaidToMe > 0.0f)
		{
			AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_ATTITUDE_TO_CREATURE_HOW_WELL_I_KNOW_HIM, index);
		}
		index++;
	}
	AddNewLine(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CREATURES, 0);
	AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_CITADELS, 0);
	AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FLOCKS, 0);
	AddText(view.Text, HELP_TEXT_ROOM_PERSONALITY_BELIEFS_ABOUT_FORESTS, 0);
	FormatScrollView(view, param_1);
}

void CreatureRoom::MakeMagicScrollText(int param_1)
{
	CreatureRoomScrollView& view = ScrollViews[CREATURE_ROOM_SCROLL_VIEW_MAGIC];
	MagicLearnt = 0.0f;
	ClearText(view.Text);
	AddText(view.Text, HELP_TEXT_ROOM_MAGIC_SCROLL_TITLE, 0);
	AddNewLine(view.Text);
	for (int seed = 0; seed < CREATURE_ROOM_NUM_SPELL_SEEDS; seed++)
	{
		SpellSeedTypes[seed] = CREATURE_ROOM_NO_SPELL_SEED;
		SpellSeedProgress[seed] = 0.0f;
	}
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature != NULL)
	{
		for (unsigned long type = 1; type < MAGIC_TYPE_LAST; type++)
		{
			if (!creature->mind->ActionsKnownAbout.KnowsAction(CREATURE_ACTION_LEARNING_TYPE_MAGIC, type))
			{
				continue;
			}
			float ratio = (float)creature->mind->learning.NumTimesMagicActionSeen[type] /
			              creature->NumTimesMagicActionMustBeSeenBeforeItIsLearnt(type);
			if (ratio > 1.0f)
			{
				ratio = 1.0f;
			}
			float   percent = ratio * CREATURE_ROOM_FULL_PERCENT;
			wchar_t percentText[CREATURE_ROOM_PERCENT_TEXT_LENGTH];
			UNICODE_sprintf(percentText, CREATURE_ROOM_PERCENT_FORMAT, (int)percent);
			unsigned long learntHelpText = GMagicEffectInfo::Infos[type].LearntHelpText;
			if (learntHelpText == 0)
			{
				continue;
			}
			AddText(view.Text, learntHelpText, 0);
			AddRawText(view.Text, percentText);
			AddNewLine(view.Text);
			MagicLearnt += percent;
			if (percent > SpellSeedProgress[CREATURE_ROOM_NUM_SPELL_SEEDS - 1])
			{
				SpellSeedProgress[CREATURE_ROOM_NUM_SPELL_SEEDS - 1] = percent;
				SpellSeedTypes[CREATURE_ROOM_NUM_SPELL_SEEDS - 1] = GMagicInfo::Infos[type]->SpellSeedType;
				for (int rank = CREATURE_ROOM_NUM_SPELL_SEEDS - 1; rank > 0; rank--)
				{
					if (SpellSeedProgress[rank] > SpellSeedProgress[rank - 1])
					{
						float progress = SpellSeedProgress[rank];
						int   seedType = SpellSeedTypes[rank];
						SpellSeedProgress[rank] = SpellSeedProgress[rank - 1];
						SpellSeedTypes[rank] = SpellSeedTypes[rank - 1];
						SpellSeedProgress[rank - 1] = progress;
						SpellSeedTypes[rank - 1] = seedType;
					}
				}
			}
		}
	}
	EndText(view.Text);
	FormatScrollView(view, param_1);
	MagicLearnt /= MAGIC_TYPE_LAST;
}

static bool32_t SelectScroll(CallbackData& data, CREATURE_ROOM_SCROLL scroll, char* script)
{
	GGame::g_game->temple->SetCameraToLookAtSubMesh(data.SubMesh, CREATURE_ROOM_SCROLL_CAMERA_PITCH, 0.0f, 0.0f);
	CreatureRoom::SelectedScroll = scroll;
	if (!GGame::g_game->temple->HelpSuppressed)
	{
		Temple::StartTempleScript(script);
	}
	return true;
}

static void SetScrollToolTip(bool32_t highlighted, bool32_t zoomed, bool32_t selected)
{
	if (highlighted)
	{
		if (zoomed && selected)
		{
			TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
			TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_SCROLL;
			TempleRoom::ToolTipAlign = static_cast<KEYALIGN>(KEYALIGN_ARROW_UP | KEYALIGN_ARROW_DOWN);
			CreatureRoom::ScrollToolTipSet = true;
		}
	}
	else if (zoomed && !CreatureRoom::ScrollToolTipSet)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = HELP_TEXT_TOOLTIP_ZOOM_OUT;
	}
}

static void PlayScrollSound(long previous_offset, CreatureRoomScrollView& view)
{
	if (view.Offset == previous_offset)
	{
		view.SoundPlayed = false;
		return;
	}
	if (view.SoundPlayed)
	{
		return;
	}
	GGlobal::Global.audio->PlaySoundEffect(
		NULL, LH_SAMPLE_G_SCROLLSQUEAK_01 + GetTickCount() % CREATURE_ROOM_NUM_SCROLL_SQUEAKS, LH_SAMPLE_PLAY_TYPE_ONCE,
		0, false, false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	view.SoundPlayed = true;
}

static bool32_t GetScroll(CallbackData& data, CreatureRoomScrollView& view, CREATURE_ROOM_SCROLL scroll,
                          unsigned long tool_tip_text, void (*make_text)(int))
{
	data.Visible = true;
	data.V0 = 0.0f;
	data.U0 = 0.0f;
	data.U1 = data.V1 = 1.0f;
	InnerCamera* camera = GGame::g_game->temple->ActiveRoom->camera;
	if (data.ScrollAmount != 0)
	{
		long previousOffset = view.Offset;
		view.Offset -= data.ScrollAmount;
		view.Offset = TempleRoom::FindProperTextOffset(view.NumLines, view.Offset);
		if (!CreatureRoom::ScrollZoomedIn)
		{
			make_text(false);
		}
		PlayScrollSound(previousOffset, view);
	}
	else
	{
		view.SoundPlayed = false;
	}
	data.Material = view.Material;
	if (data.Highlighted)
	{
		TempleRoom::ToolTipAction = BINDABLE_ACTION_MOVE;
		TempleRoom::ToolTipText = tool_tip_text;
		CreatureRoom::ScrollToolTipSet = true;
	}
	SetScrollToolTip(data.Highlighted, camera->ZoomProgress == 1.0, CreatureRoom::SelectedScroll == scroll);
	return true;
}

bool32_t CreatureRoom::CreatureScrollCreatureSet(CallbackData& data)
{
	return SelectScroll(data, CREATURE_ROOM_SCROLL_CREATURE, CREATURE_ROOM_CREATURE_SCROLL_SCRIPT);
}

bool32_t CreatureRoom::CreatureScrollCreatureGet(CallbackData& data)
{
	return GetScroll(data, ScrollViews[CREATURE_ROOM_SCROLL_VIEW_CREATURE], CREATURE_ROOM_SCROLL_CREATURE,
	                 HELP_TEXT_ROOM_CREATURE_SCROLL_TITLE, MakeCreatureScrollText);
}

bool32_t CreatureRoom::CreatureScrollFightSet(CallbackData& data)
{
	return SelectScroll(data, CREATURE_ROOM_SCROLL_FIGHT, CREATURE_ROOM_FIGHT_SCROLL_SCRIPT);
}

bool32_t CreatureRoom::CreatureScrollFightGet(CallbackData& data)
{
	return GetScroll(data, ScrollViews[CREATURE_ROOM_SCROLL_VIEW_FIGHT], CREATURE_ROOM_SCROLL_FIGHT,
	                 HELP_TEXT_ROOM_ACTIONS_LEARNT_SCROLL_TITLE, MakeActionsLearntScrollText);
}

bool32_t CreatureRoom::CreatureScrollLikesSet(CallbackData& data)
{
	return SelectScroll(data, CREATURE_ROOM_SCROLL_LIKES, CREATURE_ROOM_LIKES_SCROLL_SCRIPT);
}

bool32_t CreatureRoom::CreatureScrollLikesGet(CallbackData& data)
{
	return GetScroll(data, ScrollViews[CREATURE_ROOM_SCROLL_VIEW_LIKES], CREATURE_ROOM_SCROLL_LIKES,
	                 HELP_TEXT_ROOM_LIKES_SCROLL_TITLE, MakePersonalityScrollText);
}

bool32_t CreatureRoom::CreatureScrollMagicSet(CallbackData& data)
{
	return SelectScroll(data, CREATURE_ROOM_SCROLL_MAGIC, CREATURE_ROOM_MAGIC_SCROLL_SCRIPT);
}

bool32_t CreatureRoom::CreatureScrollMagicGet(CallbackData& data)
{
	return GetScroll(data, ScrollViews[CREATURE_ROOM_SCROLL_VIEW_MAGIC], CREATURE_ROOM_SCROLL_MAGIC,
	                 HELP_TEXT_ROOM_MAGIC_SCROLL_TITLE, MakeMagicScrollText);
}

extern LHPoint TempleHandPos;

// BW1W120 00de0f90
static wchar_t* NameScrollTexts[CREATURE_ROOM_NUM_NAME_SCROLLS];
// BW1W120 00de0f8c
static bool32_t CreatureUnderMouse;

// BW1W120 00c2700c
static char* NameScrollNames[] = {"SIGN ATTRIBUTES", "SIGN LEARNING", "SIGN MIND", "SIGN MIRACLES"};

static void CreateFlames(CreatureRoom* room)
{
	room->FlameSprite = LH3DSprite::Create(CREATURE_ROOM_NUM_FLAMES, true);
	room->FlameMaterial =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
		                           GJUtils::CreateSharedTexture(CREATURE_ROOM_FLAME_TEXTURE_PATH));
	const LHPoint& look = CPController::MovementMatrices[1].GetPos();
	for (int i = 0; i < CREATURE_ROOM_NUM_FLAMES; i++)
	{
		LH3DSprite& flame = room->FlameSprite[i];
		flame.material = room->FlameMaterial;
		flame.colour = LH3DColor(CREATURE_ROOM_FLAME_COLOUR);
		float z = Random(-1.0f, 1.0f);
		float y = Random(1.0f, CREATURE_ROOM_FLAME_MAX_LIFT);
		float x = Random(-1.0f, 1.0f);
		flame.pos.x = look.x + x;
		flame.pos.y = look.y + y;
		flame.pos.z = look.z + z;
		flame.SetSize(Random(CREATURE_ROOM_FLAME_MIN_SIZE, CREATURE_ROOM_FLAME_MAX_SIZE) +
		              i * CREATURE_ROOM_FLAME_SIZE_STEP + CREATURE_ROOM_FLAME_BASE_SIZE);
		flame.FramesPerRow = CREATURE_ROOM_FLAME_FRAMES_PER_ROW;
	}
}

static void ClampTo(float& value, float low, float high)
{
	if (value <= low)
	{
		value = low;
	}
	else if (value >= high)
	{
		value = high;
	}
}

static void CreateCreature(CreatureRoom* room, Creature* creature)
{
	room->CreaturePos = CPController::MovementMatrices[0].GetPos();
	room->C3D = NEW(941) CreatureCitadel(*creature->GetCreature3D(), room->CreaturePos, NULL);
	room->C3D->SetSize(creature->physical->Size);
	room->CreatureAsleep = GRand::LocalRand(CREATURE_ROOM_ASLEEP_CHANCES);
	if (room->C3D->Size1 >= CREATURE_ROOM_LARGE_CREATURE_SIZE)
	{
		room->CreatureAsleep = false;
	}
	float t = (CREATURE_ROOM_SLEEP_SIZE_RANGE - room->C3D->Size1) * 0.5f;
	if (room->CreatureAsleep)
	{
		t = (t - 0.5f) * 2.0f;
	}
	ClampTo(t, 0.0f, 1.0f);
	const LHPoint& target = CPController::MovementMatrices[2].GetPos();
	room->CreaturePos.x += (target.x - room->CreaturePos.x) * t;
	room->CreaturePos.y += (target.y - room->CreaturePos.y) * t;
	room->CreaturePos.z += (target.z - room->CreaturePos.z) * t;
	room->CreaturePos.y = room->C3D->GetAltitude(room->CreaturePos);
	room->C3D->position = room->CreaturePos;
	room->C3D->UpdateTime(1);
	const LHPoint& look = CPController::MovementMatrices[1].GetPos();
	if (room->CreatureAsleep)
	{
		room->C3D->StartStaticAction(C_STATIC_SLEEP, GRand::LocalRand(CREATURE_ROOM_ASLEEP_CHANCES) != 0);
	}
	else
	{
		room->C3D->StartStaticAction(C_STATIC_SIT, GRand::LocalRand(CREATURE_ROOM_ASLEEP_CHANCES) != 0);
		room->C3D->SetLookPoint(const_cast<LHPoint*>(&look));
	}
	LHPoint direction(look.x - room->CreaturePos.x, look.y - room->CreaturePos.y, look.z - room->CreaturePos.z);
	room->C3D->Heading = angle_correct(heading_from_direction_vector(direction));
	room->C3D->UpdateTime(1);
	room->C3D->MorphTexture();
	room->C3D->PrepareForDrawing();

	float scale = room->C3D->Size1 * CREATURE_ROOM_SIZE_TO_CAMERA_SCALE;
	ClampTo(scale, CREATURE_ROOM_MIN_CAMERA_SCALE, CREATURE_ROOM_MAX_CAMERA_SCALE);
	CreatureRoom::CameraFocus =
		LHPoint(room->C3D->position.x, scale * CREATURE_ROOM_CAMERA_FOCUS_HEIGHT + room->C3D->position.y,
		        room->C3D->position.z);
	scale = room->C3D->Size1 * CREATURE_ROOM_SIZE_TO_CAMERA_SCALE;
	ClampTo(scale, CREATURE_ROOM_MIN_CAMERA_SCALE, CREATURE_ROOM_MAX_CAMERA_SCALE);
	CreatureRoom::CameraPosition =
		LHPoint(scale * CREATURE_ROOM_CAMERA_DISTANCE + room->C3D->position.x,
		        scale * CREATURE_ROOM_CAMERA_HEIGHT + room->C3D->position.y, room->C3D->position.z);
}

static void CreateSmokes(CreatureRoom* room)
{
	for (int i = 0; i < CREATURE_ROOM_NUM_SMOKES; i++)
	{
		LH3DSmoke* smoke = LH3DSmoke::Create(NULL);
		room->Smokes[i] = smoke;
		int step = i * CREATURE_ROOM_SMOKE_COLOUR_RANGE / CREATURE_ROOM_SMOKE_COLOUR_STEPS;
		smoke->color =
			LH3DColor((unsigned long)((((step * 47) << 8) - 0x300000) & LH3D_COLOR_RED_MASK |
			                          ((step * 16 - 0x1100) & LH3D_COLOR_GREEN_MASK) | LH3D_COLOR_BLUE_MASK));
		float x = GRand::LocalFloatRand(1.0f) - CREATURE_ROOM_SMOKE_X - CREATURE_ROOM_HALF_SMOKE;
		float y = -CREATURE_ROOM_SMOKE_Y - GRand::LocalFloatRand(CREATURE_ROOM_SMOKE_Y_SPREAD);
		float z = GRand::LocalFloatRand(1.0f) + CREATURE_ROOM_SMOKE_Z - CREATURE_ROOM_HALF_SMOKE;
		smoke->pos = LHPoint(x, y, z);
		float offsetX = GRand::LocalFloatRand(1.0f) - CREATURE_ROOM_HALF_SMOKE;
		float offsetY = GRand::LocalFloatRand(1.0f);
		float offsetZ = GRand::LocalFloatRand(1.0f) - CREATURE_ROOM_HALF_SMOKE;
		smoke->offset = LHPoint(offsetX, offsetY, offsetZ);
		smoke->Calm = true;
		smoke->Burst = true;
		smoke->PuffGrowth = CREATURE_ROOM_SMOKE_PUFF_GROWTH;
		smoke->material = g_smoke_mat;
	}
	for (int i = 0; i < CREATURE_ROOM_NUM_FIRE_SMOKES; i++)
	{
		LH3DSmoke* smoke = LH3DSmoke::Create(NULL);
		room->FireSmokes[i] = smoke;
		smoke->color = LH3DColor(CREATURE_ROOM_FIRE_SMOKE_COLOUR);
		const LHPoint& look = CPController::MovementMatrices[1].GetPos();
		float          x = Random(-1.0f, 1.0f);
		float          y = Random(-1.0f, 1.0f);
		float          z = Random(-1.0f, 1.0f);
		smoke->pos = LHPoint(look.x + x, look.y + y + CREATURE_ROOM_FIRE_SMOKE_LIFT, look.z + z);
		smoke->Calm = true;
		smoke->Burst = false;
		smoke->PuffGrowth = CREATURE_ROOM_FIRE_SMOKE_PUFF_GROWTH;
		smoke->material = g_smoke_mat;
	}
}

static void CreateMists(CreatureRoom* room)
{
	for (int i = 0; i < CREATURE_ROOM_NUM_MISTS; i++)
	{
		room->Mists[i] = LH3DObject::Create(LH3DObject::MIST);
		float x = GRand::LocalFloatRand(1.0f) + CREATURE_ROOM_MIST_X - CREATURE_ROOM_HALF_SMOKE;
		float y = CREATURE_ROOM_MIST_Y - GRand::LocalFloatRand(CREATURE_ROOM_MIST_Y_SPREAD);
		float z = GRand::LocalFloatRand(1.0f) - CREATURE_ROOM_MIST_Z - CREATURE_ROOM_HALF_SMOKE;
		room->Mists[i]->SetPosition(LHPoint(x, y, z), 0.0f, 1.0f);
		room->Mists[i]->scale = (i + CREATURE_ROOM_MIST_SCALE_FIRST) * CREATURE_ROOM_HALF_SMOKE;
		unsigned long colour = CREATURE_ROOM_MIST_COLOUR;
		unsigned long specular = 0;
		ApplyCitadelColoring(colour, specular);
		room->Mists[i]->SetColorSpecular(colour, specular);
	}
}

static SubmeshName* FindSubMesh(SubmeshNameData* names, const char* name)
{
	for (uint32_t i = 0; i < names->Count; i++)
	{
		if (!_stricmp(name, names->Names[i].Name))
		{
			return &names->Names[i];
		}
	}
	return NULL;
}

void CreatureRoom::InitEngine()
{
	if (EngineInitialised)
	{
		return;
	}
	TempleRoom::InitEngine((char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREATURE_ROOM_CREATURE_MESH_LOW_DETAIL
	                                                                          : CREATURE_ROOM_CREATURE_MESH),
	                       NULL, (char*)CREATURE_ROOM_LIGHTS_PATH, (char*)CREATURE_ROOM_CAMERA_PATH);
	inner_room->Position = LHPoint(CREATURE_ROOM_POSITION_X, 0.0f, CREATURE_ROOM_POSITION_Z);
	inner_room->Radius = CREATURE_ROOM_RADIUS;
	CreateFlames(this);
	WaterMesh =
		LH3DMesh::CreateFromHD((char*)(!LH3DLevelOfDetail::g_citadellod.Lightmaps ? CREATURE_ROOM_WATER_MESH_LOW_DETAIL
		                                                                          : CREATURE_ROOM_WATER_MESH),
		                       false);
	WaterObject = LH3DObject::Create(LH3DObject::STATIC);
	WaterObject->SetMesh(WaterMesh, NULL, NULL);
	WaterObject->SetDynamicLighting(true);
	WaterObject->SetPosition(LHPoint(0.0f, 0.0f, 0.0f), 0.0f, 1.0f);
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature != NULL && creature->GetCreature3D() != NULL && CreatureInTemple)
	{
		CreateCreature(this, creature);
	}
	else
	{
		C3D = NULL;
	}
	CreateSmokes(this);
	CreateMists(this);
	memset(IconMeshes, 0, sizeof(IconMeshes));
	for (int i = 0; i < CREATURE_ROOM_NUM_OBJECTS; i++)
	{
		Colours[i] = CREATURE_ROOM_OBJECT_DEFAULT_COLOUR;
		EnvMaps[i] = LH3DObject::ENV_MAP_TYPE_DEFAULT;
		Objects[i] = LH3DObject::Create(LH3DObject::STATIC);
		inner_room->Object->GetExtraPos(i, &Objects[i]->matrix);
		Objects[i]->matrix.NormaliseMatrixOnly();
		Objects[i]->matrix.RotateX(-HALF_PI_F);
		Objects[i]->SetMesh(NULL, NULL, NULL);
		Objects[i]->SetDynamicLighting(false);
	}
	camera->Close();
	if (camera != NULL)
	{
		delete camera;
	}
	camera = NEW(1054) CreatureRoomCamera;
	camera->Init((char*)CREATURE_ROOM_CAMERA_PATH);
	inner_room->HasFloor = false;
	for (int view = 0; view < CREATURE_ROOM_SCROLL_VIEW_COUNT; view++)
	{
		ScrollViews[view].Texture =
			LH3DTexture::Create((void*)CREATURE_ROOM_SCROLL_TEXTURE_PATH, CREATURE_ROOM_SCROLL_TEXTURE_FLAGS, 0, NULL);
		ScrollViews[view].Material = LH3DRender::CreateMaterial(
			LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA, ScrollViews[view].Texture);
	}
	for (int seed = 0; seed < CREATURE_ROOM_NUM_SPELL_SEEDS; seed++)
	{
		SpellSeedTypes[seed] = CREATURE_ROOM_NO_SPELL_SEED;
		SpellSeeds[seed] = NULL;
	}
	SubmeshNameData* submeshNames = reinterpret_cast<SubmeshNameData*>(inner_room->Mesh->GetNameData());
	ScrollViews[CREATURE_ROOM_SCROLL_VIEW_CREATURE].SubMesh = FindSubMesh(submeshNames, "LH_SCROLL_CREATURE");
	ScrollViews[CREATURE_ROOM_SCROLL_VIEW_FIGHT].SubMesh = FindSubMesh(submeshNames, "LH_SCROLL_FIGHT");
	ScrollViews[CREATURE_ROOM_SCROLL_VIEW_LIKES].SubMesh = FindSubMesh(submeshNames, "LH_SCROLL_LIKES");
	ScrollViews[CREATURE_ROOM_SCROLL_VIEW_MAGIC].SubMesh = FindSubMesh(submeshNames, "LH_SCROLL_MAGIC");
	MakeCreatureScrollText(false);
	MakeActionsLearntScrollText(false);
	MakePersonalityScrollText(false);
	MakeMagicScrollText(false);
	UpdateBeltsAndMedals();
	InitNameScrolls(NameScrollNames, sizeof(NameScrollNames) / sizeof(NameScrollNames[0]));
}

static void PlayCavePositionalSample(unsigned long sample, const LHPoint& position)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = sample;
	options.AttachedObject = NULL;
	options.Positional = true;
	options.Follow = false;
	options.XPos = position.x;
	options.YPos = position.y;
	options.ZPos = position.z;
	GGlobal::Global.audio->PlaySoundEffect(&options);
}

static void InitNameScrollTexts()
{
	static bool32_t initialised = false;
	if (initialised)
	{
		return;
	}
	initialised = true;
	NameScrollTexts[0] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_11);
	NameScrollTexts[1] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_08);
	NameScrollTexts[2] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_10);
	NameScrollTexts[3] = (wchar_t*)HelpTextData::GetTextL(HELP_TEXT_TEMPLE_SCROLLS_09);
}

static void DrawCreature(CreatureRoom* room)
{
	LH3DCreature* creature = room->C3D;
	if (!room->CreatureAsleep && GRand::LocalRand(CREATURE_ROOM_YAWN_CHANCES) == CREATURE_ROOM_YAWN_ROLL)
	{
		creature->StartConcurrentAction(C_CONCURRENT_YAWN);
	}
	creature->UpdateTime(LH3DTech::g_delta_time > CREATURE_ROOM_MAX_FRAME_TIME ? CREATURE_ROOM_MAX_FRAME_TIME
	                                                                           : LH3DTech::g_delta_time);
	creature->PrepareForDrawing();
	creature->DynamicShadow->SetNeedClipping(true);
	unsigned long colour = CREATURE_ROOM_CREATURE_COLOUR;
	unsigned long specular = 0;
	ApplyCitadelColoring(colour, specular);
	LH3DColor fogged(colour);
	LH3DPrimitive::ApplyFog(creature->position, &fogged);
	colour = *reinterpret_cast<uint32_t*>(&fogged);
	specular = 0;
	creature->DynamicShadow->SetColorSpecular(colour, specular);
	LHPoint previousSun = LH3DTech::GetSun();
	LH3DTech::SetSun(CPController::MovementMatrices[1].GetPos());
	LHCoord mouse = LHSys::GetMouse().Pos();
	special_jc_x = mouse.x;
	special_jc_y = mouse.y;
	creature->DrawNow();
	int selectedX = LH3DObject::g_selected_px;
	int selectedY = LH3DObject::g_selected_py;
	LH3DObject::g_last_selected_box = false;
	LH3DObject::g_selected_px = special_jc_x;
	LH3DObject::g_selected_py = special_jc_y;
	creature->meshes[creature->CurrentMesh]->GetBoundingBox().CheckRegionOnScreen(creature->DynamicShadow);
	LH3DObject::g_selected_px = selectedX;
	bool32_t onCreature = LH3DObject::g_last_selected_box;
	LH3DObject::g_selected_py = selectedY;
	LH3DTech::SetSun(previousSun);
	CreatureUnderMouse = false;
	if (LH3DObject::g_b_last_on_screen && onCreature && creature->DynamicShadow->GetStatus())
	{
		LHCoord screen = LHSys::GetMouse().Pos();
		LH3DTech::Get3DPointFromScreen(screen, TempleHandPos, LH3DObject::g_last_distance);
		CreatureUnderMouse = true;
	}
}

void CreatureRoom::DrawAdditional(bool reflection)
{
	PlayCavePositionalSample(LH_SAMPLE_G_FIRECREATURECAVE_01, CPController::MovementMatrices[1].GetPos());
	PlayCavePositionalSample(
		LH_SAMPLE_G_WATERCREATURECAVE_01,
		LHPoint(CREATURE_ROOM_WATER_SAMPLE_X, CREATURE_ROOM_WATER_SAMPLE_Y, CREATURE_ROOM_WATER_SAMPLE_Z));
	if (!reflection)
	{
		InitNameScrollTexts();
		NameScrollsUseAlternateAxis = true;
		DrawNameScrolls(CREATURE_ROOM_NUM_NAME_SCROLLS, CREATURE_ROOM_NAME_SCROLL_FADE,
		                CREATURE_ROOM_NAME_SCROLL_NO_HIGHLIGHT, NameScrollTexts, NULL,
		                CREATURE_ROOM_NAME_SCROLL_TEXT_SIZE, CREATURE_ROOM_NAME_SCROLL_WIDTH);
		NameScrollsUseAlternateAxis = false;
		if (C3D != NULL)
		{
			DrawCreature(this);
		}
		for (int i = 0; i < CREATURE_ROOM_NUM_FLAMES; i++)
		{
			FlameSprite[i].SetFrame(
				(CREATURE_ROOM_FLAME_FRAMES - 1) -
				(((GetTickCount() >> CREATURE_ROOM_FLAME_FRAME_SHIFT) + i * CREATURE_ROOM_FLAME_FRAME_STAGGER) &
				 (CREATURE_ROOM_FLAME_FRAMES - 1)));
			FlameSprite[i].Draw();
		}
	}
	TempleRoom::DrawAdditional(reflection);
}
