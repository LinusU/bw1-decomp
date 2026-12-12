// Native, non-matching implementations of GInterface functions that upstream has not decompiled yet.
#include <float.h>
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/GestureSystem.h>
#include <Black/HelpSystem.h>
#include <Black/Script.h>
#include <Black/Interface.h>
#include <Black/LiquidParticle.h>
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Black/InterfaceStatus.h>
#include <Black/GlobalGameLists.h>
#include <Black/InterfaceActionState.h>
#include <Black/HelpProfile.h>
#include <Black/InterfaceCollide.h>
#include <Black/LeashStatus.h>
#include <Black/Packet.h>
#include <Black/Player.h>
#include <Black/Spell.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>

#include <math.h>

// BW1W120 005ce130 BW1M119 01363f90
GInterface::GInterface()
{
	Limits.Clear();
	memset(field_0x164, 0, sizeof(field_0x164));
	field_0x194 = 0;
	field_0x1a4 = 0;
	field_0x1a8 = 0;
	interface_collide.object = NULL;
	Collide.object = NULL;
	MessageBuffers.Messages = NULL;
	MessageBuffers.Capacity = 0;
	MessageBuffers.Count = 0;
	MessageBuffers.IsRecording = false;
	LastRClickedObject.UniqueId = 0;
	LastRClickedObject.AddressOffset = 0;
	LastRClickedPos.SetToZero();
	status = NEW(100) GInterfaceStatus();
	SetToZero();
}

// BW1W120 005ce4d0 BW1M119 01363950
void GInterface::SetToZero()
{
	flags.Flags = 0;
	flags.ClickFlags = 0;
	status->SetToZero(this);
	HandState.hand_state = HAND_STATE_NORMAL;
	interface_collide.pos.SetToZero();
	interface_collide.PosDistance = FLT_MAX;
	interface_collide.ClearObject();
	interface_collide.ClearBubble();
	interface_collide.ClearLeash();
	Collide.pos.SetToZero();
	Collide.PosDistance = FLT_MAX;
	Collide.ClearObject();
	Collide.ClearBubble();
	Collide.ClearLeash();
	flags.DoubleClicked = 0;
	Limits.Clear();
	memset(&field_0x37c, 0, 8 * sizeof(uint32_t));
	LastRClickedObject.AddressOffset = 0;
	LastRClickedObject.UniqueId = 0;
	LastRClickedPos.SetToZero();
	field_0x3e4 = 0;
	MessageBuffers.Count = 0;
	ActionState = INTERFACE_ACTION_STATE_NORMAL;
	InterfaceActionForceToNormal();
	field_0x4c = 0;
	field_0x364 = 0;
	field_0x360 = 0;
	field_0x36c = 0;
	field_0x371 = false;
	SelectingLeashType = false;
	PowerUpCooldown = 0;
	Leash0x1a0 = NULL;
	Leash0x19c = NULL;
	LocalLeash = NULL;
	liquid_particle_group = NULL;
	player = NULL;
	StopAllImmersion();
}

// BW1W120 005ce2e0 BW1M119 01076df0
bool32_t GInterface::IsActive() const
{
	return !Limits.Inactive;
}

// BW1W120 005ce2d0 BW1M119 0135fdf0
const char* GInterface::GetText()
{
	return "Interface";
}

// BW1W120 005ce7f0 BW1M119 01363560
void GInterface::InitLeash()
{
	Leash* leash = NEW(225) Leash;
	leash->Material = NULL;
	LocalLeash = leash;
	leash = NEW(227) Leash;
	leash->Material = NULL;
	Leash0x19c = leash;
	leash = NEW(229) Leash;
	leash->Material = NULL;
	Leash0x1a0 = leash;
}

// BW1W120 005ce670 BW1M119 013637d0
void GInterface::Init(uint8_t player_number)
{
	SetToZero();
	status->Init(player_number, this);
	SetupHand();
	InitLeash();
	if (liquid_particle_group == NULL)
	{
		LiquidParticleGroup* group = NEW(196) LiquidParticleGroup;
		group->sparkle_func = NULL;
		group->iface = NULL;
		group->next = LiquidParticleGroup::first;
		LiquidParticleGroup::first = group;
		group->point = LHPoint(0.0f, 0.0f, 0.0f);
		group->ParticleCount = 0;
		liquid_particle_group = group;
		group->iface = this;
		group->sparkle_func = sparklecbstub__FP19LiquidParticleGroupUl;
	}
}

