#ifndef BW1_DECOMP_CAMERA_MODE_CANNON_INCLUDED_H
#define BW1_DECOMP_CAMERA_MODE_CANNON_INCLUDED_H

#ifdef VERSION_BW1WCI

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t */

#include "CameraMode.h" /* For class CameraMode */

#define CANNON_CAMERA_MOUSE_SPEED    0.001f
#define CANNON_CAMERA_KEY_SPEED      400.0f
#define CANNON_CAMERA_KEY_PITCH      0.0011f
#define CANNON_CAMERA_KEY_HEADING    0.0021f
#define CANNON_CAMERA_FOCUS_DISTANCE 20.0f
#define CANNON_CAMERA_FOCUS_TIME     0.5f

#define CANNON_SIGHT_TEXTURE_PATH   "data\\textures\\cannon.raw"
#define CANNON_SIGHT_SEGMENTS       32
#define CANNON_SIGHT_MIN_ALPHA      0.01f
#define CANNON_SIGHT_DISTANCE       100.0f
#define CANNON_SIGHT_HALF_THICKNESS 16
#define CANNON_SIGHT_SCALE_ASPECT   12
#define CANNON_SIGHT_DIRECTIONS     4
#define CANNON_SIGHT_ROW_HEIGHT     0.125f
#define CANNON_STRENGTH_LEFT        5
#define CANNON_STRENGTH_TURNS       3

class GCamera;

class CameraModeCannon : public CameraMode
{
public:
	// BW1WCI 00cced00 BW1MCI119 01c59a3c
	static float CannonAlpha;
	// BW1WCI 00cced04 BW1MCI119 01c59a38
	static float CannonSize;
	// BW1WCI 00cced08 BW1MCI119 01c59a34
	static float CannonStrength;

	float MinHeading;
	float MaxHeading;
	float MinPitch;
	float MaxPitch;
	float InitialHeading;
	float Heading;
	float Pitch;
	float KeyMoveX;
	float KeyMoveY;

	// BW1WCI 00450300 BW1MCI119 0162f580
	CameraModeCannon(GCamera* camera, float min_pitch, float max_pitch, float min_heading, float max_heading);

	// BW1WCI 00450530 BW1MCI119 0162d9e0
	virtual bool32_t IsStillValid() { return true; }
	// BW1WCI 00450540 BW1MCI119 0162da20
	virtual bool32_t CanExit() { return true; }
	// BW1WCI 00450550 BW1MCI119 0162da60
	virtual bool32_t CanPlayerGestureWhenCameraMoving() { return false; }
	// BW1WCI 00450560 BW1MCI119 0162dac0
	virtual bool32_t CanSaveGameInThisMode() { return false; }
	// BW1WCI 00450570 BW1MCI119 0162db10
	virtual bool32_t IsScriptedMode() { return true; }
	// BW1WCI 00450580 BW1MCI119 0162db50
	virtual bool32_t IsCameraModeCannon() { return false; }
	// BW1WCI 00450590 BW1MCI119 0162dba0
	virtual const char* GetDebugName() { return "Cannon Mode"; }
	// BW1WCI 004505a0 BW1MCI119 0162dbe0
	virtual ~CameraModeCannon() {}
	// BW1WCI 00450660 BW1MCI119 0162f320
	virtual void Update();
	// BW1WCI 004509a0 BW1MCI119 0162f1a0
	virtual void ProcessKeyMovement(uint16_t key);

	// BW1WCI 00450a80 BW1MCI119 0162dc70
	static void DrawCannonOnScreen();
};
static_assert(sizeof(CameraModeCannon) == 0x2c, "Data type is of wrong size");

#endif
#endif /* BW1_DECOMP_CAMERA_MODE_CANNON_INCLUDED_H */
