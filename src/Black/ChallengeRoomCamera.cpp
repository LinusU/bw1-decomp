#include "ColourConstants.h"
#include "ChallengeRoomCamera.h"
#include <Black/ControlMap.h>
#include <Black/Game.h>
#include <Black/HelpText.h>
#include <Black/alexmfc.h>
#include <Black/Temple.h>
#include <Black/UniverseRoom.h>
#include <Lionhead/LH3DLib/development/LH3DCamera.h>

#define CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH    0.6f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE 6.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN 9.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX 80.0f
#define CHALLENGE_ROOM_CAMERA_DOOR_HIT_RANGE      87.0f
#define CHALLENGE_ROOM_CAMERA_HEADING_BLEND_TIME  0.2f
#define CHALLENGE_ROOM_CAMERA_PITCH_BLEND_TIME    0.3f
#define CHALLENGE_ROOM_CAMERA_DISTANCE_BLEND_TIME 0.15f
#define CHALLENGE_ROOM_CAMERA_ZOOM_OUT_RATE       0.7f
#define CHALLENGE_ROOM_CAMERA_FOCUS_IN_RATE       0.75f
#define CHALLENGE_ROOM_CAMERA_LOOK_NEAR_DISTANCE  9.0f
#define CHALLENGE_ROOM_CAMERA_LOOK_PITCH_PER_UNIT 0.008450705f
#define CHALLENGE_ROOM_CAMERA_LOOK_PITCH_BASE     0.2f
#define CHALLENGE_ROOM_CAMERA_FOCUSED_PITCH       0.5f
#define CHALLENGE_ROOM_CAMERA_LEAVE_FOCUS_PITCH   0.2f
#define CHALLENGE_ROOM_CAMERA_IDLE_SPIN_RATE      0.25f
#define CHALLENGE_ROOM_CAMERA_PITCH_KEY_RATE      1.85f
#define CHALLENGE_ROOM_CAMERA_ZOOM_KEY_RATE       30.0f
#define CHALLENGE_ROOM_CAMERA_DOOR_ANGLE_STEP     (PI_F / 4.0f)
#define CHALLENGE_ROOM_CAMERA_EXIT_POSITION       LHPoint(40.0f, 16.0f, 0.0f)
#define CHALLENGE_ROOM_CAMERA_EXIT_FOCUS          LHPoint(20.0f, 10.0f, 0.0f)
#define CHALLENGE_ROOM_CAMERA_SCROLL_HELP_SCRIPTS {"CitadelChallengeRoomScrollHelp", "CitadelSaveGameRoomScrollHelp"}

static void RotateAboutHeight(LHPoint& point, float angle)
{
	LHMatrix rotation;
	rotation.SetIdentity();
	rotation._11 = cosf(angle);
	rotation._13 = sinf(angle);
	rotation._31 = -sinf(angle);
	rotation._33 = cosf(angle);
	rotation.TransformPoint(point);
}

static LHPoint Lerp(const LHPoint& from, const LHPoint& to, float t)
{
	return from + (to - from) * t;
}

static float Clamp(float value, float low, float high)
{
	if (value < low)
	{
		return low;
	}
	return value > high ? high : value;
}

void ChallengeRoomCamera::Close()
{
	InnerCamera::Close();
}

// BW1W120 00785250
void ChallengeRoomCamera::Reinit()
{
	if (lh3dcamera == NULL)
	{
		ReloadCamera(filename);
	}
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	EndPosition = position;
	Heading = atan360(focus.x - position.x, focus.z - position.z) + HALF_PI_F;
	Pitch = CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH;
	Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
	field_0x558 = false;
}

// BW1W120 00785300
void ChallengeRoomCamera::Init(char* param_1)
{
	field_0x558 = false;
	InnerCamera::Init(param_1);
	FocusedSubMesh = -1;
	ZoomProgress = 0.0f;
	LHPoint position;
	LHPoint focus;
	lh3dcamera->GetCamera(NULL, lh3dcamera->Duration, &position, &focus);
	EndPosition = position;
	Heading = atan360(focus.x - position.x, focus.z - position.z) + HALF_PI_F;
	Pitch = CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH;
	Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
	ZoomMin = CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN;
	ZoomMax = CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX;
	field_0x510 = -1;
	HeadingZoomer.SetPosition(Heading);
	PitchZoomer.SetPosition(Pitch);
	DistanceZoomer.SetPosition(Distance);
}

// BW1W120 007854d0
void ChallengeRoomCamera::Update(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
                                 bool param_6)
{
	InnerCamera::Update(param_1, param_2, param_3, param_4, param_5, param_6);
}

// BW1W120 00785500
void ChallengeRoomCamera::UpdateState(InnerRoom* param_1, float param_2, int param_3, int param_4,
                                      const LHCoord& param_5, bool param_6)
{
	if (RequestedState != State)
	{
		if (RequestedState == 1)
		{
			IntroTime = 0.0f;
			FocusedSubMesh = -1;
			if (State == INNER_CAMERA_STATE_FOCUSED)
			{
				Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
			}
			State = 1;
		}
		else if (RequestedState == INNER_CAMERA_STATE_FOCUSED)
		{
			State = INNER_CAMERA_STATE_FOCUSED;
		}
	}
	InnerCamera::UpdateState(param_1, param_2, param_3, param_4, param_5, param_6);
}

