// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Temple.h>

extern LHPoint TempleHandPos;
extern LHPoint TempleHandUp;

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
#include <math.h>
#include <windows.h>

#include <Black/Citadel.h>
#include <Black/CitadelPeople.h>
#include <Black/ControlMap.h>
#include <Black/DialogBoxBase.h>
#include <Black/HelpSystem.h>
#include <Black/InnerCamera.h>
#include <Black/Interface.h>
#include <Black/LandAlignement.h>
#include <Black/Player.h>
#include <Black/alexmfc.h>
#include <Lionhead/LH3DLib/development/LH3DFade.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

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
	NextRoom = NULL;
	EngineInitialised = 0;
	CreatureRoomTime = 0;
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
	if (EngineInitialised == 0)
	{
		return;
	}
	EngineInitialised = 0;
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

// BW1W120 00e0601c
int Temple::LeaveCitadel = 0;
// BW1W120 00e06028
int Temple::FadeCount = 0;
// BW1W120 00e0602c
float Temple::DoorPosition = 0.0f;
// BW1W120 00e06030
float Temple::DoorSpeed = 0.0f;
// BW1W120 00c2a154
int Temple::RoomDoors[TEMPLE_ROOM_COUNT] = {-1, 5, 7, 0xd, 3, 9, 0xb};
// BW1W120 00e06018
bool Temple::UseExitCamera = false;
// BW1W120 00e05fe0
bool Temple::MultiplayerCitadel = false;

#define TEMPLE_FADE_START_LEVEL       1.2f
#define TEMPLE_FADE_FULL_LEVEL        1.0f
#define TEMPLE_FADE_BLACK             0xff000000u
#define TEMPLE_FADE_WHITE             0xffffffff
#define TEMPLE_FADE_ALPHA_SHIFT       24
#define TEMPLE_FADE_COLOUR_MASK       0xffffff
#define TEMPLE_MILLISECONDS           0.001f
#define TEMPLE_FOG_DENSITY            100.0f
#define TEMPLE_FOG_DEFAULT_MIN        30.0f
#define TEMPLE_FOG_DEFAULT_MAX        80.0f
#define TEMPLE_FOG_COLOUR_SCALE       0.4f
#define TEMPLE_CREATURE_ROOM_TIME_MAX 0x7f0
#define TEMPLE_LIGHT_FLASH_SHIFT      3
#define TEMPLE_LIGHT_FLASH_MASK       0x1ff
#define TEMPLE_LIGHT_FLASH_STEPS      256.0f
#define TEMPLE_EVIL_COLOUR            0xffffafa0
#define TEMPLE_EVIL_SPECULAR_SCALE    11.0
#define TEMPLE_GOOD_SPECULAR_SCALE    11.0f
#define TEMPLE_GOOD_SPECULAR_BASE     22.0f
#define TEMPLE_ALIGNMENT_FULL         255.0f
#define TEMPLE_ALIGNMENT_BLEND_BITS   8
#define TEMPLE_DOOR_OPEN_SPEED        2.0f
#define TEMPLE_DOOR_WORLD_OPEN_SPEED  0.4f
#define TEMPLE_DOOR_WORLD_OPEN_START  -0.5f
#define TEMPLE_MAX_CHANNEL            0xff
#define TEMPLE_THIRD_CYCLE            2.0943952f
#define TEMPLE_TWO_THIRD_CYCLE        4.1887903f

static const LHPoint TEMPLE_SUN_DIRECTION(-1000.0f, 1000.0f, -500.0f);

// BW1W120 00793c60 BW1M119 01540790
void Temple::InitEngine(TempleRoomsEnum room, int start_in_room, int unused)
{
	HelpSuppressed = 0;
	LeaveCitadel = 0;
	if (EngineInitialised)
	{
		return;
	}
	EngineInitialised = 1;
	fov = LH3DTech::g_camera.fov;
	FadeLevel = TEMPLE_FADE_START_LEVEL;
	FadeTarget = 0.0f;
	TempleRoom::InitCommon();
	if (start_in_room)
	{
		ActiveRoom = rooms[room];
	}
	if (ActiveRoom == NULL)
	{
		ActiveRoom = rooms[TEMPLE_ROOM_WORLD];
	}
	if (NextRoom != NULL)
	{
		NextRoom->InitEngine();
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->OnEnterRoom();
		ActiveRoom->InitEngine();
		ActiveRoom->TriggerIntroCamera(false, NULL, NULL);
	}
	rooms[TEMPLE_ROOM_WORLD]->InitEngine();
}

