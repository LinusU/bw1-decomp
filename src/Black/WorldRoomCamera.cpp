#include "WorldRoomCamera.h"

#include "ColourConstants.h" /* For White */
#include <math.h>
#include "ControlMap.h"
#include "Game.h"
#include "Interface.h"
#include "MiniMap.h"
#include "Script.h"
#include "Temple.h"
#include "WorldRoom.h"
#include "TempleRoom.h"
#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <chlasm/Enum.h>

#define WORLD_ROOM_NEAR_POSITION              LHPoint(0.0f, 14.4f, 14.4f)
#define WORLD_ROOM_NEAR_FOCUS                 LHPoint(0.0f, 0.0f, 4.0f)
#define WORLD_ROOM_FAR_POSITION               LHPoint(0.0f, 8.0f, 20.0f)
#define WORLD_ROOM_FAR_FOCUS                  LHPoint(0.0f, 12.0f, 0.0f)
#define WORLD_ROOM_INTRO_END_ZOOM             0.7f
#define WORLD_ROOM_DOOR_HIT_RANGE             45.0f
#define WORLD_ROOM_ZOOM_OUT_RATE              0.7f
#define WORLD_ROOM_FOCUS_IN_RATE              0.75f
#define WORLD_ROOM_FOCUS_IN_FAST_RATE         2.0f
#define WORLD_ROOM_BLEND_TIME_RATE            0.2f
#define WORLD_ROOM_UNFOCUSED_DISTANCE         0.7f
#define WORLD_ROOM_FOCUS_EXIT_DISTANCE        1.0f
#define WORLD_ROOM_UNFOCUSED_DISTANCE_INITIAL 0.5f
#define WORLD_ROOM_MAX_DISTANCE               1.5f
#define WORLD_ROOM_DISTANCE_TIME              0.3f
#define WORLD_ROOM_EDGE_THRESHOLD             0.8f
#define WORLD_ROOM_EDGE_SCROLL_RATE           0.2f
#define WORLD_ROOM_EDGE_SCROLL_FACTOR         0.8f
#define WORLD_ROOM_HOVER_SCROLL_RATE          0.1f
#define WORLD_ROOM_HOVER_SCROLL_SPEED         -0.1f
#define WORLD_ROOM_HOVER_NEAR_LIMIT           0.333f
#define WORLD_ROOM_HOVER_NEAR_FACTOR          -0.3f
#define WORLD_ROOM_SCROLL_SPEED               1.5f
#define WORLD_ROOM_KEY_TURN_RATE              2.0f
#define WORLD_ROOM_KEY_DISTANCE_RATE          0.85f
#define WORLD_ROOM_ORBIT_TURN_SCALE           6.0f
#define WORLD_ROOM_ORBIT_PITCH_SCALE          2.0f
#define WORLD_ROOM_ORBIT_MAX_PITCH            1.1780972f
#define WORLD_ROOM_ORBIT_MIN_PITCH            (PI_F / 5.0f)
#define WORLD_ROOM_ORBIT_RADIUS               6.0f
#define WORLD_ROOM_DRAG_HEIGHT_SCALE          0.06f
#define WORLD_ROOM_LEAVE_CLICK_RADIUS         10.0f
#define WORLD_ROOM_LEAVE_MIN_ALTITUDE         1.0f
#define WORLD_ROOM_LEAVE_HEIGHT               50.0f
#define WORLD_ROOM_LEAVE_DEPTH                70.0f
#define WORLD_ROOM_DOOR_ANGLE_STEP            (PI_F / 4.0f)
#define WORLD_ROOM_NO_DOOR                    6
#define WORLD_ROOM_BUTTON_MOVE                2
#define WORLD_ROOM_SCROLL_HELP_SCRIPT         "CitadelWorldRoomScrollHelp"
#define WORLD_ROOM_NOT_AVAILABLE_HELP         "CitadelWorldRoomNotAvailable"
#define WORLD_ROOM_START_SEARCH_STEP          0.1f
#define WORLD_ROOM_START_SEARCH_END           3.0f
#define WORLD_ROOM_MILLISECONDS               1000.0f
#define WORLD_ROOM_FAR_AWAY                   1e20f

float WorldRoomCamera::EdgeScroll;
float WorldRoomCamera::EdgeTurn;

