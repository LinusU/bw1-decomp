// Native implementation of the interface message buffer that upstream has not decompiled yet.
#include <float.h>
#include <string.h>

#include <Black/Camera.h>
#include <Black/CameraModeNew3.h>
#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/HelpSystem.h>
#include <Black/Interface.h>
#include <Black/InterfaceMessageBuffer.h>
#include <Black/InterfaceStatus.h>
#include <Black/LeashStatus.h>
#include <Black/Player.h>
#include <Black/Script.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DDivers.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHLib/ver5.0/LHKey.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#define INTERFACE_MESSAGE_BUFFER_ALLOCATION_LINE 308

// BW1W120 005ce2a0 BW1M119 01370590
GInterfaceMessageBuffer::~GInterfaceMessageBuffer()
{
	FreeMsgBuffer();
}

// BW1W120 005d9e80 BW1M119 01370430
void GInterfaceMessageBuffer::Init(unsigned short capacity)
{
	if (Messages == NULL)
	{
		Messages = NEW(INTERFACE_MESSAGE_BUFFER_ALLOCATION_LINE) GInterfaceMessage[capacity]();
		Capacity = capacity;
	}
	Count = 0;
}

// BW1W120 005d9f10 BW1M119 0109e1e0
bool GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide, LHCoord* position)
{
	if (Count >= Capacity)
	{
		return false;
	}
	GInterfaceMessage& slot = Messages[Count++];
	slot.Message = message;
	slot.Collide = *collide;
	slot.Position = *position;
	return true;
}

// BW1W120 005d9fb0 BW1M119 0109e0a0
bool GInterfaceMessageBuffer::Add(INTERFACE_MESSAGE_TYPES message, GInterfaceCollide* collide)
{
	if (Count >= Capacity)
	{
		return false;
	}
	GInterfaceMessage& slot = Messages[Count++];
	slot.Message = message;
	slot.Collide = *collide;
	return true;
}

// Only the mouse movement carries a screen position; the others are the buttons.
static bool MessageHasHandler(INTERFACE_MESSAGE_TYPES message)
{
	return message < INTERFACE_MESSAGE_TYPES_NO_BUTTON_PRESSED;
}

static bool MessageCarriesPosition(INTERFACE_MESSAGE_TYPES message)
{
	return message == INTERFACE_MESSAGE_TYPES_0;
}

// BW1W120 005d9d80 BW1M119 010042e0
bool GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message, LHCoord* position)
{
	if (MessageHasHandler(message))
	{
		if (!MessageCarriesPosition(message))
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide, position);
	}
	return true;
}

// BW1W120 005d9dd0 BW1M119 0109e2e0
bool GInterface::SendMessageA(INTERFACE_MESSAGE_TYPES message)
{
	if (MessageHasHandler(message))
	{
		if (MessageCarriesPosition(message))
		{
			return false;
		}
		MessageBuffers.Add(message, &Collide);
	}
	return true;
}

// How a recorded hand session is laid out on disk, field for field as the x86 game wrote it.
struct InterfaceRecordFrame
{
	uint32_t Message;
	float    HandPhysics[12];
	float    ScreenX;
	float    ScreenY;
	float    CameraPosition[3];
	float    CameraFocus[3];
	int32_t  ActiveTricons;
	float    TriconRotateAngle;
	uint32_t SpaceKeyChanged;
	uint32_t Turn;
	float    ObjectDistance;
	float    ObjectPos[3];
	uint32_t ObjectType;
	uint32_t ObjectSubType;
};

static_assert(sizeof(InterfaceRecordFrame) == 0x7c, "InterfaceRecordFrame is not the on-disk size");
static_assert(sizeof(HandPhysicsInfo) == sizeof(((InterfaceRecordFrame*)0)->HandPhysics),
              "HandPhysicsInfo is not the on-disk size");

#define INTERFACE_RECORD_DEFAULT_PATH   "InterfaceRecord.hnd"
#define INTERFACE_RECORD_NO_OBJECT_SUB  9999
#define INTERFACE_RECORD_TRICON_FRAMES  20
#define INTERFACE_RECORD_OBJECT_MAX_GAP 2.5f
#define INTERFACE_RECORD_OBJECT_RADIUS  3.0f

namespace
{
// BW1W120 00d18854
uint32_t PlayBackFramesRead;
// BW1W120 00d18858
uint32_t PlayBackFileSize;
// BW1W120 00d1885c
uint32_t LastRecordedSpaceKey;
// BW1W120 00d185a8
LHReleasedOSFile RecordFile;
} // namespace

// BW1W120 0054a770 BW1M119 0107d6c0
void SetTurnOffMouseMove(bool turn_off);

// BW1W120 005db4b0 BW1M119 inlined
static bool IsApplyMessage(INTERFACE_MESSAGE_TYPES message)
{
	return message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED ||
	       message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED ||
	       message == INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_DOUBLE_CLICK;
}