// BW1W120 00794790
void Temple::SetNextRoom(TempleRoomsEnum room)
{
	NextRoom = room >= TEMPLE_ROOM_COUNT ? NULL : rooms[room];
	if (NextRoom == ActiveRoom)
	{
		NextRoom = NULL;
	}
}

// BW1W120 007946d0 BW1M119 0153f670
void Temple::SetSelectedRoom(TempleRoomsEnum room)
{
	if (ActiveRoom != NULL)
	{
		ActiveRoom->MouseState = TEMPLE_ROOM_MOUSE_IDLE;
		TempleRoom::PressedControl = 0;
	}
	if (ActiveRoom != rooms[room])
	{
		TempleRoom::MouseHeld = 0;
		TempleRoom::ScrollState = 0;
		TempleRoom::HandPosition = LHPoint(0.0f, 0.0f, 0.0f);
		TempleHandPos = LHPoint(0.0f, 0.0f, 0.0f);
		TempleHandUp = LHPoint(0.0f, 1.0f, 0.0f);
		rooms[room]->OnEnterRoom();
	}
	if (NextRoom == rooms[room])
	{
		NextRoom = NULL;
	}
	ActiveRoom = rooms[room];
	if (ActiveRoom != NULL)
	{
		ActiveRoom->MouseState = TEMPLE_ROOM_MOUSE_IDLE;
		TempleRoom::PressedControl = 0;
	}
}

// BW1W120 00793d90 BW1M119 01540450
bool32_t Temple::GoToRoom(TempleRoomsEnum room)
{
	if (CurrentRoom != TEMPLE_ROOM_COUNT && room != CurrentRoom)
	{
		LeaveCitadel = 1;
	}
	if (rooms[room] == ActiveRoom)
	{
		return false;
	}
	if (!rooms[room]->IsAvailable())
	{
		return false;
	}
	DialogBoxBase::HideAll();
	SetupBox::SetCurrentActiveBox(NULL);
	FadeLevel = TEMPLE_FADE_START_LEVEL;
	FadeTarget = 0.0f;
	TempleRoom* previous = ActiveRoom;
	SetSelectedRoom(room);
	ActiveRoom->camera->Reinit();
	ActiveRoom->TriggerIntroCamera(true, &previous->camera->ZoomerPos, &previous->camera->ZoomerFoc);
	ActiveRoom->camera->RequestedState = INNER_CAMERA_STATE_IDLE;
	LHCoord origin(0, 0);
	ActiveRoom->camera->UpdateState(ActiveRoom->inner_room, 1.0f, 0, 0, origin, false);
	ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, origin, false);
	ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, origin, false);
	InnerRoom::FastCloseDoor();
	SetNextRoom(TEMPLE_ROOM_COUNT);
	return true;
}

