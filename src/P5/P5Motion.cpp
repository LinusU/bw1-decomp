#ifdef VERSION_BW1W130

#include "P5dll.h"
#include "P5Motion.h"

#include <math.h>

#include <Black/ColourConstants.h>
#include <Black/GameTimeConstants.h>
#include <Black/CellSize.h>
#include <Black/CreatureAttitudeConstants.h>

#include <Black/Camera.h>
#include <Black/FrontEnd.h>
#include <Black/Game.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

#define P5_POSITION_SAMPLES   10
#define P5_DEFAULT_WIDTH      1024
#define P5_DEFAULT_HEIGHT     768
#define P5_DEFAULT_DEPTH      1024
#define P5_INITIAL_X_OFFSET   55.0f
#define P5_INITIAL_Y_OFFSET   50.0f
#define P5_POSITION_SCALE     0.5f
#define P5_SAMPLE_STEP        3.0f
#define P5_BENT_THRESHOLD     20
#define P5_OPEN_THRESHOLD     30
#define P5_MOUSE_GAIN         1.2403f
#define P5_MOUSE_ACCELERATION 0.0042f
#define P5_FAST_THRESHOLD     3.0
#define P5_FAST_MULTIPLIER    4.0f
#define P5_SLOW_MULTIPLIER    2.0f
#define P5_MIN_CAMERA_PITCH   0.1f
#define P5_MOTION_GAME_MODE   2

enum P5_ACCELERATION
{
	P5_ACCELERATION_LOW,
	P5_ACCELERATION_MEDIUM,
	P5_ACCELERATION_HIGH
};

CP5DLL* pP5MotionDevice;
int     nP5MotionDeviceId;
float   fAbsYawPos, fAbsPitchPos, fAbsRollPos;
float   fRelYawPos, fRelPitchPos, fRelRollPos;
float   fXSamples[P5_POSITION_SAMPLES];
float   fYSamples[P5_POSITION_SAMPLES];
float   fZSamples[P5_POSITION_SAMPLES];
float   fFilterX, fFilterY, fFilterZ;
float   fYawSamples[P5MOTION_YPRFILTERSIZE];
float   fPitchSamples[P5MOTION_YPRFILTERSIZE];
float   fRollSamples[P5MOTION_YPRFILTERSIZE];
float   fFilteredYaw, fFilteredPitch, fFilteredRoll;

int   nXPos = 0, nYPos = 0, nZPos = 0;
int   nSavedCursorX = 0, nSavedCursorY = 0;
float fXMickey = 0.0f, fYMickey = 0.0f, fZMickey = 0.0f;
int   nP5MotionMode = P5MOTION_YPRABSOLUTE;
int   nP5MotionAcceleration = P5_ACCELERATION_LOW;
int   nClipXStart = 0, nClipXEnd = P5_DEFAULT_WIDTH;
int   nClipYStart = 0, nClipYEnd = P5_DEFAULT_HEIGHT;
int   nClipZStart = 0, nClipZEnd = P5_DEFAULT_DEPTH;
int   nXAxisSign = 0, nYAxisSign = 0, nZAxisSign = 0;

// BW1W120 null BW1M119 null
void P5Motion_SetAcceleration(int level);
// BW1W120 null BW1M119 null
void P5Motion_FilterPosition();
// BW1W120 null BW1M119 null
void P5Motion_FilterOrientation();
// BW1W120 null BW1M119 null
void P5Motion_SetMode(int mode);

void P5Motion_Init(CP5DLL* device, int id)
{
	pP5MotionDevice = device;
	nP5MotionDeviceId = id;
}

void P5Motion_SetAcceleration(int level)
{
	nP5MotionAcceleration = level;
}

void P5Motion_SetClipRegion(int xstart, int xend, int ystart, int yend, int zstart, int zend)
{
	nClipXStart = xstart;
	nClipXEnd = xend;
	nClipYStart = ystart;
	nClipYEnd = yend;
	nClipZStart = zstart;
	nClipZEnd = zend;
}

void P5Motion_InvertMouse(int xaxis, int yaxis, int zaxis)
{
	nXAxisSign = xaxis;
	nYAxisSign = yaxis;
	nZAxisSign = zaxis;
}