// BW1W120 005db4d0 BW1M119 01013c00
void GInterfaceMessageBuffer::RecordCheck(GInterfaceMessage* message)
{
	if (!IsRecording)
	{
		return;
	}
	EnterCriticalSection(&LHScreen::CriticalSection);

	uint8_t  space_key = LHSys::TheSystem.keyboard.KeyState[LHKEY_SPACE_BAT];
	uint32_t space_changed = 0;
	if (space_key != LastRecordedSpaceKey)
	{
		LastRecordedSpaceKey = space_key;
		space_changed = space_key;
	}

	InterfaceRecordFrame frame;
	memset(&frame, 0, sizeof(frame));
	frame.Message = message->Message;
	frame.Turn = GGame::g_game->RenderTime;
	LH3DWideScreen::GetPercentage(message->Position, &frame.ScreenX, &frame.ScreenY);
	LHPoint position = GGame::g_game->GetCamera()->CameraOriginZoomer.GetCurrentValue();
	LHPoint focus = GGame::g_game->GetCamera()->CameraHeadingZoomer.GetCurrentValue();
	frame.CameraPosition[0] = position.x;
	frame.CameraPosition[1] = position.y;
	frame.CameraPosition[2] = position.z;
	frame.CameraFocus[0] = focus.x;
	frame.CameraFocus[1] = focus.y;
	frame.CameraFocus[2] = focus.z;
	frame.ActiveTricons = CameraModeNew3::ActiveTricons;
	frame.TriconRotateAngle = 0.0f;
	frame.SpaceKeyChanged = space_changed;
	memcpy(frame.HandPhysics, &GGame::g_game->MyPlayer()->GetRenderHand()->HandPhysics, sizeof(frame.HandPhysics));

	Object* object = message->Collide.object;
	if (object != NULL && IsApplyMessage(message->Message))
	{
		frame.ObjectDistance = message->Collide.ObjectDistance;
		memcpy(frame.ObjectPos, &object->Pos, sizeof(frame.ObjectPos));
		frame.ObjectType = object->GetScriptObjectType();
		frame.ObjectSubType = GScript::GetSubType(object);
	}
	else
	{
		frame.ObjectSubType = INTERFACE_RECORD_NO_OBJECT_SUB;
	}
	RecordFile.Write(&frame, sizeof(frame), NULL);
	LeaveCriticalSection(&LHScreen::CriticalSection);
}

// BW1W120 005db3f0 BW1M119 01373720
void GInterface::EndPlayBack()
{
	if (IsSpecificPlayback != 0)
	{
		if (GGame::g_game->help_system->HelpSystemOn)
		{
			GGame::g_game->MyInterface()->SetActive(false);
		}
		file.Close();
		PlayBackFileSize = 0;
		PlayBackFramesRead = 0;
		IsSpecificPlayback = 0;
		IsAnyPlayback = 0;
		SetTurnOffMouseMove(false);
		GGame::g_game->script->HandDemoWithPause = false;
	}
}

// BW1W120 005db710 BW1M119 01074d00
bool32_t GInterface::IsPlayBack(unsigned long task) const
{
	if (task != 0 && task != IsAnyPlayback)
	{
		return false;
	}
	return IsSpecificPlayback;
}

// BW1W120 005dad60 BW1M119 013742f0
void GInterface::StartPlayBack(char* path, uint32_t task, bool32_t without_hand_modify)
{
	if (!without_hand_modify)
	{
		if (status->HandHoldingSomething)
		{
			InterfaceActionSetEmptyHandPacket();
		}
		GetPlayer()->CancelAllSpellsCharging(status);
		GLeashStatus* leash_status = status->LeashStatus;
		if (leash_status->Activated && leash_status->ObjectAttachedTo == NULL)
		{
			leash_status->SetOn(GetPlayer()->GetCreature(), false);
		}
	}
	if (IsSpecificPlayback)
	{
		EndPlayBack();
	}
	GGame::g_game->SetSpeed(1.0f);
	IsAnyPlayback = task;
	if (!GGame::g_game->help_system->WideScreen)
	{
		GGame::g_game->help_system->SetWideScreen(true, 0);
	}
	GGame::g_game->help_system->SetWideScreenTrasitionOff();
	GGame::g_game->MyInterface()->SetActive(true);

	LH_FILE_RESULT result = file.Open(path != NULL ? path : INTERFACE_RECORD_DEFAULT_PATH, LH_FILE_READ_ONLY);
	file.Seek(0, LH_SEEK_END, &PlayBackFileSize);
	file.Seek(0, LH_SEEK_BEGIN, NULL);
	PlayBackFramesRead = 0;
	if (result == LH_FILE_RESULT_OK)
	{
		PlayBackFirstTurn = NextPlayBack(true, NULL);
		PlayBackStartTime = GGame::g_game->RenderTime;
		IsSpecificPlayback = 1;
		SetTurnOffMouseMove(true);
	}
	else
	{
		IsSpecificPlayback = 0;
	}
}

