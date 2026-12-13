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

#define CREATURE_ROOM_SCROLL_CAMERA_PITCH     -30.0f
#define CREATURE_ROOM_NUM_SCROLL_SQUEAKS      (LH_SAMPLE_G_SCROLLSQUEAK_06 - LH_SAMPLE_G_SCROLLSQUEAK_01 + 1)
#define CREATURE_ROOM_CREATURE_SCROLL_SCRIPT  (char*)"CitadelCreatureRoomAttributesScroll"
#define CREATURE_ROOM_FIGHT_SCROLL_SCRIPT     (char*)"CitadelCreatureRoomActionsLearntScroll"
#define CREATURE_ROOM_LIKES_SCROLL_SCRIPT     (char*)"CitadelCreatureRoomLikesScroll"
#define CREATURE_ROOM_MAGIC_SCROLL_SCRIPT     (char*)"CitadelCreatureRoomMagicScroll"
#define CREATURE_ROOM_SCREEN_SHOT_SIZE        0x57e40
#define CREATURE_ROOM_SCREEN_SHOT_PATH_FORMAT "%s\\creatureshot_%i.jpg"
#define CREATURE_ROOM_SCREEN_SHOT_PATH_LENGTH 0x104
#define CREATURE_ROOM_PERCENT_FORMAT          L"%i%%"
#define CREATURE_ROOM_PERCENT_TEXT_LENGTH     16
#define CREATURE_ROOM_FULL_PERCENT            100.0f
#define CREATURE_ROOM_FIRST_ACTION            1
#define CREATURE_ROOM_LAST_ACTION             5
#define CREATURE_ROOM_NO_DESIRE               NUM_CREATURE_DESIRES
#define CREATURE_ROOM_ICON_TEXTURE_PATH       ".\\data\\Textures\\icons.raw"
#define CREATURE_ROOM_ICON_PATH_FORMAT        "data\\citadel\\icons\\%s"
#define CREATURE_ROOM_ICON_TEXTURE_FLAGS      (LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA)
#define CREATURE_ROOM_ICON_TEXTURE_ID         0xffffffff
#define CREATURE_ROOM_BELT_FIRST_OBJECT       16
#define CREATURE_ROOM_BELT_COUNT              14
#define CREATURE_ROOM_BELT_COLOURS            7
#define CREATURE_ROOM_BELT_STRIPES            4
#define CREATURE_ROOM_BELT_STEPS              5
#define CREATURE_ROOM_BELT_SCALE              34.0
#define CREATURE_ROOM_BELT_UNKNOWN_LEVEL      24
#define CREATURE_ROOM_BELT_COLOUR             0xffa0a0a0
#define CREATURE_ROOM_MEDAL_FIRST_OBJECT      6
#define CREATURE_ROOM_MEDAL_COUNT             5
#define CREATURE_ROOM_MEDAL_FIRST_ICON        27
#define CREATURE_ROOM_MEDAL_LEVELS            25
#define CREATURE_ROOM_MEDAL_PERCENT_SCALE     0.01f
#define CREATURE_ROOM_MEDAL_WOOD_LEVELS       5
#define CREATURE_ROOM_MEDAL_COLOUR            0xff808080
#define CREATURE_ROOM_SPIN_OBJECT_LIFT        1.5f
#define CREATURE_ROOM_SPIN_OBJECT_COLOUR      0xffa0a0a0
#define CREATURE_ROOM_SEED_FIRST_EXTRA_POS    7
#define CREATURE_ROOM_SEED_EXTRA_POS_STEP     2
#define CREATURE_ROOM_SEED_SIZE               1.0f
#define CREATURE_ROOM_NO_SPELL_SEED           (-1)
#define CREATURE_ROOM_NO_POWER_UP             (-1)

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

// Saving the screen shot as a JPEG is not native yet, so only the case of no screen shot waiting is.
// BW1W120 007899f0 BW1M119 01093ca0
void CreatureRoom::ProcessScreenShot()
{
	if (ScriptedScreenShot::g_b_fullscreen_ready == true)
	{
		bw1_trap_missing_function("CreatureRoom::ProcessScreenShot saving a JPEG [BW1W120 007899f0]");
	}
}

// BW1W120 00de0fc4
static uint8_t* ScreenShotBuffer;
// BW1W120 00dd0c10
static char ScreenShotPath[CREATURE_ROOM_SCREEN_SHOT_PATH_LENGTH];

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