// BW1W120 005ce920 BW1M119 01363380
void GInterface::SetupHand()
{
	CHand* old_hand = hand.Get();
	if (old_hand != NULL)
	{
		delete old_hand;
		hand.Clear();
	}
	if (GGame::g_game->MyInterface() == this)
	{
		CHand* new_hand = NEW(273) CHand(LHPoint(10.0f, 10.0f, 10.0f), GGame::g_game->MyInterfaceStatus());
		hand.Set(new_hand);
		new_hand->LoadBinary("Data\\CTR\\hh.hbn", false);
		new_hand->SetActive();
		new_hand->UpdateLeftRightFromPlayer(player);
	}
}

// BW1W120 0054a770 BW1M119 0107d6c0
void SetTurnOffMouseMove(bool turn_off);

namespace
{
// BW1W120 00d18854
uint32_t PlayBackFramesRead;
// BW1W120 00d18858
uint32_t PlayBackFileSize;
} // namespace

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

// The interface of the player who owns the game, as opposed to the other members of a team.
// BW1W120 005d0690 BW1M119 0135ffe0
bool32_t GInterface::IsLeaderInterface()
{
	if (player == NULL && GetPlayer()->GetHumanNumberInPlayer() == 0)
	{
		return true;
	}
	if (player == NULL)
	{
		return false;
	}
	return player->TeamMemberNumber == 1;
}

extern uint32_t PacketSendTimes[];
void            SetTurnOffMouseMove(bool turn_off);

namespace
{
// The hand and the camera only count as having moved when they have moved further than this.
const float INTERFACE_UPDATE_MOVE_THRESHOLD = 0.01f;
// A cell is this many fixed point units wide, and the cell is held in the top half of a coordinate.
const int      INTERFACE_UPDATE_CELL_SHIFT = 16;
const uint32_t PACKET_SEND_TIME_COUNT_MASK = 0x1f;
const int      INTERFACE_STATUS_COUNT_PER_PLAYER = MAX_PLAYER_INTERFACES;

// What was last sent to the other players, so that only changes are sent again.
MapCoords LastSentCollidePos;
LHPoint   LastSentHandPos;
LHPoint   LastSentCameraFocus;
LHPoint   LastSentCameraPos;
uint8_t   InterfaceUpdateCountdown;
uint32_t  PacketSendIndex;

bool CellDiffers(const MapCoords& a, const MapCoords& b)
{
	return (uint16_t)((uint32_t)a.x >> INTERFACE_UPDATE_CELL_SHIFT) !=
	           (uint16_t)((uint32_t)b.x >> INTERFACE_UPDATE_CELL_SHIFT) ||
	       (uint16_t)((uint32_t)a.z >> INTERFACE_UPDATE_CELL_SHIFT) !=
	           (uint16_t)((uint32_t)b.z >> INTERFACE_UPDATE_CELL_SHIFT);
}

bool PointMoved(const LHPoint& last, const LHPoint& current)
{
	return fabsf(last.x - current.x) > INTERFACE_UPDATE_MOVE_THRESHOLD ||
	       fabsf(last.y - current.y) > INTERFACE_UPDATE_MOVE_THRESHOLD ||
	       fabsf(last.z - current.z) > INTERFACE_UPDATE_MOVE_THRESHOLD;
}

// Magic that is being cast has to keep telling the other players where the hand is.
bool AnySpellNeedsContinualPackets(GInterfaceStatus* status)
{
	FOREACH_LH_LIST_HEAD(Spell, spell, GGame::g_game->GameLists.spells)
	{
		if (spell->NeedsContinualPackets(status))
		{
			return true;
		}
	}
	return false;
}

// Records when a packet went out, so that the latency can be measured when it comes back.
uint32_t StartPacketSequence()
{
	uint32_t sequence = PacketSendIndex;
	PacketSendTimes[sequence] = GetTickCount();
	PacketSendIndex = (PacketSendIndex + 1) & PACKET_SEND_TIME_COUNT_MASK;
	return sequence;
}
} // namespace