// BW1W120 005daee0 BW1M119 01373800
uint32_t GInterface::NextPlayBack(bool32_t first, bool32_t* processed)
{
	uint32_t             turn = GGame::g_game->RenderTime;
	uint32_t             frame_turn = 0;
	bool32_t             any_processed = false;
	InterfaceRecordFrame frame;
	size_t               bytes_read = 0;

	memset(&frame, 0, sizeof(frame));
	file.Read(&frame, sizeof(frame), &bytes_read);
	PlayBackFramesRead += bytes_read;
	GGame::g_game->SetSpeed(1.0f);

	while (bytes_read == sizeof(frame))
	{
		uint32_t frame_index = PlayBackFramesRead / sizeof(frame);
		uint32_t frame_count = PlayBackFileSize / sizeof(frame);
		frame_turn = frame.Turn;

		if (!first && frame.Turn - PlayBackFirstTurn > turn - PlayBackStartTime)
		{
			file.Seek(-(long)sizeof(frame), LH_SEEK_CURRENT, NULL);
			PlayBackFramesRead -= sizeof(frame);
			break;
		}
		GScript* script = GGame::g_game->script;
		if (script->HandDemoWithPause && script->HandDemoTrigger)
		{
			PlayBackStartTime = PlayBackFirstTurn - frame.Turn + turn;
			file.Seek(-(long)sizeof(frame), LH_SEEK_CURRENT, NULL);
			PlayBackFramesRead -= sizeof(frame);
			break;
		}

		LHCoord coord = {0, 0};
		if (frame.Message == INTERFACE_MESSAGE_TYPES_0)
		{
			LH3DWideScreen::GetScreenPos(frame.ScreenX, frame.ScreenY, &coord);
			LHSys::TheSystem.mouse.SetPosition(&coord);
		}
		else
		{
			memcpy(&GGame::g_game->MyPlayer()->GetRenderHand()->HandPhysics, frame.HandPhysics,
			       sizeof(frame.HandPhysics));
		}
		CameraModeNew3::ActiveTricons = frame.ActiveTricons;
		if (frame_index < INTERFACE_RECORD_TRICON_FRAMES || frame_count - frame_index < INTERFACE_RECORD_TRICON_FRAMES)
		{
			CameraModeNew3::ActiveTricons = 0;
		}
		LHPoint position(frame.CameraPosition[0], frame.CameraPosition[1], frame.CameraPosition[2]);
		LHPoint focus(frame.CameraFocus[0], frame.CameraFocus[1], frame.CameraFocus[2]);
		GGame::g_game->GetCamera()->SetPositionAndFocus(position, focus);
		LH3DTech::UpdateCamera(position, focus);
		if (frame.SpaceKeyChanged)
		{
			script->HandDemoTrigger = true;
		}

		GInterfaceCollide       collide = Collide;
		INTERFACE_MESSAGE_TYPES message_type = (INTERFACE_MESSAGE_TYPES)frame.Message;
		if (IsApplyMessage(message_type))
		{
			if (frame.ObjectType == 0)
			{
				collide.ClearObject();
			}
			else
			{
				MapCoords recorded_pos;
				memcpy(&recorded_pos, frame.ObjectPos, sizeof(frame.ObjectPos));
				SCRIPT_OBJECT_TYPE object_type = (SCRIPT_OBJECT_TYPE)frame.ObjectType;
				Object*            current = collide.object;
				if (current == NULL || current->GetScriptObjectType() != object_type ||
				    GScript::GetSubType(current) != frame.ObjectSubType ||
				    GUtils::GetDistanceInMetres(current->Pos, recorded_pos) >= INTERFACE_RECORD_OBJECT_MAX_GAP)
				{
					GameThingWithPos* found = (GameThingWithPos*)GScript::FindNearPos(
						recorded_pos, GScript::FindNearGeneralCheck, object_type, frame.ObjectSubType,
						INTERFACE_RECORD_OBJECT_RADIUS);
					if (found != NULL && found->IsObject())
					{
						collide.pos.SetToZero();
						collide.PosDistance = FLT_MAX;
						collide.ClearObject();
						collide.ClearBubble();
						collide.ClearLeash();
						collide.SetObject((Object*)found, frame.ObjectDistance);
					}
				}
			}
		}

		GInterfaceMessage message;
		message.Message = message_type;
		message.Collide = collide;
		message.Position = coord;
		any_processed |= ProcessMessage(&message);

		if (first)
		{
			if (processed != NULL)
			{
				*processed = any_processed;
			}
			return frame_turn;
		}
		bytes_read = 0;
		file.Read(&frame, sizeof(frame), &bytes_read);
		PlayBackFramesRead += bytes_read;
	}
	if (bytes_read != sizeof(frame))
	{
		EndPlayBack();
	}
	if (processed != NULL)
	{
		*processed = any_processed;
	}
	return frame_turn;
}
