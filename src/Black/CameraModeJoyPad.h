#ifndef BW1_DECOMP_CAMERA_MODE_JOYPAD_INCLUDED_H
#define BW1_DECOMP_CAMERA_MODE_JOYPAD_INCLUDED_H

#ifdef VERSION_BW1WCI

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint16_t */

#include <Lionhead/LH3DLib/development/LH3DMath.h> /* For PI_F */

#include "CameraMode.h"
#include "GameThingWithPos.h"

class GCamera;
class GameOSFile;

#define JOYPAD_CAMERA_DISTANCE    50.0f
#define JOYPAD_CAMERA_PITCH       (PI_F / 6.0f)
#define JOYPAD_CAMERA_TIME        1.0f
#define JOYPAD_CAMERA_HEAD_BUTTON 1

class CameraModeJoyPad : public CameraMode
{
public:
	GameThingWithPos* Target;

	// BW1WCI 004566a0 BW1MCI119 null
	virtual bool32_t IsStillValid() { return Target && Target->IsAvailable(); }
	// BW1WCI 004566c0 BW1MCI119 null
	virtual int GetSaveID() { return 74; }
	// BW1WCI 004566d0 BW1MCI119 null
	virtual const char* GetDebugName() { return "JoyPad"; }
	// BW1WCI 004566e0 BW1MCI119 null
	virtual bool32_t CanPlayerGestureWhenCameraMoving() { return true; }
	// BW1WCI 004566f0 BW1MCI119 null
	virtual long GetComputerPlayerFocus() { return -1; }
	// BW1WCI 00456700 BW1MCI119 null
	virtual long GetComputerPlayerFollow() { return -1; }
	// BW1WCI 00456710 BW1MCI119 null
	virtual ~CameraModeJoyPad() {}
	// BW1WCI 00456730 BW1MCI119 null
	virtual void Validate();
	// BW1WCI 00456750 BW1MCI119 null
	virtual void Update();
	// BW1WCI 00456b20 BW1MCI119 null
	virtual void ProcessKeyMovement(uint16_t key);
	// BW1WCI 00456b30 BW1MCI119 null
	virtual void Load(GameOSFile* file);
	// BW1WCI 00456b40 BW1MCI119 null
	virtual void Save(GameOSFile* file);

	// Constructors

	// BW1WCI 00456650 BW1MCI119 null
	CameraModeJoyPad(GCamera* camera, GameThingWithPos* target);
};
static_assert(sizeof(CameraModeJoyPad) == 0xc, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_CAMERA_MODE_JOYPAD_INCLUDED_H */
