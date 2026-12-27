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

bool32_t (*ChallengeRoom::ControlSetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	ChallengeRoom::ChallengePicture1Set,        //
	ChallengeRoom::ChallengePicture2Set,        //
	ChallengeRoom::ChallengePicture3Set,        //
	ChallengeRoom::ChallengePicture4Set,        //
	ChallengeRoom::ChallengePicture5Set,        //
	ChallengeRoom::ChallengePicture6Set,        //
	ChallengeRoom::ChallengePicture7Set,        //
	ChallengeRoom::ChallengePicture8Set,        //
	ChallengeRoom::ChallengePicture9Set,        //
	ChallengeRoom::ChallengePicture10Set,       //
	ChallengeRoom::ChallengePicture11Set,       //
	ChallengeRoom::ChallengePicture12Set,       //
	ChallengeRoom::ChallengePicture13Set,       //
	ChallengeRoom::ChallengePicture14Set,       //
	ChallengeRoom::ChallengePicture15Set,       //
	ChallengeRoom::ChallengePicture16Set,       //
	ChallengeRoom::ChallengePicture17Set,       //
	ChallengeRoom::ChallengePicture18Set,       //
	ChallengeRoom::ChallengePicture19Set,       //
	ChallengeRoom::ChallengePicture20Set,       //
	ChallengeRoom::ChallengePicture21Set,       //
	ChallengeRoom::ChallengeFrame1Set,          //
	ChallengeRoom::ChallengeFrame2Set,          //
	ChallengeRoom::ChallengeFrame3Set,          //
	ChallengeRoom::ChallengeFrame4Set,          //
	ChallengeRoom::ChallengeFrame5Set,          //
	ChallengeRoom::ChallengeFrame6Set,          //
	ChallengeRoom::ChallengeFrame7Set,          //
	ChallengeRoom::ChallengeFrame8Set,          //
	ChallengeRoom::ChallengeFrame9Set,          //
	ChallengeRoom::ChallengeFrame10Set,         //
	ChallengeRoom::ChallengeFrame11Set,         //
	ChallengeRoom::ChallengeFrame12Set,         //
	ChallengeRoom::ChallengeFrame13Set,         //
	ChallengeRoom::ChallengeFrame14Set,         //
	ChallengeRoom::ChallengeFrame15Set,         //
	ChallengeRoom::ChallengeFrame16Set,         //
	ChallengeRoom::ChallengeFrame17Set,         //
	ChallengeRoom::ChallengeFrame18Set,         //
	ChallengeRoom::ChallengeFrame19Set,         //
	ChallengeRoom::ChallengeFrame20Set,         //
	ChallengeRoom::ChallengeFrame21Set,         //
	ChallengeRoom::ChallengeFrameSilver1Set,    //
	ChallengeRoom::ChallengeFrameSilver2Set,    //
	ChallengeRoom::ChallengeFrameSilver3Set,    //
	ChallengeRoom::ChallengeFrameSilver4Set,    //
	ChallengeRoom::ChallengeFrameSilver5Set,    //
	ChallengeRoom::ChallengeFrameSilver6Set,    //
	ChallengeRoom::ChallengeFrameSilver7Set,    //
	ChallengeRoom::ChallengeFrameSilver8Set,    //
	ChallengeRoom::ChallengeFrameSilver9Set,    //
	ChallengeRoom::ChallengeFrameSilver10Set,   //
	ChallengeRoom::ChallengeFrameSilver11Set,   //
	ChallengeRoom::ChallengeFrameSilver12Set,   //
	ChallengeRoom::ChallengeFrameSilver13Set,   //
	ChallengeRoom::ChallengeFrameSilver14Set,   //
	ChallengeRoom::ChallengeFrameSilver15Set,   //
	ChallengeRoom::ChallengeFrameSilver16Set,   //
	ChallengeRoom::ChallengeFrameSilver17Set,   //
	ChallengeRoom::ChallengeFrameSilver18Set,   //
	ChallengeRoom::ChallengeFrameSilver19Set,   //
	ChallengeRoom::ChallengeFrameSilver20Set,   //
	ChallengeRoom::ChallengeFrameSilver21Set,   //
	ChallengeRoom::ChallengeFrameGold1Set,      //
	ChallengeRoom::ChallengeFrameGold2Set,      //
	ChallengeRoom::ChallengeFrameGold3Set,      //
	ChallengeRoom::ChallengeFrameGold4Set,      //
	ChallengeRoom::ChallengeFrameGold5Set,      //
	ChallengeRoom::ChallengeFrameGold6Set,      //
	ChallengeRoom::ChallengeFrameGold7Set,      //
	ChallengeRoom::ChallengeFrameGold8Set,      //
	ChallengeRoom::ChallengeFrameGold9Set,      //
	ChallengeRoom::ChallengeFrameGold10Set,     //
	ChallengeRoom::ChallengeFrameGold11Set,     //
	ChallengeRoom::ChallengeFrameGold12Set,     //
	ChallengeRoom::ChallengeFrameGold13Set,     //
	ChallengeRoom::ChallengeFrameGold14Set,     //
	ChallengeRoom::ChallengeFrameGold15Set,     //
	ChallengeRoom::ChallengeFrameGold16Set,     //
	ChallengeRoom::ChallengeFrameGold17Set,     //
	ChallengeRoom::ChallengeFrameGold18Set,     //
	ChallengeRoom::ChallengeFrameGold19Set,     //
	ChallengeRoom::ChallengeFrameGold20Set,     //
	ChallengeRoom::ChallengeFrameGold21Set,     //
	ChallengeRoom::ChallengePictureButton1Set,  //
	ChallengeRoom::ChallengePictureButton2Set,  //
	ChallengeRoom::ChallengePictureButton3Set,  //
	ChallengeRoom::ChallengePictureButton4Set,  //
	ChallengeRoom::ChallengePictureButton5Set,  //
	ChallengeRoom::ChallengePictureButton6Set,  //
	ChallengeRoom::ChallengePictureButton7Set,  //
	ChallengeRoom::ChallengePictureButton8Set,  //
	ChallengeRoom::ChallengePictureButton9Set,  //
	ChallengeRoom::ChallengePictureButton10Set, //
	ChallengeRoom::ChallengePictureButton11Set, //
	ChallengeRoom::ChallengePictureButton12Set, //
	ChallengeRoom::ChallengePictureButton13Set, //
	ChallengeRoom::ChallengePictureButton14Set, //
	ChallengeRoom::ChallengePictureButton15Set, //
	ChallengeRoom::ChallengePictureButton16Set, //
	ChallengeRoom::ChallengePictureButton17Set, //
	ChallengeRoom::ChallengePictureButton18Set, //
	ChallengeRoom::ChallengePictureButton19Set, //
	ChallengeRoom::ChallengePictureButton20Set, //
	ChallengeRoom::ChallengePictureButton21Set, //
	ChallengeRoom::ChallengeScrollSet,          //
};

