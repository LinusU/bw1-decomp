#include "ColourConstants.h"
#include "ChallengeRoomCamera.h"
#include <Black/ControlMap.h>
#include <Black/Game.h>
#include <Black/HelpText.h>
#include <Black/alexmfc.h>
#include <Black/Temple.h>
#include <Black/UniverseRoom.h>
#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include "ChallengeRoom.h"

// The wrappers the original gave each control: constant-index calls into the slot handlers.
#define CHALLENGE_ROOM_SLOT_CALLBACKS(Slot)                                                                            \
	static bool32_t PictureSet##Slot(CallbackData& data)                                                               \
	{                                                                                                                  \
		ChallengeRoom::ChallengePicturesSet(data, Slot);                                                               \
		return true;                                                                                                   \
	}                                                                                                                  \
	static bool32_t PictureGet##Slot(CallbackData& data)                                                               \
	{                                                                                                                  \
		ChallengeRoom::ChallengePicturesGet(data, Slot);                                                               \
		return true;                                                                                                   \
	}                                                                                                                  \
	static bool32_t BronzeFrameGet##Slot(CallbackData& data)                                                           \
	{                                                                                                                  \
		BronzeFrameGet(data, Slot);                                                                                    \
		return true;                                                                                                   \
	}                                                                                                                  \
	static bool32_t SilverFrameGet##Slot(CallbackData& data)                                                           \
	{                                                                                                                  \
		ChallengeRoom::ChallengeFramesSilverGet(data, Slot);                                                           \
		return true;                                                                                                   \
	}                                                                                                                  \
	static bool32_t GoldFrameGet##Slot(CallbackData& data)                                                             \
	{                                                                                                                  \
		ChallengeRoom::ChallengeFramesGoldGet(data, Slot);                                                             \
		return true;                                                                                                   \
	}                                                                                                                  \
	static bool32_t ButtonSet##Slot(CallbackData& data)                                                                \
	{                                                                                                                  \
		ChallengeRoom::ChallengeButtonsSet(data, Slot);                                                                \
		return true;                                                                                                   \
	}                                                                                                                  \
	static bool32_t ButtonGet##Slot(CallbackData& data)                                                                \
	{                                                                                                                  \
		ChallengeRoom::ChallengeButtonsGet(data, Slot);                                                                \
		return true;                                                                                                   \
	}

// A bronze frame shows where no challenge picture is.
static void BronzeFrameGet(CallbackData& data, unsigned long index)
{
	data.Visible = index >= ChallengeRoom::Challenges.count;
}

// The frames have no set handler.
static bool32_t FrameSet(CallbackData& data)
{
	return true;
}

static bool32_t ScrollSet(CallbackData& data)
{
	ChallengeRoom::ChallengeScrollSet(data);
	return true;
}

static bool32_t ScrollGet(CallbackData& data)
{
	ChallengeRoom::ChallengeScrollGet(data);
	return true;
}

CHALLENGE_ROOM_SLOT_CALLBACKS(0)
CHALLENGE_ROOM_SLOT_CALLBACKS(1)
CHALLENGE_ROOM_SLOT_CALLBACKS(2)
CHALLENGE_ROOM_SLOT_CALLBACKS(3)
CHALLENGE_ROOM_SLOT_CALLBACKS(4)
CHALLENGE_ROOM_SLOT_CALLBACKS(5)
CHALLENGE_ROOM_SLOT_CALLBACKS(6)
CHALLENGE_ROOM_SLOT_CALLBACKS(7)
CHALLENGE_ROOM_SLOT_CALLBACKS(8)
CHALLENGE_ROOM_SLOT_CALLBACKS(9)
CHALLENGE_ROOM_SLOT_CALLBACKS(10)
CHALLENGE_ROOM_SLOT_CALLBACKS(11)
CHALLENGE_ROOM_SLOT_CALLBACKS(12)
CHALLENGE_ROOM_SLOT_CALLBACKS(13)
CHALLENGE_ROOM_SLOT_CALLBACKS(14)
CHALLENGE_ROOM_SLOT_CALLBACKS(15)
CHALLENGE_ROOM_SLOT_CALLBACKS(16)
CHALLENGE_ROOM_SLOT_CALLBACKS(17)
CHALLENGE_ROOM_SLOT_CALLBACKS(18)
CHALLENGE_ROOM_SLOT_CALLBACKS(19)
CHALLENGE_ROOM_SLOT_CALLBACKS(20)

