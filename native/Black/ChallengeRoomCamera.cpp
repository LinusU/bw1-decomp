// Native implementation of the camera the picture rooms share and of the challenge room's control tables, whose
// storage the original linked into this unit.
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
	field_0x44c = -1;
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
	if (field_0x438 != State)
	{
		if (field_0x438 == 1)
		{
			field_0x3d0 = 0.0f;
			field_0x44c = -1;
			if (State == INNER_CAMERA_STATE_FOCUSED)
			{
				Distance = CHALLENGE_ROOM_CAMERA_DEFAULT_DISTANCE;
			}
			State = 1;
		}
		else if (field_0x438 == INNER_CAMERA_STATE_FOCUSED)
		{
			State = INNER_CAMERA_STATE_FOCUSED;
		}
	}
	InnerCamera::UpdateState(param_1, param_2, param_3, param_4, param_5, param_6);
}