// Tells the other players about the hand and the camera when they have moved, then updates the status of everybody
// interacting.
// BW1W120 005d2250 BW1M119 010768d0
void GInterface::UpdateInterfaceCollide()
{
	Collide.ValidateObject();

	LHPoint hand_pos = hand.Get()->position;
	LHPoint camera_focus = LH3DTech::g_camera.foc;
	LHPoint camera_pos = LH3DTech::g_camera.pos;

	bool needs_continual_packets = AnySpellNeedsContinualPackets(status);
	if (InterfaceUpdateCountdown != 0 && !needs_continual_packets)
	{
		InterfaceUpdateCountdown--;
	}
	else
	{
		bool hand_moved = CellDiffers(LastSentCollidePos, Collide.pos) || PointMoved(LastSentHandPos, hand_pos);
		bool camera_moved = PointMoved(LastSentCameraFocus, camera_focus) || PointMoved(LastSentCameraPos, camera_pos);
		if (hand_moved && camera_moved)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_STATUS, Collide.pos, &hand_pos, &camera_focus, &camera_pos,
			                         StartPacketSequence());
			LastSentCollidePos = Collide.pos;
			LastSentHandPos = hand_pos;
			LastSentCameraFocus = camera_focus;
			LastSentCameraPos = camera_pos;
			InterfaceUpdateCountdown = GGame::g_game->GetInterfaceUpdateCount();
		}
		else if (hand_moved)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_HAND_POSITION, Collide.pos, &hand_pos, StartPacketSequence());
			LastSentCollidePos = Collide.pos;
			LastSentHandPos = hand_pos;
			InterfaceUpdateCountdown = GGame::g_game->GetInterfaceUpdateCount();
		}
		else if (camera_moved)
		{
			GGame::g_game->SetPacket(PACKET_TYPE_UPDATE_CAMERA, &camera_pos, &camera_focus, StartPacketSequence());
			LastSentCameraFocus = camera_focus;
			LastSentCameraPos = camera_pos;
			InterfaceUpdateCountdown = GGame::g_game->GetInterfaceUpdateCount();
		}
	}

	GPlayer* player = NULL;
	while ((player = GGame::g_game->GetNextPlayer(player)) != NULL)
	{
		for (unsigned long index = 0; index < INTERFACE_STATUS_COUNT_PER_PLAYER; index++)
		{
			GInterface* interface_to_update = player->GetRealInterface(index);
			if (interface_to_update != NULL)
			{
				player->GetRealInterface(index)->status->Process();
			}
		}
	}
	if (AppliedTurn <= ApplyRecievedPacketTurn)
	{
		AppliedTurn = 0;
		ApplyRecievedPacketTurn = 0;
	}
}

// BW1W120 005cec10 BW1M119 01028060
void GInterface::Process()
{
	UpdateInterfaceCollide();
	UpdateLocalLeashesFromInterfaceStatus();
	ProcessMessageBuffer();
	interface_collide.ValidateObject();
	SetTurnOffMouseMove(IsPlayBack(0));
}

namespace
{
// How a leash looks depends on the kind of leash: the part of the texture used, how thick it is and how it repeats.
// The cursor hits the land a little before the depth the landscape reports.
const float CURSOR_COLLIDE_DISTANCE_BIAS = 2.3f;
const float LEASH_TEXTURE_SCALE = 2.5f;
const float EVIL_LEASH_TEXTURE_V0 = 0.375f;
const float EVIL_LEASH_TEXTURE_V1 = 0.5f;
const float EVIL_LEASH_RADIUS = 0.15f;
const float GOOD_LEASH_TEXTURE_V0 = 0.25f;
const float GOOD_LEASH_TEXTURE_V1 = 0.375f;
const float GOOD_LEASH_RADIUS = 0.225f;
const float ROPE_LEASH_TEXTURE_V0 = 0.125f;
const float ROPE_LEASH_TEXTURE_V1 = 0.25f;
const float ROPE_LEASH_RADIUS = 0.15f;
} // namespace

// BW1W120 005d9510 BW1M119 inlined
void GInterface::SetLocalLeashFromInterfaceStatus()
{
	GLeashStatus* leash_status = status->LeashStatus;
	LocalLeash->RestLength = leash_status->HalfLeashLength;
	LocalLeash->TautLength = leash_status->LeashLength;
	LocalLeash->TextureScale = LEASH_TEXTURE_SCALE;
	LocalLeash->UnusedStyleFlag = false;
	switch (leash_status->LeashType)
	{
	case LEASH_TYPE_EVIL:
		LocalLeash->TextureV0 = EVIL_LEASH_TEXTURE_V0;
		LocalLeash->TextureV1 = EVIL_LEASH_TEXTURE_V1;
		LocalLeash->Radius = EVIL_LEASH_RADIUS;
		break;
	case LEASH_TYPE_GOOD:
		LocalLeash->TextureV0 = GOOD_LEASH_TEXTURE_V0;
		LocalLeash->TextureV1 = GOOD_LEASH_TEXTURE_V1;
		LocalLeash->Radius = GOOD_LEASH_RADIUS;
		break;
	default:
		LocalLeash->TextureV0 = ROPE_LEASH_TEXTURE_V0;
		LocalLeash->TextureV1 = ROPE_LEASH_TEXTURE_V1;
		LocalLeash->Radius = ROPE_LEASH_RADIUS;
		break;
	}
}