#define CHALLENGE_ROOM_CALLBACKS(Handler)                                                                              \
	Handler##0, Handler##1, Handler##2, Handler##3, Handler##4, Handler##5, Handler##6, Handler##7, Handler##8,        \
		Handler##9, Handler##10, Handler##11, Handler##12, Handler##13, Handler##14, Handler##15, Handler##16,         \
		Handler##17, Handler##18, Handler##19, Handler##20

#define CHALLENGE_ROOM_FRAME_SETS                                                                                      \
	FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet,      \
		FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet

// BW1W120 00c25168
bool32_t (*ChallengeRoom::ControlSetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CHALLENGE_ROOM_CALLBACKS(PictureSet), //
	CHALLENGE_ROOM_FRAME_SETS,            //
	CHALLENGE_ROOM_FRAME_SETS,            //
	CHALLENGE_ROOM_FRAME_SETS,            //
	CHALLENGE_ROOM_CALLBACKS(ButtonSet),  //
	ScrollSet,                            //
};

// BW1W120 00c25310
bool32_t (*ChallengeRoom::ControlGetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CHALLENGE_ROOM_CALLBACKS(PictureGet),     //
	CHALLENGE_ROOM_CALLBACKS(BronzeFrameGet), //
	CHALLENGE_ROOM_CALLBACKS(SilverFrameGet), //
	CHALLENGE_ROOM_CALLBACKS(GoldFrameGet),   //
	CHALLENGE_ROOM_CALLBACKS(ButtonGet),      //
	ScrollGet,                                //
};

