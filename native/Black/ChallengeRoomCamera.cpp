// Native implementation of the camera the picture rooms share and of the challenge room's control tables, whose
// storage the original linked into this unit.
#include <Black/ChallengeRoom.h>
#include <Black/ChallengeRoomCamera.h>

#include <Lionhead/LH3DLib/development/LH3DCamera.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>

#define CHALLENGE_ROOM_CAMERA_DEFAULT_PITCH    0.6f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE 6.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MIN 9.0f
#define CHALLENGE_ROOM_CAMERA_DEFAULT_ZOOM_MAX 80.0f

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

// The wrappers the original gave each control: constant-index calls into the slot handlers.
template <int Index> static bool32_t PictureSet(CallbackData& data)
{
	ChallengeRoom::ChallengePicturesSet(data, Index);
	return true;
}

template <int Index> static bool32_t PictureGet(CallbackData& data)
{
	ChallengeRoom::ChallengePicturesGet(data, Index);
	return true;
}

template <int Index> static bool32_t FrameGet(CallbackData& data)
{
	data.Visible = Index < ChallengeRoom::GetNumOfChallenges();
	return true;
}

template <int Index> static bool32_t SilverFrameGet(CallbackData& data)
{
	ChallengeRoom::ChallengeFramesSilverGet(data, Index);
	return true;
}

template <int Index> static bool32_t GoldFrameGet(CallbackData& data)
{
	ChallengeRoom::ChallengeFramesGoldGet(data, Index);
	return true;
}

template <int Index> static bool32_t ButtonSet(CallbackData& data)
{
	ChallengeRoom::ChallengeButtonsSet(data, Index);
	return true;
}

template <int Index> static bool32_t ButtonGet(CallbackData& data)
{
	ChallengeRoom::ChallengeButtonsGet(data, Index);
	return true;
}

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

#define CHALLENGE_ROOM_CALLBACKS(Handler)                                                                              \
	Handler<0>, Handler<1>, Handler<2>, Handler<3>, Handler<4>, Handler<5>, Handler<6>, Handler<7>, Handler<8>,        \
		Handler<9>, Handler<10>, Handler<11>, Handler<12>, Handler<13>, Handler<14>, Handler<15>, Handler<16>,         \
		Handler<17>, Handler<18>, Handler<19>, Handler<20>

#define CHALLENGE_ROOM_REPEAT_FRAME_SET                                                                                \
	FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet,      \
		FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet, FrameSet

// BW1W120 00c25168
bool32_t (*ChallengeRoom::ControlSetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CHALLENGE_ROOM_CALLBACKS(PictureSet), //
	CHALLENGE_ROOM_REPEAT_FRAME_SET,      //
	CHALLENGE_ROOM_REPEAT_FRAME_SET,      //
	CHALLENGE_ROOM_REPEAT_FRAME_SET,      //
	CHALLENGE_ROOM_CALLBACKS(ButtonSet),  //
	ScrollSet,                            //
};

// BW1W120 00c25310
bool32_t (*ChallengeRoom::ControlGetCallbacks[CHALLENGE_ROOM_CONTROL_COUNT])(CallbackData& data) = {
	CHALLENGE_ROOM_CALLBACKS(PictureGet),     //
	CHALLENGE_ROOM_CALLBACKS(FrameGet),       //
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