// BW1W120 005d94a0 BW1M119 01033e80
void GInterface::UpdateLocalLeashesFromInterfaceStatus()
{
	GPlayer* player = NULL;
	while ((player = GGame::g_game->GetNextPlayer(player)) != NULL)
	{
		GInterfaceStatus* interface_status = NULL;
		while ((interface_status = player->GetNextInterfaceStatus(interface_status)) != NULL)
		{
			if (interface_status->LeashStatus->Activated)
			{
				interface_status->GetInterface()->SetLocalLeashFromInterfaceStatus();
			}
		}
	}
}

// Where the cursor is on the screen decides what it is over in the world.
// BW1W120 005d5980 BW1M119 01025e60
bool32_t GInterface::SendScreenCursorCollision(LHCoord* position)
{
	MapCoords coords;
	float     depth = 0.0f;
	if (GGame::g_game->landscape.GetMapCoordFromScreenCoord(position, &coords, &depth))
	{
		Collide.pos = coords;
		Collide.PosDistance = depth + CURSOR_COLLIDE_DISTANCE_BIAS;
		interface_collide.pos = coords;
		interface_collide.PosDistance = Collide.PosDistance;
		return true;
	}
	interface_collide.pos.SetToZero();
	interface_collide.PosDistance = FLT_MAX;
	return false;
}

namespace
{
// A message that has been processed asks for the interface action to run, unless it was just the cursor moving.
const bool    MESSAGE_RUNS_INTERFACE_ACTION[_INTERFACE_MESSAGE_TYPES_COUNT] = {false, true, true, true,
                                                                               true,  true, true, false};
const uint8_t INTERFACE_LOCK_MASK = 0xff;
const uint8_t INTERFACE_LOCK_LANDSCAPE = 0x1;
const uint8_t CLICK_FLAG_APPLY_BUTTON_DOWN = 0x1;
const uint8_t CLICK_FLAG_MOVE_BUTTON_DOWN = 0x2;
// Set together with Apply when the apply button was double clicked.
const uint8_t DOUBLE_APPLY_FLAG = 0x2;

// Buttons only count when nothing locks the interface, or only the landscape does.
bool InterfaceAcceptsButtons(const GInterfaceFlags& flags)
{
	uint8_t locks = flags.Flags & INTERFACE_LOCK_MASK;
	return locks == 0 || (locks & INTERFACE_LOCK_LANDSCAPE);
}
} // namespace

// The first byte of the flags says what is locking the interface, if anything.
// BW1W120 005d9a10 BW1M119 010987d0
void GInterface::PreMessageProcess()
{
	if (flags.Flags & INTERFACE_LOCK_MASK)
	{
		return;
	}
	flags.Flags = 0;
}