// BW1W120 00793ee0 BW1M119 0153fe70
void Temple::Update()
{
	GPlayer* player = GGame::g_game->MyPlayer();
	if (player->GetCitadel() != NULL && player->GetCitadel()->People != NULL)
	{
		player->GetCitadel()->People->Update(LH3DTech::g_delta_time * TEMPLE_MILLISECONDS);
	}
	if (ActiveRoom == rooms[TEMPLE_ROOM_CREATURE])
	{
		CreatureRoomTime += LH3DTech::g_delta_time;
	}
	else
	{
		CreatureRoomTime -= LH3DTech::g_delta_time;
	}
	if (CreatureRoomTime < 0)
	{
		CreatureRoomTime = 0;
	}
	if (CreatureRoomTime > TEMPLE_CREATURE_ROOM_TIME_MAX)
	{
		CreatureRoomTime = TEMPLE_CREATURE_ROOM_TIME_MAX;
	}
	if (ActiveRoom != NULL)
	{
		InnerCamera* camera = ActiveRoom->camera;
		if (camera->State == INNER_CAMERA_STATE_THROUGH_DOOR)
		{
			switch (camera->ExitMode)
			{
			case INNER_CAMERA_EXIT_MODE_TO_ROOM:
				if (ActiveRoom == rooms[TEMPLE_ROOM_WORLD])
				{
					SetNextRoom((TempleRoomsEnum)camera->TargetRoom);
					if (NextRoom != NULL && NextRoom->EngineInitialised)
					{
						NextRoom->camera->Reinit();
					}
					InnerRoom::OpenDoor(RoomDoors[camera->TargetRoom], TEMPLE_DOOR_WORLD_OPEN_START,
					                    TEMPLE_DOOR_WORLD_OPEN_SPEED);
				}
				else
				{
					SetNextRoom(TEMPLE_ROOM_WORLD);
					for (int i = 0; i < TEMPLE_ROOM_COUNT; i++)
					{
						if (rooms[i] == ActiveRoom)
						{
							InnerRoom::OpenDoor(RoomDoors[i], 0.0f, TEMPLE_DOOR_OPEN_SPEED);
						}
					}
				}
				break;
			case INNER_CAMERA_EXIT_MODE_TO_LAND_FROM_ROOM: {
				TempleRoomsEnum target = (TempleRoomsEnum)camera->TargetRoom;
				if (target != TEMPLE_ROOM_COUNT && CurrentRoom == TEMPLE_ROOM_COUNT)
				{
					TempleRoom* previous = ActiveRoom;
					SetSelectedRoom(target);
					ActiveRoom->TriggerIntroCamera(true, &previous->camera->ZoomerPos, &previous->camera->ZoomerFoc);
					SetNextRoom(TEMPLE_ROOM_COUNT);
				}
				else
				{
					FadeLevel = TEMPLE_FADE_FULL_LEVEL;
					FadeTarget = 0.0f;
					FadeColour = LH3DColor(TEMPLE_FADE_WHITE);
					FadeCount = 0;
					LeaveCitadel = 1;
				}
				break;
			}
			case INNER_CAMERA_EXIT_MODE_FADE_TO_ROOM:
				if (CurrentRoom != TEMPLE_ROOM_COUNT)
				{
					FadeLevel = 0.0f;
					FadeTarget = 1.0f;
					FadeColour = LH3DColor(TEMPLE_FADE_BLACK);
					FadeCount = 0;
					LeaveCitadel = 1;
				}
				else if (camera->TargetRoom == TEMPLE_ROOM_COUNT)
				{
					FadeCount = 0;
					LeaveCitadel = 1;
				}
				else
				{
					FadeLevel = TEMPLE_FADE_START_LEVEL;
					FadeTarget = 0.0f;
					TempleRoom* previous = ActiveRoom;
					SetSelectedRoom((TempleRoomsEnum)previous->camera->TargetRoom);
					ActiveRoom->camera->Reinit();
					ActiveRoom->TriggerIntroCamera(true, &previous->camera->ZoomerPos, &previous->camera->ZoomerFoc);
					ActiveRoom->camera->RequestedState = INNER_CAMERA_STATE_IDLE;
					LHCoord origin(0, 0);
					ActiveRoom->camera->UpdateState(ActiveRoom->inner_room, 1.0f, 0, 0, origin, false);
					ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, origin, false);
					ActiveRoom->camera->Update(ActiveRoom->inner_room, 1.0f, 0, 0, origin, false);
					InnerRoom::FastCloseDoor();
					SetNextRoom(TEMPLE_ROOM_COUNT);
				}
				break;
			default:
				InnerRoom::FastCloseDoor();
				SetNextRoom(TEMPLE_ROOM_COUNT);
				break;
			}
		}
		else
		{
			SetNextRoom(TEMPLE_ROOM_COUNT);
		}
		if (ActiveRoom->IsAvailable() == 1)
		{
			ActiveRoom->Update();
		}
		else
		{
			SetSelectedRoom(TEMPLE_ROOM_WORLD);
		}
	}
	if (ActiveRoom == NULL)
	{
		SetSelectedRoom(TEMPLE_ROOM_WORLD);
	}
	if (NextRoom != NULL && NextRoom->IsAvailable() == 1)
	{
		NextRoom->Update();
	}
	InnerRoom::UpdateDoorState(LH3DTech::g_delta_time * TEMPLE_MILLISECONDS);
	if (LeaveCitadel)
	{
		GGame::g_game->LeaveInsideCitadel();
		LeaveCitadel = 0;
	}
}

// BW1W120 00794280 BW1M119 0153fb30
void Temple::UpdateFade()
{
	float delta_time = LH3DTech::g_delta_time * TEMPLE_MILLISECONDS;
	if (FadeLevel >= FadeTarget)
	{
		FadeLevel -= delta_time;
		if (FadeLevel < FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			if (FadeTarget <= 0.0f)
			{
				FadeColour = LH3DColor(0u);
			}
		}
	}
	else
	{
		FadeLevel += delta_time;
		if (FadeLevel > FadeTarget)
		{
			FadeLevel = FadeTarget;
			FadeCount++;
			FadeTarget = 0.0f;
		}
	}
	uint32_t alpha = TEMPLE_MAX_CHANNEL;
	if (FadeLevel <= TEMPLE_FADE_FULL_LEVEL)
	{
		alpha = (uint32_t)(FadeLevel * TEMPLE_ALIGNMENT_FULL);
	}
	LH3DFade::SetColor(
		LH3DColor((alpha << TEMPLE_FADE_ALPHA_SHIFT) + (FadeColour.GetColor() & TEMPLE_FADE_COLOUR_MASK)));
}