// BW1W120 00785580 BW1M119 011bf2f0
void ChallengeRoomCamera::CalcPosFoc(LHPoint* position, LHPoint* focus, InnerRoom* room)
{
	float   pitch = PitchZoomer.CurrentValue;
	LHPoint near_position = Lerp(CameraPoints[0], CameraPoints[1], pitch);
	LHPoint near_focus = Lerp(CameraPoints[2], CameraPoints[3], pitch);
	RotateAboutHeight(near_position, HeadingZoomer.CurrentValue);
	RotateAboutHeight(near_focus, HeadingZoomer.CurrentValue);
	if (CameraFlag)
	{
		EndPosition.y = 0.0f;
		near_position += EndPosition;
		near_focus += EndPosition;
	}
	else
	{
		near_position += room->Position;
		near_focus += room->Position;
	}
	near_position.y += DistanceZoomer.CurrentValue;
	near_focus.y += DistanceZoomer.CurrentValue;
	if (ZoomProgress > 0.0f)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		float blend = (1.0f - cosf(ZoomProgress * PI_F)) * 0.5f;
		near_position += (FocusPosition - near_position) * blend;
		near_focus += (FocusTarget - near_focus) * blend;
	}
	else
	{
		ZoomProgress = 0.0f;
	}
	*position = near_position;
	*focus = near_focus;
}

