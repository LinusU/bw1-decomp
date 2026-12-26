#ifdef VERSION_BW1W130

#include "P5dll.h"
#include "P5Bend.h"
#include <re_common.h>

#define P5_FINGER_COUNT              5
#define P5_BEND_THRESHOLD_LOW        15
#define P5_BEND_SENSOR_THRESHOLD_LOW 20
#define P5_BEND_THRESHOLD_MEDIUM     10
#define P5_BEND_THRESHOLD_HIGH       5
#define P5_BEND_PRESSED              50
#define P5_BEND_RELEASED             25

enum P5_BEND_SENSITIVITY
{
	P5_BEND_SENSITIVITY_LOW,
	P5_BEND_SENSITIVITY_MEDIUM,
	P5_BEND_SENSITIVITY_HIGH
};

int nP5ClickSensorLevel;

#include <Black/ColourConstants.h>

CP5DLL*       pP5BendDevice;
int           nP5BendDeviceId;
int           nP5ClickEdge[P5_FINGER_COUNT];
bool          bP5ClickLevel[P5_FINGER_COUNT];
unsigned char nP5ClickBend[P5_FINGER_COUNT];
int           nP5LastBend[P5_FINGER_COUNT];
unsigned char nBendSensitivity[P5_FINGER_COUNT] = {P5_BEND_THRESHOLD_HIGH, P5_BEND_THRESHOLD_HIGH,
                                                   P5_BEND_THRESHOLD_HIGH, P5_BEND_THRESHOLD_HIGH,
                                                   P5_BEND_THRESHOLD_HIGH};

// BW1W120 null BW1M119 null
void P5Bend_SetClickSensitivityLevel(unsigned char level);
// BW1W120 null BW1M119 null
void P5Bend_SetClickSensorLevel(int level);

void P5Bend_SetClickSensitivityLevel(unsigned char level)
{
	int sensitivity = P5_BEND_THRESHOLD_HIGH;
	switch (level)
	{
	case P5_BEND_SENSITIVITY_LOW:
		sensitivity = P5_BEND_THRESHOLD_LOW;
		break;
	case P5_BEND_SENSITIVITY_MEDIUM:
		sensitivity = P5_BEND_THRESHOLD_MEDIUM;
		break;
	case P5_BEND_SENSITIVITY_HIGH:
		sensitivity = P5_BEND_THRESHOLD_HIGH;
		break;
	}
	P5Bend_SetClickSensitivity(P5_THUMB, sensitivity);
	P5Bend_SetClickSensitivity(P5_INDEX, sensitivity);
	P5Bend_SetClickSensitivity(P5_MIDDLE, sensitivity);
	P5Bend_SetClickSensitivity(P5_RING, sensitivity);
	P5Bend_SetClickSensitivity(P5_PINKY, sensitivity);
}

void P5Bend_Init(CP5DLL* device, int id)
{
	pP5BendDevice = device;
	nP5BendDeviceId = id;
}

void P5Bend_SetClickSensorLevel(int level)
{
	nP5ClickSensorLevel = level;
	int sensitivity;
	switch (level)
	{
	case P5_BEND_SENSITIVITY_LOW:
		sensitivity = P5_BEND_SENSOR_THRESHOLD_LOW;
		break;
	case P5_BEND_SENSITIVITY_MEDIUM:
		sensitivity = P5_BEND_THRESHOLD_MEDIUM;
		break;
	case P5_BEND_SENSITIVITY_HIGH:
		sensitivity = P5_BEND_THRESHOLD_HIGH;
		break;
	default:
		sensitivity = P5_BEND_THRESHOLD_HIGH;
		break;
	}
	for (int finger = P5_THUMB; finger < P5_FINGER_COUNT; finger++)
	{
		P5Bend_SetClickSensitivity(finger, sensitivity);
	}
}

void P5Bend_SetClickSensitivity(int finger, unsigned char value)
{
	nBendSensitivity[finger] = value;
}

void P5Bend_Process()
{
	static bool32_t bFirstFrame = true;
	if (pP5BendDevice == NULL)
	{
		return;
	}

	int finger;
	if (bFirstFrame == true)
	{
		for (finger = P5_THUMB; finger < P5_FINGER_COUNT; finger++)
		{
			nP5LastBend[finger] = pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger];
		}
		bFirstFrame = false;
		return;
	}

	for (finger = P5_THUMB; finger < P5_FINGER_COUNT; finger++)
	{
		int delta = pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger] - nP5LastBend[finger];
		nP5ClickEdge[finger] = 0;
		if (!bP5ClickLevel[finger])
		{
			if (delta > nBendSensitivity[finger] ||
			    pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger] > P5_BEND_PRESSED)
			{
				bP5ClickLevel[finger] = true;
				nP5ClickEdge[finger] = 1;
				nP5ClickBend[finger] = pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger];
				nP5LastBend[finger] = pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger];
			}
		}
		else if (pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger] < nP5ClickBend[finger] &&
		         (delta < -nBendSensitivity[finger] ||
		          pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger] < P5_BEND_RELEASED))
		{
			bP5ClickLevel[finger] = false;
			nP5ClickEdge[finger] = -1;
			nP5LastBend[finger] = pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger];
		}
		nP5LastBend[finger] = pP5BendDevice->m_P5Devices->m_byBendSensor_Data[finger];
	}
}

#endif