// BW1W120 00794370 BW1M119 0153f7c0
void Temple::Draw()
{
	LHPoint saved_sun = LH3DTech::GetSun();
	LH3DTech::SetSun(TEMPLE_SUN_DIRECTION);
	float alignment = 1.0f - GLandAlignement::TargetAlignement;
	float angle = ((GetTickCount() >> TEMPLE_LIGHT_FLASH_SHIFT) & TEMPLE_LIGHT_FLASH_MASK) * PI_F /
	              (TEMPLE_LIGHT_FLASH_STEPS / 2);
	CitadelColour = LH3DColor(TEMPLE_FADE_WHITE);
	CitadelSpecular = LH3DColor(0u);
	if (alignment < 0.0f)
	{
		angle += TEMPLE_TWO_THIRD_CYCLE;
		CitadelColour = LH3DColor(TEMPLE_EVIL_COLOUR);
		CitadelSpecular.r = (uint8_t)((sin(angle) + 1.0) * TEMPLE_EVIL_SPECULAR_SCALE);
		CitadelSpecular.g = 0;
		CitadelSpecular.b = 0;
	}
	else
	{
		CitadelSpecular.r = (uint8_t)(sin(angle) * TEMPLE_GOOD_SPECULAR_SCALE + TEMPLE_GOOD_SPECULAR_BASE);
		CitadelSpecular.g =
			(uint8_t)(sin(angle + TEMPLE_THIRD_CYCLE) * TEMPLE_GOOD_SPECULAR_SCALE + TEMPLE_GOOD_SPECULAR_BASE);
		CitadelSpecular.b =
			(uint8_t)(sin(angle + TEMPLE_TWO_THIRD_CYCLE) * TEMPLE_GOOD_SPECULAR_SCALE + TEMPLE_GOOD_SPECULAR_BASE);
	}
	CitadelColour.a = TEMPLE_MAX_CHANNEL;
	CitadelSpecular.a = TEMPLE_MAX_CHANNEL;
	int strength = (int)(fabsf(alignment) * TEMPLE_ALIGNMENT_FULL);
	CitadelColour.r = TEMPLE_MAX_CHANNEL - (((TEMPLE_MAX_CHANNEL - CitadelColour.r) * strength + TEMPLE_MAX_CHANNEL) >>
	                                        TEMPLE_ALIGNMENT_BLEND_BITS);
	CitadelColour.g = TEMPLE_MAX_CHANNEL - (((TEMPLE_MAX_CHANNEL - CitadelColour.g) * strength + TEMPLE_MAX_CHANNEL) >>
	                                        TEMPLE_ALIGNMENT_BLEND_BITS);
	CitadelColour.b = TEMPLE_MAX_CHANNEL - (((TEMPLE_MAX_CHANNEL - CitadelColour.b) * strength + TEMPLE_MAX_CHANNEL) >>
	                                        TEMPLE_ALIGNMENT_BLEND_BITS);
	CitadelSpecular.r = (CitadelSpecular.r * strength) >> TEMPLE_ALIGNMENT_BLEND_BITS;
	CitadelSpecular.g = (CitadelSpecular.g * strength) >> TEMPLE_ALIGNMENT_BLEND_BITS;
	CitadelSpecular.b = (CitadelSpecular.b * strength) >> TEMPLE_ALIGNMENT_BLEND_BITS;
	if (ActiveRoom != NULL)
	{
		FogMin = ActiveRoom->FogMin;
		FogMax = ActiveRoom->FogMax;
	}
	else
	{
		FogMin = TEMPLE_FOG_DEFAULT_MIN;
		FogMax = TEMPLE_FOG_DEFAULT_MAX;
	}
	FogRed = CitadelColour.r * TEMPLE_FOG_COLOUR_SCALE;
	FogGreen = CitadelColour.g * TEMPLE_FOG_COLOUR_SCALE;
	FogBlue = CitadelColour.b * TEMPLE_FOG_COLOUR_SCALE;
	FogMaxDensity = TEMPLE_FOG_DENSITY;
	LH3DPrimitive::CalcFogTable(FogRed, FogGreen, FogBlue, FogMaxDensity, FogMin, FogMax);
	TempleRoom::DrawHandPending = true;
	bool world_room_drawn = false;
	if (ActiveRoom != NULL && ActiveRoom->IsAvailable() == 1)
	{
		ActiveRoom->camera->PreDraw();
		if (ActiveRoom == rooms[TEMPLE_ROOM_WORLD])
		{
			world_room_drawn = true;
		}
		ActiveRoom->PreToolTipProcess();
		ActiveRoom->PreDraw();
		ActiveRoom->Draw();
		ActiveRoom->PostToolTipProcess();
	}
	if (NextRoom != NULL)
	{
		if (NextRoom->IsAvailable() == 1)
		{
			NextRoom->PreDraw();
			NextRoom->Draw();
		}
	}
	else if (rooms[TEMPLE_ROOM_WORLD] != ActiveRoom)
	{
		if (!world_room_drawn)
		{
			rooms[TEMPLE_ROOM_WORLD]->PreDraw();
		}
		static_cast<WorldRoom*>(rooms[TEMPLE_ROOM_WORLD])->DrawDoors();
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->DrawHand();
	}
	LH3DTech::SetSun(saved_sun);
}