// BW1W120 00c2a7a8
bool32_t (*WorldRoom::ControlSetCallbacks[WORLD_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	WorldRoom::WorldButtonDisplayCitadelCheckedSet,         //
	WorldRoom::WorldButtonDisplayCitadelUncheckedSet,       //
	WorldRoom::WorldButtonDisplayCreatureCheckedSet,        //
	WorldRoom::WorldButtonDisplayCreatureUncheckedSet,      //
	WorldRoom::WorldButtonDisplayMagicActivityCheckedSet,   //
	WorldRoom::WorldButtonDisplayMagicActivityUncheckedSet, //
	WorldRoom::WorldButtonDisplayInfluenceCheckedSet,       //
	WorldRoom::WorldButtonDisplayInfluenceUncheckedSet,     //
	WorldRoom::WorldButtonDisplayChallengesCheckedSet,      //
	WorldRoom::WorldButtonDisplayChallengesUncheckedSet,    //
	WorldRoom::WorldScrollSet,                              //
};

// BW1W120 00c2a7d4
bool32_t (*WorldRoom::ControlGetCallbacks[WORLD_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	WorldRoom::WorldButtonDisplayCitadelCheckedGet,         //
	WorldRoom::WorldButtonDisplayCitadelUncheckedGet,       //
	WorldRoom::WorldButtonDisplayCreatureCheckedGet,        //
	WorldRoom::WorldButtonDisplayCreatureUncheckedGet,      //
	WorldRoom::WorldButtonDisplayMagicActivityCheckedGet,   //
	WorldRoom::WorldButtonDisplayMagicActivityUncheckedGet, //
	WorldRoom::WorldButtonDisplayInfluenceCheckedGet,       //
	WorldRoom::WorldButtonDisplayInfluenceUncheckedGet,     //
	WorldRoom::WorldButtonDisplayChallengesCheckedGet,      //
	WorldRoom::WorldButtonDisplayChallengesUncheckedGet,    //
	WorldRoom::WorldScrollGet,                              //
};

ControlDescriptionData WorldRoom::Controls[WORLD_ROOM_CONTROL_COUNT] = {
	{"LH_CheckBox_DisplayCitadel_Checked"},         //
	{"LH_CheckBox_DisplayCitadel_Unchecked"},       //
	{"LH_CheckBox_DisplayCreature_Checked"},        //
	{"LH_CheckBox_DisplayCreature_Unchecked"},      //
	{"LH_CheckBox_DisplayMagicActivity_Checked"},   //
	{"LH_CheckBox_DisplayMagicActivity_Unchecked"}, //
	{"LH_CheckBox_DisplayInfluence_Checked"},       //
	{"LH_CheckBox_DisplayInfluence_Unchecked"},     //
	{"LH_CheckBox_DisplayChallenges_Checked"},      //
	{"LH_CheckBox_DisplayChallenges_Unchecked"},    //
	{"LH_Scroll_World"},                            //
};

static LHPoint Lerp(const LHPoint& from, const LHPoint& to, float t)
{
	return from + (to - from) * t;
}

static void RotateAboutHeight(LHPoint& point, float angle)
{
	LHMatrix rotation;
	rotation.SetIdentity();
	rotation._11 = cos(angle);
	rotation._13 = sin(angle);
	rotation._31 = -sin(angle);
	rotation._33 = cos(angle);
	rotation.TransformPoint(point);
}

static void PlaceCamera(WorldRoomCamera* camera, float zoom, float yaw)
{
	camera->current_pos = Lerp(WORLD_ROOM_NEAR_POSITION, WORLD_ROOM_FAR_POSITION, zoom);
	camera->CurrentFoc = Lerp(WORLD_ROOM_NEAR_FOCUS, WORLD_ROOM_FAR_FOCUS, zoom);
	RotateAboutHeight(camera->current_pos, yaw);
	RotateAboutHeight(camera->CurrentFoc, yaw);
}

static void BlendToFocus(WorldRoomCamera* camera)
{
	float blend = (1.0f - cos(camera->ZoomProgress * PI_F)) * 0.5f;
	camera->current_pos += (camera->ZoomPosition - camera->current_pos) * blend;
	camera->CurrentFoc += (camera->ZoomFocus - camera->CurrentFoc) * blend;
}

void WorldRoomCamera::Init(char* param_1)
{
	InnerCamera::Init(param_1);
	DistanceTarget = WORLD_ROOM_UNFOCUSED_DISTANCE_INITIAL;
	SelectedDoor = -1;
	ZoomProgress = 0.0f;
	YawTarget = 0.0f;
	ExitingToLand = 0;
	memset(&YawZoomer, 0, sizeof(YawZoomer));
	memset(&DistanceZoomer, 0, sizeof(DistanceZoomer));
	DistanceZoomer.CurrentValue = DistanceTarget;
	DistanceZoomer.destination = DistanceTarget;
	DistanceZoomer.StartValue = DistanceTarget;
}

void WorldRoomCamera::Close()
{
	InnerCamera::Close();
}

void WorldRoomCamera::TriggerIntro(bool snap, Zoomer3d* position, Zoomer3d* focus)
{
	ExitingToLand = false;
	InnerCamera::TriggerIntro(snap, position, focus);
	if (!snap)
	{
		return;
	}
	LHPoint start = position != NULL ? position->GetCurrentValue() : LH3DTech::g_camera.pos;
	ReloadCamera(NULL);
	float best_time = 0.0f;
	float best_distance = WORLD_ROOM_FAR_AWAY;
	for (float time = 0.0f; time < WORLD_ROOM_START_SEARCH_END; time += WORLD_ROOM_START_SEARCH_STEP)
	{
		LHPoint camera_position;
		LHPoint camera_focus;
		lh3dcamera->GetCamera(NULL, (unsigned long)(time * WORLD_ROOM_MILLISECONDS), &camera_position, &camera_focus);
		LHPoint offset = camera_position - start;
		float   distance = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
		if (distance < best_distance)
		{
			best_distance = distance;
			best_time = time;
		}
	}
	StateTime = best_time;
}

void WorldRoomCamera::Update(InnerRoom* room, float delta_time, int button_state, int right_button,
                             const LHCoord& coord, bool pressed_outside_control)
{
	InnerCamera::Update(room, delta_time, button_state, right_button, coord, pressed_outside_control);
}

void WorldRoomCamera::UpdateState(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                  bool dragging)
{
	if (NextState != State)
	{
		if (NextState == INNER_CAMERA_STATE_FREE)
		{
			ClickedDoor = -1;
			if (ZoomProgress == 1.0f || State != INNER_CAMERA_STATE_FOCUSED)
			{
				YawTarget = 0.0f;
				DistanceTarget = WORLD_ROOM_UNFOCUSED_DISTANCE;
				memset(&YawZoomer, 0, sizeof(YawZoomer));
				memset(&DistanceZoomer, 0, sizeof(DistanceZoomer));
				DistanceZoomer.CurrentValue = WORLD_ROOM_UNFOCUSED_DISTANCE;
				DistanceZoomer.destination = WORLD_ROOM_UNFOCUSED_DISTANCE;
				DistanceZoomer.StartValue = WORLD_ROOM_UNFOCUSED_DISTANCE;
			}
			State = NextState;
		}
		else if (NextState == INNER_CAMERA_STATE_FOCUSED)
		{
			State = INNER_CAMERA_STATE_FOCUSED;
		}
	}
	InnerCamera::UpdateState(room, delta_time, click, scroll, coord, dragging);
}

// The duration must not be a constant in here: its factors would then be computed with more precision.
// BW1W120 inlined BW1M119 inlined
static void SetZoomerDestination(Zoomer& zoomer, float destination, float speed, float time)
{
	zoomer.SetDestinationWithSpeedAndTime(destination, speed, time);
}

void WorldRoomCamera::UpdateMain(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                 bool dragging)
{
	int door = CalcDoorHit(room, coord, WORLD_ROOM_DOOR_HIT_RANGE, true);
	HighlightedDoor = door;
	CameraCaptured = true;
	CameraPosition = Lerp(WORLD_ROOM_NEAR_POSITION, WORLD_ROOM_FAR_POSITION, WORLD_ROOM_INTRO_END_ZOOM);
	CameraFocus = Lerp(WORLD_ROOM_NEAR_FOCUS, WORLD_ROOM_FAR_FOCUS, WORLD_ROOM_INTRO_END_ZOOM);

	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		ZoomProgress -= delta_time * WORLD_ROOM_ZOOM_OUT_RATE;
		if (ZoomProgress <= 0.0f)
		{
			ZoomProgress = 0.0f;
		}
	}

	ControlMap* controls = GGame::g_game->control_map;
	switch (State)
	{
	case INNER_CAMERA_STATE_FOCUSED:
		if (ClickedDoor < 0)
		{
			NextState = INNER_CAMERA_STATE_FREE;
		}
		PlaceCamera(this, DistanceZoomer.CurrentValue, YawZoomer.CurrentValue);
		ZoomScale.x = 0.0f;
		ZoomScale.y = 0.0f;
		ZoomProgress += delta_time * WORLD_ROOM_FOCUS_IN_RATE;
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		if (click != 0 || controls->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT) ||
		    controls->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT) ||
		    controls->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS) ||
		    controls->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			GGame::g_game->script->StopScript(WORLD_ROOM_SCROLL_HELP_SCRIPT);
			NextState = INNER_CAMERA_STATE_FREE;
			DistanceTarget = WORLD_ROOM_FOCUS_EXIT_DISTANCE;
		}
		if (ZoomProgress > 0.0f)
		{
			if (ZoomProgress > 1.0f)
			{
				ZoomProgress = 1.0f;
			}
			BlendToFocus(this);
		}
		else
		{
			ZoomProgress = 0.0f;
		}
		return;
	case INNER_CAMERA_STATE_FREE:
		break;
	default:
		InnerCamera::UpdateMain(room, delta_time, click, scroll, coord, dragging);
		return;
	}

	if (ClickedDoor >= 0)
	{
		NextState = INNER_CAMERA_STATE_FOCUSED;
	}
	if (click != 0)
	{
		switch (ClickHitType)
		{
		case INNER_CAMERA_HIT_FLOOR:
		case INNER_CAMERA_HIT_WALL: {
			float turn = ClickHitAngle - MouseHitAngle;
			if (turn < -PI_F)
			{
				turn += 2.0f * PI_F;
			}
			if (turn > PI_F)
			{
				turn -= 2.0f * PI_F;
			}
			if (PrevMouseMessage != 0)
			{
				YawTarget = YawZoomer.CurrentValue + turn;
				DistanceTarget +=
					((coord.y - LastCoordY) * delta_time * WORLD_ROOM_DRAG_HEIGHT_SCALE) * (1.0f - fabs(MouseOffsetX));
			}
			LastCoordX = coord.x;
			LastCoordY = coord.y;
			break;
		}
		case INNER_CAMERA_HIT_NEAR:
			if (PrevMouseMessage == 0)
			{
				ClickHitPos = MouseHitPos;
				LastCoordX = coord.x;
				LastCoordY = coord.y;
				ZoomFocus = MouseHitPos;
				LHPoint offset = current_pos - ZoomFocus;
				if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f)
				{
					float length = sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
					offset = offset * (1.0f / length);
				}
				OrbitYaw = atan2(offset.z, offset.x);
				OrbitPitch = atan2(offset.y, sqrt(offset.x * offset.x + offset.z * offset.z));
			}
			{
				float yaw = OrbitYaw -
				            WORLD_ROOM_ORBIT_TURN_SCALE * ((float)(coord.x - LastCoordX) / (float)LHSys.screen.width);
				float pitch =
					WORLD_ROOM_ORBIT_PITCH_SCALE * ((float)(coord.y - LastCoordY) / (float)LHSys.screen.height) +
					OrbitPitch;
				if (pitch > WORLD_ROOM_ORBIT_MAX_PITCH)
				{
					pitch = WORLD_ROOM_ORBIT_MAX_PITCH;
				}
				else if (pitch < WORLD_ROOM_ORBIT_MIN_PITCH)
				{
					pitch = WORLD_ROOM_ORBIT_MIN_PITCH;
				}
				ZoomPosition = ZoomFocus + LHPoint(cos(pitch) * cos(yaw), sin(pitch), cos(pitch) * sin(yaw)) *
				                               WORLD_ROOM_ORBIT_RADIUS;
			}
			ZoomProgress += delta_time * WORLD_ROOM_FOCUS_IN_FAST_RATE;
			if (ZoomProgress > 1.0f)
			{
				ZoomProgress = 1.0f;
			}
			if (click == WORLD_ROOM_BUTTON_MOVE && !ExitingToLand)
			{
				float land_x;
				float land_z;
				static_cast<WorldRoom*>(GGame::g_game->temple->rooms[TEMPLE_ROOM_WORLD])
					->Map->CalcPoint(ClickHitPos, &land_x, &land_z);
				float altitude = LH3DIsland::GetAltitude(LH3DMapCoords(land_x, land_z));
				float distance = sqrt(ClickHitPos.x * ClickHitPos.x + ClickHitPos.z * ClickHitPos.z);
				if (distance < WORLD_ROOM_LEAVE_CLICK_RADIUS || altitude > WORLD_ROOM_LEAVE_MIN_ALTITUDE)
				{
					Temple::ExitCameraFocus = LHPoint(land_x, altitude, land_z);
					Temple::ExitCameraPos =
						LHPoint(land_x, altitude + WORLD_ROOM_LEAVE_HEIGHT, land_z + WORLD_ROOM_LEAVE_DEPTH);
					Temple::UseExitCamera = true;
					Temple::FadeLevel = 0.0f;
					Temple::FadeTarget = 1.0f;
					Temple::FadeColour = 0xffffffffu;
					Temple::FadeCount = 0;
					if (GGame::g_game->MyInterface() != NULL)
					{
						GGame::g_game->MyInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_COMMAND_SUCCESS,
						                                             IMM_EFFECT_DONT_CHANGE);
					}
					ExitingToLand = true;
				}
			}
			break;
		default:
			break;
		}
	}

	if (Temple::FadeCount != 0 && ExitingToLand)
	{
		ExitingToLand = false;
		Temple::LeaveCitadel = 1;
	}

	float scroll_speed = 0.0f;
	if (click == 0)
	{
		if (MouseOffsetY > WORLD_ROOM_EDGE_THRESHOLD)
		{
			scroll_speed = (MouseOffsetY - WORLD_ROOM_EDGE_THRESHOLD) * -WORLD_ROOM_EDGE_SCROLL_FACTOR;
			EdgeScroll += delta_time * WORLD_ROOM_EDGE_SCROLL_RATE;
		}
		else if (MouseOffsetY < -WORLD_ROOM_EDGE_THRESHOLD)
		{
			scroll_speed = (-MouseOffsetY - WORLD_ROOM_EDGE_THRESHOLD) * WORLD_ROOM_EDGE_SCROLL_FACTOR;
			EdgeScroll += delta_time * WORLD_ROOM_EDGE_SCROLL_RATE;
		}
		else if (MouseHitType == INNER_CAMERA_HIT_NEAR)
		{
			scroll_speed = WORLD_ROOM_HOVER_SCROLL_SPEED;
			EdgeScroll += delta_time * WORLD_ROOM_HOVER_SCROLL_RATE;
			if (DistanceTarget < WORLD_ROOM_HOVER_NEAR_LIMIT)
			{
				scroll_speed = DistanceTarget * WORLD_ROOM_HOVER_NEAR_FACTOR;
			}
		}
		else
		{
			EdgeScroll = 0.0f;
		}
	}
	if (EdgeScroll > 1.0f)
	{
		EdgeScroll = 1.0f;
	}
	if (EdgeTurn > 1.0f)
	{
		EdgeTurn = 1.0f;
	}
	if (EdgeScroll < 0.0f)
	{
		EdgeScroll = 0.0f;
	}
	if (EdgeTurn < 0.0f)
	{
		EdgeTurn = 0.0f;
	}
	DistanceTarget += scroll_speed * (delta_time * WORLD_ROOM_SCROLL_SPEED * (1.0f - cos(EdgeScroll * PI_F)));
	if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
	{
		YawTarget += delta_time * WORLD_ROOM_KEY_TURN_RATE;
	}
	if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
	{
		YawTarget -= delta_time * WORLD_ROOM_KEY_TURN_RATE;
	}
	if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
	{
		DistanceTarget += delta_time * WORLD_ROOM_KEY_DISTANCE_RATE;
	}
	if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
	{
		DistanceTarget -= delta_time * WORLD_ROOM_KEY_DISTANCE_RATE;
	}
	if (DistanceTarget < 0.0f)
	{
		DistanceTarget = 0.0f;
	}
	if (DistanceTarget > WORLD_ROOM_MAX_DISTANCE)
	{
		DistanceTarget = WORLD_ROOM_MAX_DISTANCE;
	}
	SetZoomerDestination(YawZoomer, YawTarget, 0.0f, WORLD_ROOM_DISTANCE_TIME);
	SetZoomerDestination(DistanceZoomer, DistanceTarget, 0.0f, WORLD_ROOM_DISTANCE_TIME);
	float t2, t3, t4;
	if (YawZoomer.Advance(delta_time, t2, t3, t4))
	{
		const LHPoint& acceleration = YawZoomer.NonLinearAcceleration;
		YawZoomer.CurrentSpeed =
			((acceleration.y * t2 + acceleration.z * t3) + acceleration.x * YawZoomer.CurrentTime) +
			YawZoomer.StartSpeed;
		YawZoomer.CurrentValue =
			(((acceleration.z * t4 + YawZoomer.StartSpeed * YawZoomer.CurrentTime) + acceleration.y * t3) +
		     acceleration.x * t2) +
			YawZoomer.StartValue;
	}
	if (DistanceZoomer.Advance(delta_time, t2, t3, t4))
	{
		const LHPoint& acceleration = DistanceZoomer.NonLinearAcceleration;
		DistanceZoomer.CurrentSpeed =
			((acceleration.z * t3 + acceleration.x * DistanceZoomer.CurrentTime) + acceleration.y * t2) +
			DistanceZoomer.StartSpeed;
		DistanceZoomer.CurrentValue =
			(((acceleration.z * t4 + DistanceZoomer.StartSpeed * DistanceZoomer.CurrentTime) + acceleration.x * t2) +
		     acceleration.y * t3) +
			DistanceZoomer.StartValue;
	}

	PlaceCamera(this, DistanceZoomer.CurrentValue, YawZoomer.CurrentValue);
	ZoomScale.x = 0.0f;
	ZoomScale.y = 0.0f;
	if (ZoomProgress > 0.0f)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		BlendToFocus(this);
		ZoomScale.x += ZoomProgress * WORLD_ROOM_BLEND_TIME_RATE;
		ZoomScale.y += ZoomProgress * WORLD_ROOM_BLEND_TIME_RATE;
	}
	else
	{
		ZoomProgress = 0.0f;
	}

	if (PrevMouseMessage != 0 || click == 0 || door < 0 || door == WORLD_ROOM_NO_DOOR)
	{
		return;
	}
	SelectedDoor = door;
	float angle = (float)door * WORLD_ROOM_DOOR_ANGLE_STEP;
	DoorOffsets[0] = LHPoint(100.0f, 8.0f, 0.0f);
	DoorOffsets[1] = LHPoint(120.0f, 10.0f, 0.0f);
	DoorPosition = LHPoint(0.0f, 25.0f, 0.0f);
	DoorFocus = LHPoint(15.0f, 20.0f, 0.0f);
	RotateAboutHeight(DoorPosition, angle);
	RotateAboutHeight(DoorFocus, angle);
	RotateAboutHeight(DoorOffsets[0], angle);
	RotateAboutHeight(DoorOffsets[1], angle);
	NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
	switch (SelectedDoor)
	{
	case WORLD_ROOM_DOOR_CREATURE:
		TargetRoom = TEMPLE_ROOM_CREATURE;
		break;
	case WORLD_ROOM_DOOR_GAME_OPTIONS:
		TargetRoom = TEMPLE_ROOM_GAME_OPTIONS;
		break;
	case WORLD_ROOM_DOOR_UNIVERSE:
		TargetRoom = TEMPLE_ROOM_UNIVERSE;
		break;
	case WORLD_ROOM_DOOR_CREDITS:
		TargetRoom = TEMPLE_ROOM_CREDITS;
		break;
	case WORLD_ROOM_DOOR_SAVE_GAME:
		TargetRoom = TEMPLE_ROOM_SAVE_GAME;
		break;
	case WORLD_ROOM_DOOR_CHALLENGE:
		TargetRoom = TEMPLE_ROOM_CHALLENGE;
		break;
	default:
		TargetRoom = TEMPLE_ROOM_COUNT;
		break;
	}
	if (TargetRoom != TEMPLE_ROOM_COUNT)
	{
		TempleRoom* target = GGame::g_game->temple->rooms[TargetRoom];
		if (target != NULL && !target->IsAvailable())
		{
			NextState = State;
			if (GGame::g_game->temple->HelpSuppressed == 0)
			{
				GScript::StopHelpScripts();
				Temple::StartTempleScript(WORLD_ROOM_NOT_AVAILABLE_HELP);
			}
		}
	}
}
