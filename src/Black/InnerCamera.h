#ifndef BW1_DECOMP_INNER_CAMERA_INCLUDED_H
#define BW1_DECOMP_INNER_CAMERA_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stddef.h> /* For NULL */
#include <stdint.h> /* For int32_t, uint32_t, uint8_t */

#include <Lionhead/LH3DLib/development/LHCoord.h> /* For struct LHCoord */
#include <Lionhead/LH3DLib/development/LHPoint.h> /* For struct LHPoint, struct Point2D */
#include <Lionhead/LH3DLib/development/Zoomer.h>  /* For struct Zoomer3d */

// Forward Declares

struct InnerRoom;
struct LH3DCamera;
struct LH3DMesh;

#define INNER_CAMERA_NEAR_CLIP 0.2f

enum INNER_CAMERA_STATE
{
	INNER_CAMERA_STATE_INTRO = 0,
	INNER_CAMERA_STATE_IDLE = 1,
	INNER_CAMERA_STATE_FREE_LOOK = 2,
	INNER_CAMERA_STATE_THROUGH_DOOR = 3,
	INNER_CAMERA_STATE_FOCUSED = 4,
};

// What the camera does once it has moved through a door; set by the rooms' cameras.
enum INNER_CAMERA_EXIT_MODE
{
	INNER_CAMERA_EXIT_MODE_NONE = 0,
	INNER_CAMERA_EXIT_MODE_TO_ROOM = 1,
	INNER_CAMERA_EXIT_MODE_TO_LAND_FROM_ROOM = 2,
	INNER_CAMERA_EXIT_MODE_FADE_TO_ROOM = 3,
};

enum INNER_CAMERA_HIT
{
	INNER_CAMERA_HIT_NONE = -1,
	INNER_CAMERA_HIT_NEAR = 1,
	INNER_CAMERA_HIT_FLOOR = 2,
	INNER_CAMERA_HIT_WALL = 3,
};

struct InnerCamera
{
	Zoomer3d    ZoomerPos;
	Zoomer3d    ZoomerFoc;
	uint32_t    State;
	uint32_t    ExitMode;
	int32_t     HighlightedDoor;
	int         TargetRoom;
	uint32_t    PreviousClick;
	uint32_t    PreviousRightHeld;
	uint32_t    ClickHitType;
	float       ClickAngle;
	float       ClickDistance;
	float       ClickHeight;
	LHPoint     ClickPoint;
	int         ClickX;
	int         ClickY;
	char        filename[0x100];
	LHPoint     IntroEndFoc;
	LHPoint     IntroEndPos;
	Zoomer3d    SnapFoc;
	Zoomer3d    SnapPos;
	uint8_t     SnapActive;
	uint8_t     IntroBlend;
	uint8_t     field_0x39a;
	uint8_t     field_0x39b;
	LHPoint     ReturnPos;
	LHPoint     ReturnFoc;
	LHPoint     ExitPos;
	LHPoint     ExitFoc;
	float       StateTime;
	float       IntroTime;
	LHPoint     current_pos;
	LHPoint     CurrentFoc;
	float       PositionBlendTime;
	float       FocusBlendTime;
	uint8_t     BlendToCurrent;
	uint8_t     field_0x3f5[0x3];
	uint32_t    MouseHitType;
	float       MouseX;
	float       MouseY;
	LHPoint     MouseHitPoint;
	float       MouseDistance;
	float       MouseAngle;
	float       MouseHeight;
	bool        MouseOnFloor;
	LHPoint     Rotation;
	LHPoint     Velocity;
	uint32_t    RequestedState;
	LH3DCamera* lh3dcamera;
	LHPoint     HitNormal;
	int32_t     FocusedSubMesh;
	float       ZoomProgress;
	LHPoint     FocusPosition;
	LHPoint     FocusTarget;

	// Override methods

	// BW1W120 00797420 BW1M119 015421d0
	virtual void ReloadCamera(char* file_name);
	// BW1W120 00796920 BW1M119 01542ac0
	virtual void PreDraw();
	// BW1W120 00797140 BW1M119 015422d0
	virtual void Init(char* param_1);
	// BW1W120 007885f0 BW1M119 0128b780
	virtual void Reinit()
	{
		if (lh3dcamera == NULL)
		{
			ReloadCamera(filename);
		}
	}
	// BW1W120 007974a0 BW1M119 01542160
	virtual void Close();
	// BW1W120 007969e0 BW1M119 01542890
	virtual uint32_t CalcDoorHit(InnerRoom* param_1, LHCoord param_2, float param_3, bool param_4);
	// BW1W120 00796b60 BW1M119 015424c0
	virtual void Update(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                    bool param_6);
	// BW1W120 00795ce0 BW1M119 01542d90
	virtual void UpdateMain(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                        bool param_6);
	// BW1W120 007965f0 BW1M119 01542be0
	virtual void UpdateState(InnerRoom* param_1, float param_2, int param_3, int param_4, const LHCoord& param_5,
	                         bool param_6);
	// BW1W120 00795570 BW1M119 01544050
	virtual void FocusOnSubMesh(LH3DMesh* param_1, int param_2, float param_3, float param_4, float param_5);
	// BW1W120 007957c0 BW1M119 01543b70
	virtual void TriggerIntro(bool param_1, Zoomer3d* param_2, Zoomer3d* param_3);
	// BW1W120 007974c0 BW1M119 015420d0
	virtual ~InnerCamera();

	// Non-virtual methods

	// BW1W120 00795980 BW1M119 015435b0
	bool RayCast(int x, int y, InnerRoom* room, float* distance, float* angle, float* height, bool* on_floor,
	             LHPoint* point);

	// Constructors

	// BW1W120 007974f0 BW1M119 01542000
	InnerCamera();
};

#endif /* BW1_DECOMP_INNER_CAMERA_INCLUDED_H */