void P5Motion_FilterPosition()
{
	static bool32_t bFirstFrame = true;
	if (pP5MotionDevice == NULL)
	{
		return;
	}

	int i, j;
	if (bFirstFrame == true)
	{
		for (i = 0; i < P5_POSITION_SAMPLES; i++)
		{
			fXSamples[i] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fx - P5_INITIAL_X_OFFSET;
			fYSamples[i] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fy + P5_INITIAL_Y_OFFSET;
			fZSamples[i] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fz;
		}
		bFirstFrame = false;
	}
	else
	{
		float deltaX = fabs(pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fx - fXSamples[P5_POSITION_SAMPLES - 1]) *
		               P5_POSITION_SCALE;
		float samplesX = (floor(deltaX / P5_SAMPLE_STEP + 1.0f));
		if (samplesX > P5_POSITION_SAMPLES - 1)
		{
			samplesX = P5_POSITION_SAMPLES - 1;
		}
		float deltaY = fabs(pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fy - fYSamples[P5_POSITION_SAMPLES - 1]) *
		               P5_POSITION_SCALE;
		float samplesY = floor(deltaY / P5_SAMPLE_STEP + 1.0f);
		if (samplesY > P5_POSITION_SAMPLES - 1)
		{
			samplesY = P5_POSITION_SAMPLES - 1;
		}
		float deltaZ = fabs(pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fz - fZSamples[P5_POSITION_SAMPLES - 1]) *
		               P5_POSITION_SCALE;
		float samplesZ = floor(deltaZ / P5_SAMPLE_STEP + 1.0f);
		if (samplesZ > P5_POSITION_SAMPLES - 1)
		{
			samplesZ = P5_POSITION_SAMPLES - 1;
		}

		for (i = 0; i < (int)samplesX; i++)
		{
			for (j = 0; j < P5_POSITION_SAMPLES - 1; j++)
			{
				fXSamples[j] = fXSamples[j + 1];
			}
			fXSamples[P5_POSITION_SAMPLES - 1] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fx;
		}
		for (i = 0; i < (int)samplesY; i++)
		{
			for (j = 0; j < P5_POSITION_SAMPLES - 1; j++)
			{
				fYSamples[j] = fYSamples[j + 1];
			}
			fYSamples[P5_POSITION_SAMPLES - 1] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fy;
		}
		for (i = 0; i < (int)samplesZ; i++)
		{
			for (j = 0; j < P5_POSITION_SAMPLES - 1; j++)
			{
				fZSamples[j] = fZSamples[j + 1];
			}
			fZSamples[P5_POSITION_SAMPLES - 1] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fz;
		}
	}

	fFilterX = 0.0f;
	fFilterY = 0.0f;
	fFilterZ = 0.0f;
	for (i = 0; i < P5_POSITION_SAMPLES; i++)
	{
		fFilterX += fXSamples[i] * P5_POSITION_SCALE;
		fFilterY += fYSamples[i] * P5_POSITION_SCALE;
		fFilterZ += fZSamples[i] * P5_POSITION_SCALE;
	}
	fFilterX /= P5_POSITION_SAMPLES;
	fFilterY /= P5_POSITION_SAMPLES;
	fFilterZ /= P5_POSITION_SAMPLES;
}

void P5Motion_FilterOrientation()
{
	static bool32_t bFirstFrame = true;
	if (pP5MotionDevice == NULL)
	{
		return;
	}

	int i;
	if (bFirstFrame == true)
	{
		for (i = 0; i < P5MOTION_YPRFILTERSIZE; i++)
		{
			fYawSamples[i] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fyaw;
			fPitchSamples[i] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fpitch;
			fRollSamples[i] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_froll;
		}
		bFirstFrame = false;
	}
	else
	{
		for (i = 0; i < P5MOTION_YPRFILTERSIZE - 1; i++)
		{
			fYawSamples[i] = fYawSamples[i + 1];
			fPitchSamples[i] = fPitchSamples[i + 1];
			fRollSamples[i] = fRollSamples[i + 1];
		}
		fYawSamples[P5MOTION_YPRFILTERSIZE - 1] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fyaw;
		fPitchSamples[P5MOTION_YPRFILTERSIZE - 1] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_fpitch;
		fRollSamples[P5MOTION_YPRFILTERSIZE - 1] = pP5MotionDevice->m_P5Devices[nP5MotionDeviceId].m_froll;
	}

	fFilteredYaw = 0.0f;
	fFilteredPitch = 0.0f;
	fFilteredRoll = 0.0f;
	for (i = 0; i < P5MOTION_YPRFILTERSIZE; i++)
	{
		fFilteredYaw += fYawSamples[i];
		fFilteredPitch += fPitchSamples[i];
		fFilteredRoll += fRollSamples[i];
	}
	fFilteredYaw /= P5MOTION_YPRFILTERSIZE;
	fFilteredPitch /= P5MOTION_YPRFILTERSIZE;
	fFilteredRoll /= P5MOTION_YPRFILTERSIZE;
}