// BW1W120 007947c0 BW1M119 0153f560
void Temple::ProcessMouse(LHCoord coord, INTERFACE_MESSAGE_TYPES message)
{
	if (ActiveRoom == NULL)
	{
		return;
	}
	if (GGame::g_game->help_system != NULL)
	{
		GGame::g_game->help_system->ProcessInterface(&GGame::g_game->MyInterface()->LocalScreenCursorXY,
		                                             message == INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED,
		                                             message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED);
	}
	ActiveRoom->UpdateMouse(coord, message);
}

// BW1W120 00794830 BW1M119 0153f3f0
bool32_t Temple::ProcessKey(LH_KEY key, unsigned short modifier)
{
	if (key == KB_ESCAPE && modifier == 0)
	{
		if (ActiveRoom == rooms[TEMPLE_ROOM_SAVE_GAME] && CurrentRoom != TEMPLE_ROOM_COUNT)
		{
			if (GGame::g_game != NULL)
			{
				GGame::g_game->LeaveInsideCitadel();
			}
			return true;
		}
		if (ActiveRoom != rooms[TEMPLE_ROOM_WORLD])
		{
			GoToRoom(TEMPLE_ROOM_WORLD);
			return true;
		}
		if (GGame::g_game != NULL)
		{
			GGame::g_game->LeaveInsideCitadel();
		}
		return true;
	}
	int action = GGame::g_game->control_map->GetActionFromKeys(key, GGame::GetKeyFromModifier(modifier));
	if (action != -1 && ProcessAction(action))
	{
		return true;
	}
	if (ActiveRoom != NULL)
	{
		ActiveRoom->UpdateKeyboard(key, modifier);
	}
	return false;
}

// BW1W120 00794900
bool32_t Temple::ProcessAction(int action)
{
	if (GGame::g_game->SkirmishGame)
	{
		return false;
	}
	switch (action)
	{
	case BINDABLE_ACTION_ZOOM_TO_INSIDE_TEMPLE:
		return GoToRoom(TEMPLE_ROOM_WORLD);
	case BINDABLE_ACTION_ZOOM_TO_CREATURE_ROOM:
		return GoToRoom(TEMPLE_ROOM_CREATURE);
	case BINDABLE_ACTION_ZOOM_TO_CHALLENGE_ROOM:
		return GoToRoom(TEMPLE_ROOM_CHALLENGE);
	case BINDABLE_ACTION_ZOOM_TO_SAVE_GAME_ROOM:
		return GoToRoom(TEMPLE_ROOM_SAVE_GAME);
	case BINDABLE_ACTION_ZOOM_TO_OPTIONS_ROOM:
		return GoToRoom(TEMPLE_ROOM_GAME_OPTIONS);
	case BINDABLE_ACTION_ZOOM_TO_LIBRARY:
		return GoToRoom(TEMPLE_ROOM_CREDITS);
	}
	return false;
}

// BW1W120 007949a0 BW1M119 0153f1d0
unsigned long Temple::GetNumberOfChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfChallenges();
}

// BW1W120 007949b0 BW1M119 0153f170
unsigned long Temple::GetNumberOfCompletedChallenges()
{
	return ((ChallengeRoom*)rooms[TEMPLE_ROOM_CHALLENGE])->GetNumberOfCompletedChallenges();
}