bool32_t (*ChallengeRoom::ControlGetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	ChallengeRoom::ChallengePicture1Get,        //
	ChallengeRoom::ChallengePicture2Get,        //
	ChallengeRoom::ChallengePicture3Get,        //
	ChallengeRoom::ChallengePicture4Get,        //
	ChallengeRoom::ChallengePicture5Get,        //
	ChallengeRoom::ChallengePicture6Get,        //
	ChallengeRoom::ChallengePicture7Get,        //
	ChallengeRoom::ChallengePicture8Get,        //
	ChallengeRoom::ChallengePicture9Get,        //
	ChallengeRoom::ChallengePicture10Get,       //
	ChallengeRoom::ChallengePicture11Get,       //
	ChallengeRoom::ChallengePicture12Get,       //
	ChallengeRoom::ChallengePicture13Get,       //
	ChallengeRoom::ChallengePicture14Get,       //
	ChallengeRoom::ChallengePicture15Get,       //
	ChallengeRoom::ChallengePicture16Get,       //
	ChallengeRoom::ChallengePicture17Get,       //
	ChallengeRoom::ChallengePicture18Get,       //
	ChallengeRoom::ChallengePicture19Get,       //
	ChallengeRoom::ChallengePicture20Get,       //
	ChallengeRoom::ChallengePicture21Get,       //
	ChallengeRoom::ChallengeFrame1Get,          //
	ChallengeRoom::ChallengeFrame2Get,          //
	ChallengeRoom::ChallengeFrame3Get,          //
	ChallengeRoom::ChallengeFrame4Get,          //
	ChallengeRoom::ChallengeFrame5Get,          //
	ChallengeRoom::ChallengeFrame6Get,          //
	ChallengeRoom::ChallengeFrame7Get,          //
	ChallengeRoom::ChallengeFrame8Get,          //
	ChallengeRoom::ChallengeFrame9Get,          //
	ChallengeRoom::ChallengeFrame10Get,         //
	ChallengeRoom::ChallengeFrame11Get,         //
	ChallengeRoom::ChallengeFrame12Get,         //
	ChallengeRoom::ChallengeFrame13Get,         //
	ChallengeRoom::ChallengeFrame14Get,         //
	ChallengeRoom::ChallengeFrame15Get,         //
	ChallengeRoom::ChallengeFrame16Get,         //
	ChallengeRoom::ChallengeFrame17Get,         //
	ChallengeRoom::ChallengeFrame18Get,         //
	ChallengeRoom::ChallengeFrame19Get,         //
	ChallengeRoom::ChallengeFrame20Get,         //
	ChallengeRoom::ChallengeFrame21Get,         //
	ChallengeRoom::ChallengeFrameSilver1Get,    //
	ChallengeRoom::ChallengeFrameSilver2Get,    //
	ChallengeRoom::ChallengeFrameSilver3Get,    //
	ChallengeRoom::ChallengeFrameSilver4Get,    //
	ChallengeRoom::ChallengeFrameSilver5Get,    //
	ChallengeRoom::ChallengeFrameSilver6Get,    //
	ChallengeRoom::ChallengeFrameSilver7Get,    //
	ChallengeRoom::ChallengeFrameSilver8Get,    //
	ChallengeRoom::ChallengeFrameSilver9Get,    //
	ChallengeRoom::ChallengeFrameSilver10Get,   //
	ChallengeRoom::ChallengeFrameSilver11Get,   //
	ChallengeRoom::ChallengeFrameSilver12Get,   //
	ChallengeRoom::ChallengeFrameSilver13Get,   //
	ChallengeRoom::ChallengeFrameSilver14Get,   //
	ChallengeRoom::ChallengeFrameSilver15Get,   //
	ChallengeRoom::ChallengeFrameSilver16Get,   //
	ChallengeRoom::ChallengeFrameSilver17Get,   //
	ChallengeRoom::ChallengeFrameSilver18Get,   //
	ChallengeRoom::ChallengeFrameSilver19Get,   //
	ChallengeRoom::ChallengeFrameSilver20Get,   //
	ChallengeRoom::ChallengeFrameSilver21Get,   //
	ChallengeRoom::ChallengeFrameGold1Get,      //
	ChallengeRoom::ChallengeFrameGold2Get,      //
	ChallengeRoom::ChallengeFrameGold3Get,      //
	ChallengeRoom::ChallengeFrameGold4Get,      //
	ChallengeRoom::ChallengeFrameGold5Get,      //
	ChallengeRoom::ChallengeFrameGold6Get,      //
	ChallengeRoom::ChallengeFrameGold7Get,      //
	ChallengeRoom::ChallengeFrameGold8Get,      //
	ChallengeRoom::ChallengeFrameGold9Get,      //
	ChallengeRoom::ChallengeFrameGold10Get,     //
	ChallengeRoom::ChallengeFrameGold11Get,     //
	ChallengeRoom::ChallengeFrameGold12Get,     //
	ChallengeRoom::ChallengeFrameGold13Get,     //
	ChallengeRoom::ChallengeFrameGold14Get,     //
	ChallengeRoom::ChallengeFrameGold15Get,     //
	ChallengeRoom::ChallengeFrameGold16Get,     //
	ChallengeRoom::ChallengeFrameGold17Get,     //
	ChallengeRoom::ChallengeFrameGold18Get,     //
	ChallengeRoom::ChallengeFrameGold19Get,     //
	ChallengeRoom::ChallengeFrameGold20Get,     //
	ChallengeRoom::ChallengeFrameGold21Get,     //
	ChallengeRoom::ChallengePictureButton1Get,  //
	ChallengeRoom::ChallengePictureButton2Get,  //
	ChallengeRoom::ChallengePictureButton3Get,  //
	ChallengeRoom::ChallengePictureButton4Get,  //
	ChallengeRoom::ChallengePictureButton5Get,  //
	ChallengeRoom::ChallengePictureButton6Get,  //
	ChallengeRoom::ChallengePictureButton7Get,  //
	ChallengeRoom::ChallengePictureButton8Get,  //
	ChallengeRoom::ChallengePictureButton9Get,  //
	ChallengeRoom::ChallengePictureButton10Get, //
	ChallengeRoom::ChallengePictureButton11Get, //
	ChallengeRoom::ChallengePictureButton12Get, //
	ChallengeRoom::ChallengePictureButton13Get, //
	ChallengeRoom::ChallengePictureButton14Get, //
	ChallengeRoom::ChallengePictureButton15Get, //
	ChallengeRoom::ChallengePictureButton16Get, //
	ChallengeRoom::ChallengePictureButton17Get, //
	ChallengeRoom::ChallengePictureButton18Get, //
	ChallengeRoom::ChallengePictureButton19Get, //
	ChallengeRoom::ChallengePictureButton20Get, //
	ChallengeRoom::ChallengePictureButton21Get, //
	ChallengeRoom::ChallengeScrollGet,          //
};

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