// BW1W120 007859d0 BW1M119 011be730
void ChallengeRoomCamera::UpdateMain(InnerRoom* room, float delta_time, int click, int scroll, const LHCoord& coord,
                                     bool dragging)
{
	if (SetupBox::GetCurrentActiveBox() != NULL && GGame::g_game->GameOverStarted)
	{
		PreviousClick = 0;
		click = 0;
		TempleRoom::MouseHeld = 0;
		TempleRoom::ScrollState = 0;
	}

	uint32_t door = CalcDoorHit(room, coord, CHALLENGE_ROOM_CAMERA_DOOR_HIT_RANGE, false);
	HighlightedDoor = door == static_cast<uint32_t>(RoomType) ? door : -1;

	Pitch = Clamp(Pitch, 0.0f, 1.0f);
	Distance = Clamp(Distance, ZoomMin, ZoomMax);
	HeadingZoomer.SetDestinationWithSpeedAndTime(Heading, 0.0f, CHALLENGE_ROOM_CAMERA_HEADING_BLEND_TIME);
	PitchZoomer.SetDestinationWithSpeedAndTime(Pitch, 0.0f, CHALLENGE_ROOM_CAMERA_PITCH_BLEND_TIME);
	DistanceZoomer.SetDestinationWithSpeedAndTime(Distance, 0.0f, CHALLENGE_ROOM_CAMERA_DISTANCE_BLEND_TIME);
	HeadingZoomer.Update(delta_time);
	PitchZoomer.Update(delta_time);
	DistanceZoomer.Update(delta_time);

	IntroBlend = true;
	if (State != INNER_CAMERA_STATE_FOCUSED)
	{
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		ZoomProgress -= delta_time * CHALLENGE_ROOM_CAMERA_ZOOM_OUT_RATE;
		if (ZoomProgress <= 0.0f)
		{
			ZoomProgress = 0.0f;
		}
	}

	float look_pitch =
		(Distance - CHALLENGE_ROOM_CAMERA_LOOK_NEAR_DISTANCE) * CHALLENGE_ROOM_CAMERA_LOOK_PITCH_PER_UNIT +
		CHALLENGE_ROOM_CAMERA_LOOK_PITCH_BASE;
	float target_pitch = (SetupBox::GetCurrentActiveBox() != NULL && !CameraFlag) ? 0.0f : look_pitch;
	Pitch += (target_pitch - Pitch) * (1.0f - expf(-delta_time));
	CalcPosFoc(&IntroEndPos, &IntroEndFoc, room);

	ControlMap* controls = GGame::g_game->control_map;
	switch (State)
	{
	case INNER_CAMERA_STATE_FOCUSED:
		if (FocusedSubMesh < 0)
		{
			RequestedState = INNER_CAMERA_STATE_IDLE;
		}
		CalcPosFoc(&current_pos, &CurrentFoc, room);
		Pitch = CHALLENGE_ROOM_CAMERA_FOCUSED_PITCH;
		Distance = current_pos.y;
		ZoomProgress += delta_time * CHALLENGE_ROOM_CAMERA_FOCUS_IN_RATE;
		if (ZoomProgress > 1.0f)
		{
			ZoomProgress = 1.0f;
		}
		if (click != 0 || controls->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT) ||
		    controls->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT) ||
		    controls->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS) ||
		    controls->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
		{
			const char* scripts[] = CHALLENGE_ROOM_CAMERA_SCROLL_HELP_SCRIPTS;
			for (int script = 0; script < sizeof(scripts) / sizeof(scripts[0]); script++)
			{
				GGame::g_game->script->StopScript(const_cast<char*>(scripts[script]));
			}
			LHPoint heading = CurrentFoc - current_pos;
			RequestedState = INNER_CAMERA_STATE_IDLE;
			field_0x558 = true;
			Heading = atan360(heading.x, heading.z) + HALF_PI_F;
			Distance = ZoomMin;
			Pitch = CHALLENGE_ROOM_CAMERA_LEAVE_FOCUS_PITCH;
		}
		return;
	case INNER_CAMERA_STATE_IDLE:
		break;
	default:
		InnerCamera::UpdateMain(room, delta_time, click, scroll, coord, dragging);
		return;
	}

	if (FocusedSubMesh >= 0)
	{
		RequestedState = INNER_CAMERA_STATE_FOCUSED;
	}
	if (click != 0)
	{
		if (!field_0x558 && (ClickHitType == INNER_CAMERA_HIT_FLOOR || ClickHitType == INNER_CAMERA_HIT_WALL))
		{
			float turn = ClickAngle - MouseAngle;
			if (turn < -PI_F)
			{
				turn += 2.0f * PI_F;
			}
			if (turn > PI_F)
			{
				turn -= 2.0f * PI_F;
			}
			Heading = HeadingZoomer.CurrentValue + turn;
			Distance = ClickHeight - MouseHeight + DistanceZoomer.CurrentValue;
			ClickX = coord.x;
			ClickY = coord.y;
		}
	}
	else
	{
		field_0x558 = false;
	}

	float spin = 0.0f;
	bool  spinning = false;
	if (SetupBox::GetCurrentActiveBox() == NULL)
	{
		Temple*     temple = GGame::g_game->temple;
		TempleRoom* universe = temple->rooms[TEMPLE_ROOM_UNIVERSE];
		if (temple->ActiveRoom == universe && static_cast<UniverseRoom*>(universe)->LeaveRoom)
		{
			spin = Clamp(IntroTime, 0.0f, 1.0f);
			IntroTime += delta_time;
			spinning = true;
		}
		else
		{
			if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_LEFT))
			{
				Heading += delta_time;
			}
			if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_RIGHT))
			{
				Heading -= delta_time;
			}
			Pitch = Pitch * 2.0f - 1.0f;
			if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_FORWARDS))
			{
				Pitch -= delta_time * CHALLENGE_ROOM_CAMERA_PITCH_KEY_RATE;
				Distance -= Pitch * delta_time * CHALLENGE_ROOM_CAMERA_ZOOM_KEY_RATE;
			}
			if (controls->IsActionPerformed(BINDABLE_ACTION_MOVE_BACKWARDS))
			{
				Pitch += delta_time * CHALLENGE_ROOM_CAMERA_PITCH_KEY_RATE;
				Distance -= Pitch * delta_time * CHALLENGE_ROOM_CAMERA_ZOOM_KEY_RATE;
			}
			Pitch = Pitch * 0.5f + 0.5f;
		}
	}
	else
	{
		spin = Clamp(IntroTime, 0.0f, 1.0f);
		IntroTime += delta_time;
		spinning = !CameraFlag;
	}
	if (spinning)
	{
		Heading += spin * delta_time * CHALLENGE_ROOM_CAMERA_IDLE_SPIN_RATE;
	}

	CalcPosFoc(&current_pos, &CurrentFoc, room);
	PositionBlendTime *= ZoomProgress;
	FocusBlendTime *= ZoomProgress;

	if (PreviousClick != 0 || click == 0 || door != static_cast<uint32_t>(RoomType))
	{
		return;
	}
	if (GGame::g_game->GameOverStarted)
	{
		GGame::RequestorBox->Callback = GameOverBoxCallback;
		SetupBox::SetCurrentActiveBox(GGame::RequestorBox);
		GGame::RequestorBox->MessageBoxA(HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DIALOG_DETAIL_00),
		                                 MSGBOXSTYLE_YES_NO, 0);
		return;
	}

	field_0x510 = door;
	float angle = door * CHALLENGE_ROOM_CAMERA_DOOR_ANGLE_STEP;
	ExitPos = CHALLENGE_ROOM_CAMERA_EXIT_POSITION;
	ExitFoc = CHALLENGE_ROOM_CAMERA_EXIT_FOCUS;
	RotateAboutHeight(ExitPos, angle);
	RotateAboutHeight(ExitFoc, angle);
	ReturnPos = (ExitPos + current_pos) * 0.5f;
	ReturnFoc = (CurrentFoc + ExitFoc) * 0.5f;
	RequestedState = INNER_CAMERA_STATE_THROUGH_DOOR;
	TargetRoom = TEMPLE_ROOM_WORLD;
	ReturnPos.y = ExitPos.y;
}