void P5Motion_Process()
{
	static float fLastFilterX = 0.0f;
	static float fLastFilterY = 0.0f;
	static float fLastFilterZ = 0.0f;

	if (nP5MotionMode == P5MOTION_YPRABSOLUTE || nP5MotionMode == P5_MOTION_GAME_MODE)
	{
		P5Motion_FilterPosition();

		const P5Data& glove = pP5MotionDevice->m_P5Devices[0];
		if (!(glove.m_byBendSensor_Data[P5_RING] > P5_BENT_THRESHOLD &&
		      glove.m_byBendSensor_Data[P5_PINKY] > P5_BENT_THRESHOLD &&
		      glove.m_byBendSensor_Data[P5_MIDDLE] < P5_OPEN_THRESHOLD &&
		      glove.m_byBendSensor_Data[P5_INDEX] < P5_OPEN_THRESHOLD &&
		      glove.m_byBendSensor_Data[P5_THUMB] < P5_OPEN_THRESHOLD))
		{
			fXMickey = (fLastFilterX - fFilterX) * nXAxisSign;
			fYMickey = (fLastFilterY - fFilterY) * nYAxisSign;
			fZMickey = (fLastFilterZ - fFilterZ) * nZAxisSign;

			fXMickey *= fXMickey * fXMickey * P5_MOUSE_ACCELERATION + P5_MOUSE_GAIN;
			fYMickey *= fYMickey * fYMickey * P5_MOUSE_ACCELERATION + P5_MOUSE_GAIN;
			fZMickey *= fZMickey * fZMickey * P5_MOUSE_ACCELERATION + P5_MOUSE_GAIN;

			if (fabs(fXMickey) > P5_FAST_THRESHOLD)
			{
				fXMickey *= P5_FAST_MULTIPLIER;
			}
			else
			{
				fXMickey *= P5_SLOW_MULTIPLIER;
			}
			if (fabs(fYMickey) > P5_FAST_THRESHOLD)
			{
				fYMickey *= P5_FAST_MULTIPLIER;
			}
			else
			{
				fYMickey *= P5_SLOW_MULTIPLIER;
			}
			if (fabs(fZMickey) > P5_FAST_THRESHOLD)
			{
				fZMickey *= P5_FAST_MULTIPLIER;
			}
			else
			{
				fZMickey *= P5_SLOW_MULTIPLIER;
			}

			float pitch = GGame::g_game->GetCamera()->CalculatePitch();
			if (pitch < P5_MIN_CAMERA_PITCH)
			{
				pitch = P5_MIN_CAMERA_PITCH;
			}
			if (FrontEnd::CursorOn)
			{
				pitch = 1.0f;
			}
			if (!GGame::g_game->IsInCitadel())
			{
				if (nP5MotionAcceleration == P5_ACCELERATION_HIGH)
				{
					fXMickey = fXMickey * pitch * 1.5f;
					fYMickey = fYMickey * pitch * 1.5f;
					fZMickey = fZMickey * pitch * 1.5f;
				}
				else if (nP5MotionAcceleration == P5_ACCELERATION_MEDIUM)
				{
					fXMickey = fXMickey * pitch * 0.8f;
					fYMickey = fYMickey * pitch * 0.8f;
					fZMickey = fZMickey * pitch * 0.8f;
				}
				else
				{
					fXMickey = fXMickey * pitch * 0.5f;
					fYMickey = fYMickey * pitch * 0.5f;
					fZMickey = fZMickey * pitch * 0.5f;
				}
			}

			nXPos += (int)fXMickey;
			nYPos += (int)fYMickey;
			nZPos += (int)fZMickey;

			if (FrontEnd::CursorOn || GGame::g_game->IsInCitadel())
			{
				int dx = LHSys.mouse.DeltaPos().x;
				int dy = LHSys.mouse.DeltaPos().y;
				if (dx < -LHSys.screen.Width() || dx > LHSys.screen.Width())
				{
					dx = 0;
					dy = 0;
				}
				nXPos += dx;
				nYPos += dy;
				LHSys.mouse.ClearDeltaPos();
			}

			if (nXPos > nClipXEnd)
			{
				nXPos = nClipXEnd;
			}
			else if (nXPos < nClipXStart)
			{
				nXPos = nClipXStart;
			}
			if (nYPos > nClipYEnd)
			{
				nYPos = nClipYEnd;
			}
			else if (nYPos < nClipYStart)
			{
				nYPos = nClipYStart;
			}
			if (nZPos > nClipZEnd)
			{
				nZPos = nClipZEnd;
			}
			else if (nZPos < nClipZStart)
			{
				nZPos = nClipZStart;
			}
		}

		if (turn_off_mouse_move_flag)
		{
			nXPos = nSavedCursorX;
			nYPos = nSavedCursorY;
		}
		else
		{
			nSavedCursorX = nXPos;
			nSavedCursorY = nYPos;
		}
		fLastFilterX = fFilterX;
		fLastFilterY = fFilterY;
		fLastFilterZ = fFilterZ;
	}
}

void P5Motion_SetMode(int mode)
{
	nP5MotionMode = mode;
}

#endif