// The duration must not be a constant in here: its factors would then be computed with more precision.
// BW1W120 inlined BW1M119 inlined
static void SetZoomerDestination(Zoomer& zoomer, float destination, float speed, float time)
{
	zoomer.SetDestinationWithSpeedAndTime(destination, speed, time);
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
	SetZoomerDestination(HeadingZoomer, Heading, 0.0f, CHALLENGE_ROOM_CAMERA_HEADING_BLEND_TIME);
	SetZoomerDestination(PitchZoomer, Pitch, 0.0f, CHALLENGE_ROOM_CAMERA_PITCH_BLEND_TIME);
	SetZoomerDestination(DistanceZoomer, Distance, 0.0f, CHALLENGE_ROOM_CAMERA_DISTANCE_BLEND_TIME);
	float t2, t3, t4;
	if (HeadingZoomer.Advance(delta_time, t2, t3, t4))
	{
		const LHPoint& acceleration = HeadingZoomer.NonLinearAcceleration;
		HeadingZoomer.CurrentSpeed =
			(acceleration.z * t3 + (acceleration.y * t2 + acceleration.x * HeadingZoomer.CurrentTime)) +
			HeadingZoomer.StartSpeed;
		HeadingZoomer.CurrentValue =
			(((acceleration.z * t4 + acceleration.y * t3) + HeadingZoomer.StartSpeed * HeadingZoomer.CurrentTime) +
		     acceleration.x * t2) +
			HeadingZoomer.StartValue;
	}
	if (PitchZoomer.Advance(delta_time, t2, t3, t4))
	{
		const LHPoint& acceleration = PitchZoomer.NonLinearAcceleration;
		PitchZoomer.CurrentSpeed =
			((acceleration.z * t3 + acceleration.x * PitchZoomer.CurrentTime) + acceleration.y * t2) +
			PitchZoomer.StartSpeed;
		PitchZoomer.CurrentValue =
			(((acceleration.z * t4 + acceleration.x * t2) + PitchZoomer.StartSpeed * PitchZoomer.CurrentTime) +
		     acceleration.y * t3) +
			PitchZoomer.StartValue;
	}
	if (DistanceZoomer.Advance(delta_time, t2, t3, t4))
	{
		const LHPoint& acceleration = DistanceZoomer.NonLinearAcceleration;
		DistanceZoomer.CurrentSpeed =
			((acceleration.z * t3 + acceleration.y * t2) + acceleration.x * DistanceZoomer.CurrentTime) +
			DistanceZoomer.StartSpeed;
		DistanceZoomer.CurrentValue =
			(((acceleration.z * t4 + DistanceZoomer.StartSpeed * DistanceZoomer.CurrentTime) + acceleration.y * t3) +
		     acceleration.x * t2) +
			DistanceZoomer.StartValue;
	}

	CameraCaptured = true;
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
	DoorPosition = (DoorOffsets[0] + current_pos) * 0.5f;
	DoorFocus = (CurrentFoc + DoorOffsets[1]) * 0.5f;
	NextState = INNER_CAMERA_STATE_THROUGH_DOOR;
	TargetRoom = TEMPLE_ROOM_WORLD;
	DoorPosition.y = DoorOffsets[0].y;
}