// BW1W120 00c254b8
ControlDescriptionData ChallengeRoom::Controls[CHALLENGE_ROOM_CONTROL_COUNT] = {
	{"LH_Picture_Challenge_01"},      //
	{"LH_Picture_Challenge_02"},      //
	{"LH_Picture_Challenge_03"},      //
	{"LH_Picture_Challenge_04"},      //
	{"LH_Picture_Challenge_05"},      //
	{"LH_Picture_Challenge_06"},      //
	{"LH_Picture_Challenge_07"},      //
	{"LH_Picture_Challenge_08"},      //
	{"LH_Picture_Challenge_09"},      //
	{"LH_Picture_Challenge_10"},      //
	{"LH_Picture_Challenge_11"},      //
	{"LH_Picture_Challenge_12"},      //
	{"LH_Picture_Challenge_13"},      //
	{"LH_Picture_Challenge_14"},      //
	{"LH_Picture_Challenge_15"},      //
	{"LH_Picture_Challenge_16"},      //
	{"LH_Picture_Challenge_17"},      //
	{"LH_Picture_Challenge_18"},      //
	{"LH_Picture_Challenge_19"},      //
	{"LH_Picture_Challenge_20"},      //
	{"LH_Picture_Challenge_21"},      //
	{"LH_FRAME_CHALLENGE_01"},        //
	{"LH_FRAME_CHALLENGE_02"},        //
	{"LH_FRAME_CHALLENGE_03"},        //
	{"LH_FRAME_CHALLENGE_04"},        //
	{"LH_FRAME_CHALLENGE_05"},        //
	{"LH_FRAME_CHALLENGE_06"},        //
	{"LH_FRAME_CHALLENGE_07"},        //
	{"LH_FRAME_CHALLENGE_08"},        //
	{"LH_FRAME_CHALLENGE_09"},        //
	{"LH_FRAME_CHALLENGE_10"},        //
	{"LH_FRAME_CHALLENGE_11"},        //
	{"LH_FRAME_CHALLENGE_12"},        //
	{"LH_FRAME_CHALLENGE_13"},        //
	{"LH_FRAME_CHALLENGE_14"},        //
	{"LH_FRAME_CHALLENGE_15"},        //
	{"LH_FRAME_CHALLENGE_16"},        //
	{"LH_FRAME_CHALLENGE_17"},        //
	{"LH_FRAME_CHALLENGE_18"},        //
	{"LH_FRAME_CHALLENGE_19"},        //
	{"LH_FRAME_CHALLENGE_20"},        //
	{"LH_FRAME_CHALLENGE_21"},        //
	{"LH_FRAME_CHALLENGE_SILVER_01"}, //
	{"LH_FRAME_CHALLENGE_SILVER_02"}, //
	{"LH_FRAME_CHALLENGE_SILVER_03"}, //
	{"LH_FRAME_CHALLENGE_SILVER_04"}, //
	{"LH_FRAME_CHALLENGE_SILVER_05"}, //
	{"LH_FRAME_CHALLENGE_SILVER_06"}, //
	{"LH_FRAME_CHALLENGE_SILVER_07"}, //
	{"LH_FRAME_CHALLENGE_SILVER_08"}, //
	{"LH_FRAME_CHALLENGE_SILVER_09"}, //
	{"LH_FRAME_CHALLENGE_SILVER_10"}, //
	{"LH_FRAME_CHALLENGE_SILVER_11"}, //
	{"LH_FRAME_CHALLENGE_SILVER_12"}, //
	{"LH_FRAME_CHALLENGE_SILVER_13"}, //
	{"LH_FRAME_CHALLENGE_SILVER_14"}, //
	{"LH_FRAME_CHALLENGE_SILVER_15"}, //
	{"LH_FRAME_CHALLENGE_SILVER_16"}, //
	{"LH_FRAME_CHALLENGE_SILVER_17"}, //
	{"LH_FRAME_CHALLENGE_SILVER_18"}, //
	{"LH_FRAME_CHALLENGE_SILVER_19"}, //
	{"LH_FRAME_CHALLENGE_SILVER_20"}, //
	{"LH_FRAME_CHALLENGE_SILVER_21"}, //
	{"LH_FRAME_CHALLENGE_GOLD_01"},   //
	{"LH_FRAME_CHALLENGE_GOLD_02"},   //
	{"LH_FRAME_CHALLENGE_GOLD_03"},   //
	{"LH_FRAME_CHALLENGE_GOLD_04"},   //
	{"LH_FRAME_CHALLENGE_GOLD_05"},   //
	{"LH_FRAME_CHALLENGE_GOLD_06"},   //
	{"LH_FRAME_CHALLENGE_GOLD_07"},   //
	{"LH_FRAME_CHALLENGE_GOLD_08"},   //
	{"LH_FRAME_CHALLENGE_GOLD_09"},   //
	{"LH_FRAME_CHALLENGE_GOLD_10"},   //
	{"LH_FRAME_CHALLENGE_GOLD_11"},   //
	{"LH_FRAME_CHALLENGE_GOLD_12"},   //
	{"LH_FRAME_CHALLENGE_GOLD_13"},   //
	{"LH_FRAME_CHALLENGE_GOLD_14"},   //
	{"LH_FRAME_CHALLENGE_GOLD_15"},   //
	{"LH_FRAME_CHALLENGE_GOLD_16"},   //
	{"LH_FRAME_CHALLENGE_GOLD_17"},   //
	{"LH_FRAME_CHALLENGE_GOLD_18"},   //
	{"LH_FRAME_CHALLENGE_GOLD_19"},   //
	{"LH_FRAME_CHALLENGE_GOLD_20"},   //
	{"LH_FRAME_CHALLENGE_GOLD_21"},   //
	{"LH_Button_Challenge_01"},       //
	{"LH_Button_Challenge_02"},       //
	{"LH_Button_Challenge_03"},       //
	{"LH_Button_Challenge_04"},       //
	{"LH_Button_Challenge_05"},       //
	{"LH_Button_Challenge_06"},       //
	{"LH_Button_Challenge_07"},       //
	{"LH_Button_Challenge_08"},       //
	{"LH_Button_Challenge_09"},       //
	{"LH_Button_Challenge_10"},       //
	{"LH_Button_Challenge_11"},       //
	{"LH_Button_Challenge_12"},       //
	{"LH_Button_Challenge_13"},       //
	{"LH_Button_Challenge_14"},       //
	{"LH_Button_Challenge_15"},       //
	{"LH_Button_Challenge_16"},       //
	{"LH_Button_Challenge_17"},       //
	{"LH_Button_Challenge_18"},       //
	{"LH_Button_Challenge_19"},       //
	{"LH_Button_Challenge_20"},       //
	{"LH_Button_Challenge_21"},       //
	{"LH_Scroll_Challenge"},          //
};