// BW1W120 005d98e0 BW1M119 010a0c10
bool32_t GInterface::MessageSetSelect()
{
	if (InterfaceAcceptsButtons(flags))
	{
		flags.Select = 1;
	}
	flags.ClickFlags |= CLICK_FLAG_MOVE_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9900 BW1M119 010a0d50
bool32_t GInterface::MessageSetSelectLockOff()
{
	flags.SelectLockOff = 1;
	flags.ClickFlags &= ~CLICK_FLAG_MOVE_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9910 BW1M119 01370ca0
bool32_t GInterface::MessageSetApply()
{
	if (InterfaceAcceptsButtons(flags))
	{
		flags.Apply = 1;
	}
	flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9930 BW1M119 01370ad0
bool32_t GInterface::MessageSetDoubleApply()
{
	if (InterfaceAcceptsButtons(flags))
	{
		flags.field_0x9_2 |= DOUBLE_APPLY_FLAG;
		flags.Apply = 1;
		flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON_DOWN;
	}
	flags.ClickFlags |= CLICK_FLAG_APPLY_BUTTON_DOWN;
	return true;
}

// BW1W120 005d9960 BW1M119 01370c30
bool32_t GInterface::MessageSetApplyLockOff()
{
	flags.ApplyLockOff = 1;
	flags.ClickFlags &= ~CLICK_FLAG_APPLY_BUTTON_DOWN;
	return true;
}

// BW1W120 005d99c0 BW1M119 010a0cb0
bool32_t GInterface::MessageSetScrollZoomToPos()
{
	if (IsActive() && ActionState != INTERFACE_ACTION_STATE_GUI)
	{
		flags.DoubleClicked = 1;
	}
	return true;
}

// BW1W120 005d9970 BW1M119 0100f560
bool32_t GInterface::MessageSetScreenCursorXY(LHCoord* position)
{
	ScreenCursorChangeXY.x = position->x - ScreenCursorXY.x;
	ScreenCursorChangeXY.y = position->y - ScreenCursorXY.y;
	ScreenCursorXY = *position;
	if (ScreenCursorChangeXY.x != 0 || ScreenCursorChangeXY.y != 0)
	{
		GGame::g_game->help_profile->Trigger(HELP_EVENT_TYPE_1);
	}
	return true;
}

// BW1W120 005d99e0 BW1M119 0109bda0
bool32_t GInterface::LocalMessageSetScreenCursorXY(LHCoord* position)
{
	LocalScreenCursorXY = *position;
	SendScreenCursorCollision(position);
	AddToRSystem(position);
	return true;
}

// Does what one message says, and runs the interface action when the message needs it to.
// BW1W120 005d9bc0 BW1M119 01096580
bool32_t GInterface::ProcessMessage(GInterfaceMessage* message)
{
	if (!(flags.Flags & INTERFACE_LOCK_MASK))
	{
		Collide = message->Collide;
	}

	switch (message->Message)
	{
	case INTERFACE_MESSAGE_TYPES_0:
		MessageSetScreenCursorXY(&message->Position);
		LocalMessageSetScreenCursorXY(&message->Position);
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_PRESSED:
		MessageSetSelect();
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_RELEASED:
		MessageSetSelectLockOff();
		break;
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_PRESSED:
		MessageSetApply();
		break;
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_RELEASED:
		MessageSetApplyLockOff();
		break;
	case INTERFACE_MESSAGE_TYPES_MOVE_BUTTON_DOUBLE_CLICK:
		MessageSetScrollZoomToPos();
		break;
	case INTERFACE_MESSAGE_TYPES_APPLY_BUTTON_DOUBLE_CLICK:
		MessageSetDoubleApply();
		break;
	default:
		break;
	}

	if (!MESSAGE_RUNS_INTERFACE_ACTION[message->Message] && !flags.IsSelect())
	{
		return false;
	}
	InterfaceActionProcess();
	return true;
}

// BW1W120 005d9a20 BW1M119 01074d60
void GInterface::ProcessMessageBuffer()
{
	GInterfaceCollide saved_collide = Collide;
	bool32_t          processed = false;

	if (IsPlayBack(0))
	{
		BW1_UNIMPLEMENTED("replaying recorded interface messages");
	}
	else
	{
		for (unsigned short index = 0; index < MessageBuffers.Count; index++)
		{
			PreMessageProcess();
			GInterfaceMessage* message = &MessageBuffers.Messages[index];
			if (MessageBuffers.IsRecording)
			{
				BW1_UNIMPLEMENTED("recording interface messages");
			}
			processed |= ProcessMessage(message);
		}
	}
	if (!processed)
	{
		InterfaceActionProcess();
	}
	MessageBuffers.Count = 0;
	if (flags.Flags & INTERFACE_LOCK_MASK)
	{
		saved_collide.SetObject(Collide.object, FLT_MAX);
	}
	Collide = saved_collide;
}

// BW1W120 005cead0 BW1M119 0109be40
void GInterface::AddToRSystem(LHCoord* coord)
{
	if ((GGame::g_game->GameFlags & GAME_FLAG_PAUSED) || PowerUpCooldown > 0.0f)
	{
		return;
	}
	LHPoint world_point;
	if (GGame::g_game->landscape.GetLHPointFromScreenCoord(coord, &world_point, NULL) &&
	    (fabsf(world_point.x) > GESTURE_POSITION_EPSILON || fabsf(world_point.y) > GESTURE_POSITION_EPSILON ||
	     fabsf(world_point.z) > GESTURE_POSITION_EPSILON))
	{
		GGame::g_game->gesture_system->AddPoint(&world_point, coord);
	}
	else if (GGame::g_game->gesture_system->PointCount)
	{
		GGame::g_game->gesture_system->RepeatPoint(coord);
	}
}