#define CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH       0.6f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE    6.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN    9.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX    80.0f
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
	ClickedDoor = -1;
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
	if (NextState != State)
	{
		if (NextState == 1)
		{
			IntroTime = 0.0f;
			ClickedDoor = -1;
			if (State == INNER_CAMERA_STATE_FOCUSED)
			{
				Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
			}
			State = 1;
		}
		else if (NextState == INNER_CAMERA_STATE_FOCUSED)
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
	LHPoint near_position = Lerp(Points[0], Points[1], pitch);
	LHPoint near_focus = Lerp(Points[2], Points[3], pitch);
	RotateAboutHeight(near_position, HeadingZoomer.CurrentValue);
	RotateAboutHeight(near_focus, HeadingZoomer.CurrentValue);
	if (Flag)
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
		near_position += (ZoomPosition - near_position) * blend;
		near_focus += (ZoomFocus - near_focus) * blend;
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
		PrevMouseMessage = 0;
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

	BlendToCameraPosition = true;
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
	float target_pitch = (SetupBox::GetCurrentActiveBox() != NULL && !Flag) ? 0.0f : look_pitch;
	Pitch += (target_pitch - Pitch) * (1.0f - expf(-delta_time));
	CalcPosFoc(&CameraPosition, &CameraFocus, room);

	ControlMap* controls = GGame::g_game->control_map;
	switch (State)
	{
	case INNER_CAMERA_STATE_FOCUSED:
		if (ClickedDoor < 0)
		{
			NextState = INNER_CAMERA_STATE_FREE;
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
			NextState = INNER_CAMERA_STATE_FREE;
			field_0x558 = true;
			Heading = atan360(heading.x, heading.z) + HALF_PI_F;
			Distance = ZoomMin;
			Pitch = CHALLENGE_ROOM_CAMERA_LEAVE_FOCUS_PITCH;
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
		if (!field_0x558 && (ClickHitType == INNER_CAMERA_HIT_FLOOR || ClickHitType == INNER_CAMERA_HIT_WALL))
		{
			float turn = ClickHitAngle - MouseHitAngle;
			if (turn < -PI_F)
			{
				turn += 2.0f * PI_F;
			}
			if (turn > PI_F)
			{
				turn -= 2.0f * PI_F;
			}
			Heading = HeadingZoomer.CurrentValue + turn;
			Distance = ClickHitHeight - MouseHitHeight + DistanceZoomer.CurrentValue;
			LastCoordX = coord.x;
			LastCoordY = coord.y;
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
		if (temple->ActiveRoom == universe && static_cast<UniverseRoom*>(universe)->ShowHelpText)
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
		spinning = !Flag;
	}
	if (spinning)
	{
		Heading += spin * delta_time * CHALLENGE_ROOM_CAMERA_IDLE_SPIN_RATE;
	}

	CalcPosFoc(&current_pos, &CurrentFoc, room);
	ZoomScale.x *= ZoomProgress;
	ZoomScale.y *= ZoomProgress;

	if (PrevMouseMessage != 0 || click == 0 || door != static_cast<uint32_t>(RoomType))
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
	DoorOffsets[0] = CHALLENGE_ROOM_CAMERA_EXIT_POSITION;
	DoorOffsets[1] = CHALLENGE_ROOM_CAMERA_EXIT_FOCUS;
	RotateAboutHeight(DoorOffsets[0], angle);
	RotateAboutHeight(DoorOffsets[1], angle);
	Pos0x39c = (DoorOffsets[0] + current_pos) * 0.5f;
	Foc0x3a8 = (CurrentFoc + DoorOffsets[1]) * 0.5f;
	NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
	TargetRoom = TEMPLE_ROOM_WORLD;
	Pos0x39c.y = DoorOffsets[0].y;
}
