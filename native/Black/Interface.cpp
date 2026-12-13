// Native, non-matching implementations of GInterface functions that upstream has not decompiled yet.
#include <float.h>
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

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
#include <Black/SpellSystemInfo.h>
#include <Black/CreatureMental.h>
#include <Black/TownDesireFlags.h>
#include <Black/Villager.h>
#include <Black/Camera.h>
#include <Black/CameraMode.h>
#include <Black/ControlMap.h>
#include <Black/Creature.h>
#include <Black/Creature3D.h>
#include <Black/Game3DObject.h>
#include <Black/MultiMapFixed.h>
#include <Black/Object.h>
#include <Black/ParticleContainer.h>
#include <Black/DisplayGesture.h>
#include <Black/PSysHandFX.h>
#include <Black/GestureSystem.h>
#include <Black/GestureSystemData.h>
#include <Black/GestureSystemDataList.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedInfo.h>
#include <Black/SpellSystemInfo.h>
#include <Black/alexmfc.h>
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>

#include <math.h>

#define LEASH_HIDE_FIZZ_LEVEL 0.4f
#define LEASH_HALF                    0.5f
#define LEASH_SECONDS_PER_MILLISECOND 0.001f

// BW1W120 005ce130 BW1M119 01363f90
GInterface::GInterface()
{
	Limits.Clear();
	PlayBackFirstTurn = 0;
	PlayBackStartTime = 0;
	memset(PowerUpGestures, 0, sizeof(PowerUpGestures));
	SpellSelectionGesture = 0;
	SpellGestureReady = false;
	SpellGesturePos = LHPoint(0.0f, 0.0f, 0.0f);
	SpellGestureSize = 0.0f;
	SpellGestureType = 0;
	SpellGestureTime = 0.0f;
	SpellGesturePacket.Clear();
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

// BW1W120 005ce3a0 BW1M119 01363e50
GInterface::~GInterface() {}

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

// BW1W120 005cedc0 BW1M119 01362540
void GInterface::SetActive(bool32_t active)
{
	if (GGame::g_game->help_system != NULL)
	{
		GGame::g_game->help_system->SkipNextClick = flags.Select == 1;
	}
	Limits.Inactive = !active;
	flags.ClearDoubleClicked();
	InterfaceActionForceToNormal();
	ResetActionState();
	StopAllImmersion();
}

// BW1W120 005cee20 BW1M119 01362470
bool32_t GInterface::InGameEditor() const
{
	return false;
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

// BW1W120 005cedb0 BW1M119 01086500
void GInterface::ProcessFrameUpdates()
{
	ProcessMessageBuffer();
}

// BW1W120 005d9a20 BW1M119 01074d60
void GInterface::ProcessMessageBuffer()
{
	GInterfaceCollide saved_collide = Collide;
	bool32_t          processed = false;

	if (IsPlayBack(0))
	{
		NextPlayBack(false, &processed);
	}
	else
	{
		for (unsigned short index = 0; index < MessageBuffers.Count; index++)
		{
			PreMessageProcess();
			GInterfaceMessage* message = &MessageBuffers.Messages[index];
			MessageBuffers.RecordCheck(message);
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

// Bit of GInterfaceFlags::ClickFlags set while a spell is being chosen.
static const uint8_t SPELL_SELECTION_CLICK_FLAG = 0x1;

// Seconds a recognised spell gesture stays valid for.
static const float SPELL_GESTURE_TIMEOUT_SECONDS = 5.0f;
// Seconds after a recognised gesture before the next one is read.
static const float GESTURE_COOLDOWN_SECONDS = 0.4f;
static const float SECONDS_PER_MILLISECOND = 0.001f;

enum GESTURE_DISPLAY_ORDER
{
	GESTURE_DISPLAY_ORDER_NONE = 0,
	GESTURE_DISPLAY_ORDER_LEASH = 2,
	GESTURE_DISPLAY_ORDER_SPELL = 8,
	GESTURE_DISPLAY_ORDER_ALTERNATE_SPELL = 9,
	GESTURE_DISPLAY_ORDER_PREVIOUS_SPELL = 10,
	GESTURE_DISPLAY_ORDER_HAND_EFFECT = 12,
};

// The hand effects are declared as the opaque HandFX; PHandFX is the class that implements them.
static void RemoveFromHandVisual(CHand* hand)
{
	reinterpret_cast<PHandFX*>(hand->HandFx)->DoRemoveFromHandVisual();
}

// BW1W120 005cef50 BW1M119 010210b0
bool32_t GInterface::IsSpellSelectionSystem()
{
	SpellSeed* seed = GetSpellSeedInHand();
	return seed != NULL && seed->DrawnInHand && seed->HandDrawDelay == 0 && seed->Icon.Get() != NULL;
}

// BW1W120 005cf1c0 BW1M119 01077c70
bool32_t GInterface::IsPowerUpSystem()
{
	field_0x364 = field_0x364 && status->IsHandReadyForObject();
	return field_0x364;
}

// BW1W120 005cefb0 BW1M119 0107c1d0
bool32_t GInterface::IsLeashSelectionSystem()
{
	Creature* creature = GGame::g_game->MyPlayer()->GetCreature();
	if (creature == NULL || (!SelectingLeashType && creature->GetInterfaceStatusLeashOn() != status))
	{
		field_0x371 = false;
	}
	return field_0x371;
}

// BW1W120 005cf2d0 BW1M119 01081940
bool32_t GInterface::CanPlayerGestureWhenCameraMoving()
{
	CameraMode* mode = GGame::g_game->GetCamera()->GetCurrentMode();
	return mode != NULL && mode->CanPlayerGestureWhenCameraMoving();
}

// BW1W120 005cf220 BW1M119 inlined
bool32_t GInterface::IsGestureRecognised(long gesture)
{
	GGame::g_game->gesture_system_data->CalculateContent(GGame::g_game->gesture_system);
	return GGame::g_game->gesture_system_data_list->MatchGestureForResult(gesture, GGame::g_game->gesture_system_data,
	                                                                      GGame::g_game->gesture_system_result) != 0;
}

// BW1W120 005ce420 BW1M119 inlined
void GInterface::FinishGesture(bool recognised)
{
	if (recognised)
	{
		BW1_UNIMPLEMENTED("GInterface::FinishGesture showing the recognised gesture");
		StartImmersion(IMMERSION_EFFECT_TYPE_GESTURE_SUCCESS, IMM_EFFECT_DONT_CHANGE);
	}
	GGame::g_game->gesture_system->Reset();
	PowerUpCooldown = GESTURE_COOLDOWN_SECONDS;
}

// BW1W120 005cef80 BW1M119 inlined
void GInterface::StartLeashTypeSelection()
{
	field_0x374 = 0;
	field_0x364 = 0;
	field_0x371 = true;
}

// BW1W120 005cf010 BW1M119 013620e0
bool32_t GInterface::StartSpellSelectionSystem(long gesture)
{
	if (!InitSpellSelectionSystem(gesture))
	{
		return false;
	}
	flags.field_0x10_3 |= SPELL_SELECTION_CLICK_FLAG;
	return true;
}

// BW1W120 005cf300 BW1M119 0106bef0
void GInterface::ProcessPowerUpSystem()
{
	GGame*                 game = GGame::g_game;
	GestureSystem*         gesture_system = game->gesture_system;
	GestureSystemDataList* gesture_list = game->gesture_system_data_list;

	if (game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL || (status->Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT) ||
	    !IsActive() || status->ObjectInteract != NULL || SetupBox::Showing)
	{
		gesture_system->Reset();
		return;
	}

	Object* hand_object = status->GetFirstObjectInCurrentHand();
	Object* hovered = Collide.object;
	if (hand_object != NULL && hovered != NULL)
	{
		SpellSeed* hand_seed = hand_object->IsSpellSeed();
		bool       over_fire_ball = hovered->IsMagicFireBall();
		if (hand_seed != NULL &&
		    GSpellSeedInfo::GetTypeFromInfo(hand_seed->GetSpellSeedInfo()) == SPELL_SEED_TYPE_FIRE && over_fire_ball)
		{
			InterfaceActionHandObjectApplyToObject();
		}
	}

	if (game->GetCamera()->IsMoving() && (LH3DCameraChecker::g_first == NULL || !LH3DCameraChecker::g_activated) &&
	    !CanPlayerGestureWhenCameraMoving())
	{
		gesture_system->Reset();
	}

	if (!game->InGameTurn && PowerUpCooldown > 0.0f)
	{
		PowerUpCooldown -= LH3DTech::g_game_time_inc * SECONDS_PER_MILLISECOND;
	}

	LookingForArray looking_for;
	for (long i = 0; i < LOOKING_FOR_COUNT; i++)
	{
		looking_for.Entries[i].Order = GESTURE_DISPLAY_ORDER_NONE;
		looking_for.Entries[i].SpellSeed = -1;
		looking_for.Entries[i].Leash = -1;
		looking_for.Entries[i].PowerUp = -1;
	}

	if (SpellGestureReady)
	{
		if (!game->InGameTurn)
		{
			SpellGestureTime += LH3DTech::g_game_time_inc * SECONDS_PER_MILLISECOND;
		}
		if (SpellGestureTime > SPELL_GESTURE_TIMEOUT_SECONDS)
		{
			SpellGestureReady = false;
		}
	}

	Creature* creature = game->MyPlayer()->GetCreature();

	if (flags.Apply)
	{
		SpellSeed* seed = GetSpellSeedInHand();
		if (seed != NULL)
		{
			long gesture = seed->GetSpellSeedInfo()->HandEffect;
			if (gesture != 0 && !SpellGestureReady)
			{
				looking_for.Entries[gesture].Order = GESTURE_DISPLAY_ORDER_HAND_EFFECT;
				if (IsGestureRecognised(gesture))
				{
					gesture_list->CalculateGesturePacket(gesture_system, game->gesture_system_data,
					                                     game->gesture_system_result, &SpellGesturePacket);
					SpellGesturePos = SpellGesturePacket.Position;
					SpellGestureSize = SpellGesturePacket.Size;
					SpellGestureType = gesture;
					SpellGesturePacket.Gesture = gesture;
					SpellGestureReady = true;
					SpellGestureTime = 0.0f;
					FinishGesture(true);
				}
			}
		}
	}

	bool fighting = false;
	bool handled = false;
	if (creature != NULL && creature->IsFighting())
	{
		fighting = true;
		if (ActionState == INTERFACE_ACTION_STATE_FIGHTING)
		{
			if (game->control_map->IsActionPerformed(BINDABLE_ACTION_MOVE))
			{
				gesture_system->Reset();
				return;
			}
			field_0x371 = false;
			field_0x364 = 0;
			handled = DoCreatureFightSelectionSystem(looking_for);
		}
	}
	if (!fighting || ActionState != INTERFACE_ACTION_STATE_FIGHTING)
	{
		if (IsSpellSelectionSystem())
		{
			field_0x371 = false;
			field_0x364 = 0;
			handled = DoSpellSelectionSystem(looking_for);
		}
		else if (IsPowerUpSystem())
		{
			field_0x371 = false;
			handled = DoPowerUpSystem(looking_for);
		}
		else if (IsLeashSelectionSystem())
		{
			handled = DoLeashSelectionSystem(looking_for);
		}
	}
	if (handled)
	{
		return;
	}

	if (!IsSpellSelectionSystem())
	{
		if (status->ObjectHeldInHand())
		{
			Object* held = status->GetFirstObjectInCurrentHand();
			if (InInfluence && held != NULL && held->ValidToShakeFromHand() == 1)
			{
				looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
				if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
				{
					RemoveFromHandVisual(hand.Get());
					FinishGesture(false);
					InterfaceActionSetEmptyHandPacket();
					return;
				}
			}
		}
		else if (status->LeashStatus->Activated && status->LeashStatus->ObjectAttachedTo == NULL)
		{
			looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
			if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
			{
				RemoveFromHandVisual(hand.Get());
				FinishGesture(false);
				game->SetPacket(PACKET_TYPE_TOGGLE_LEASH);
				return;
			}
		}
		else if (GetPlayer()->GetHasSpellCharging(status))
		{
			looking_for.Entries[GESTURE_TYPE_SCRIBBLE].Order = GESTURE_DISPLAY_ORDER_NONE;
			if (IsGestureRecognised(GESTURE_TYPE_SCRIBBLE))
			{
				RemoveFromHandVisual(hand.Get());
				FinishGesture(false);
				game->SetPacket(PACKET_TYPE_CANCEL_SPELL_CHARGING);
				return;
			}
		}
	}

	GSpellSystemInfo& system_info = GSpellSystemInfo::Infos[0];
	long              spell_gesture = system_info.SpellGesture;
	long              alternate_gesture = system_info.AlternateSpellGesture;
	long              previous_gesture = system_info.PreviousSpellGesture;
	if (!fighting && status->IsHandReadyForObject())
	{
		long recognised = 0;
		if (GetPlayer()->ValidForRequestSpell(status, (GESTURE_TYPE)spell_gesture) == 1 &&
		    (!field_0x364 || field_0x36c != spell_gesture))
		{
			looking_for.Entries[spell_gesture].Order = GESTURE_DISPLAY_ORDER_SPELL;
			if (IsGestureRecognised(spell_gesture))
			{
				recognised = spell_gesture;
			}
		}
		if (recognised == 0 && GetPlayer()->ValidForRequestSpell(status, (GESTURE_TYPE)alternate_gesture) == 1 &&
		    (!field_0x364 || field_0x36c != alternate_gesture))
		{
			looking_for.Entries[alternate_gesture].Order = GESTURE_DISPLAY_ORDER_ALTERNATE_SPELL;
			if (IsGestureRecognised(alternate_gesture))
			{
				recognised = alternate_gesture;
			}
		}
		if (recognised != 0)
		{
			if (!StartSpellSelectionSystem(recognised))
			{
				return;
			}
			FinishGesture(true);
			game->help_profile->Trigger(HELP_EVENT_TYPE_15);
			SpellGesturePacket.Gesture = 0;
			return;
		}
	}

	if (!fighting && previous_gesture != 0 && !IsPowerUpSystem() && status->IsHandReadyForObject() &&
	    GetPlayer()->ValidForRequestSpellPrevious(status))
	{
		looking_for.Entries[previous_gesture].Order = GESTURE_DISPLAY_ORDER_PREVIOUS_SPELL;
		looking_for.Entries[previous_gesture].SpellSeed = status->GetLastSpellGained();
		if (IsGestureRecognised(previous_gesture))
		{
			FinishGesture(true);
			game->help_profile->Trigger(HELP_EVENT_TYPE_14);
			SpellGesturePacket.Gesture = 0;
			game->SetPacket(PACKET_TYPE_REQUEST_SPELL_PREVIOUS, 0L, 0L);
			return;
		}
	}

	long leash_gesture = system_info.LeashGesture;
	if (creature != NULL && !fighting && !IsLeashSelectionSystem() && !IsPowerUpSystem())
	{
		GInterfaceStatus* leash_on = creature->GetInterfaceStatusLeashOn();
		int               leashes = creature->GetNumLeashesKnowsAbout();
		if (((leash_on == status && leashes > 1) || (leash_on == NULL && leashes >= 1)) && leash_gesture != 0)
		{
			looking_for.Entries[leash_gesture].Order = GESTURE_DISPLAY_ORDER_LEASH;
			looking_for.Entries[leash_gesture].Leash = status->LeashStatus->LeashType;
			if (IsGestureRecognised(leash_gesture))
			{
				FinishGesture(true);
				SpellGesturePacket.Gesture = 0;
				if (creature->GetInterfaceStatusLeashOn() == NULL)
				{
					game->SetPacket(PACKET_TYPE_TOGGLE_LEASH);
					if (creature->GetNumLeashesKnowsAbout() > 1)
					{
						SelectingLeashType = true;
						StartLeashTypeSelection();
					}
				}
				else if (creature->GetNumLeashesKnowsAbout() > 1)
				{
					SelectingLeashType = false;
					StartLeashTypeSelection();
				}
			}
		}
	}

	DisplayGestures::SetLookingFor(looking_for);
}

namespace
{
bool IsDiscipleVillager(Object* object)
{
	return object != NULL && object->IsVillager(NULL) && ((Villager*)object)->IsDisciple();
}
} // namespace

// BW1W120 005ce9e0 BW1M119 0107de50
void GInterface::PreDrawProcess()
{
	UpdateHandRenderCollide();
	Object* object = status->GetFirstObjectInCurrentHand();
	if (!IsDiscipleVillager(object))
	{
		object = Collide.object;
	}
	if (IsDiscipleVillager(object))
	{
		Villager* villager = (Villager*)object;
		villager->ShowDiscipleIcon((VILLAGER_DISCIPLE)villager->DiscipleType);
	}
	if (!(flags.Flags & INTERFACE_LOCK_MASK))
	{
		Collide.pos.SetToZero();
		Collide.PosDistance = FLT_MAX;
		Collide.ClearObject();
		Collide.ClearBubble();
		Collide.ClearLeash();
	}
	SendScreenCursorCollision(&LocalScreenCursorXY);
}

// BW1W120 005d9310 BW1M119 01034250
void GInterface::DrawAllLeashes()
{
	GGame*      game = GGame::g_game;
	GInterface* my_interface = game->MyInterface();

	GPlayer* player = NULL;
	while ((player = game->GetNextPlayer(player)) != NULL)
	{
		GInterfaceStatus* interface_status = NULL;
		while ((interface_status = player->GetNextInterfaceStatus(interface_status)) != NULL)
		{
			if (!interface_status->LeashStatus->Activated)
			{
				continue;
			}
			bool32_t hidden_by_script = !game->script->DrawLeash;
			if (game->help_system->WideScreen && game->help_system->WideScreenControl && hidden_by_script)
			{
				continue;
			}
			GInterface* leash_interface = interface_status->GetInterface();
			if (leash_interface == my_interface && player->GetRenderHand()->CursorOn && hidden_by_script)
			{
				continue;
			}
			if (player == game->MyPlayer() && my_interface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
			{
				continue;
			}
			Creature* creature = player->GetCreature();
			if (creature == NULL || creature->GetFizzCurr() < LEASH_HIDE_FIZZ_LEVEL || player == game->MyPlayer())
			{
				leash_interface->LocalLeash->Draw();
			}
		}
	}

	if (game->script->DrawLeash && my_interface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
	{
		my_interface->Leash0x19c->Draw();
		my_interface->Leash0x1a0->Draw();
	}
}

// BW1W120 005d0610 BW1M119 inlined
void GInterface::UpdateHandRenderCollide()
{
	interface_collide.pos = Collide.pos;
	interface_collide.PosDistance = Collide.PosDistance;
	interface_collide.object = Collide.object;
	interface_collide.ObjectDistance = Collide.ObjectDistance;
	interface_collide.bubble = Collide.bubble;
	interface_collide.BubbleDistance = Collide.BubbleDistance;
	interface_collide.leash = Collide.leash;
	interface_collide.LeashDistance = Collide.LeashDistance;
	interface_collide.ValidateObject();
}

// Moves the leashes of everybody who is holding one.
// BW1W120 005d9130 BW1M119 01033f60
void GInterface::UpdateAllLeashes()
{
	GGame* game = GGame::g_game;
	float  seconds = game->TimeInc * LEASH_SECONDS_PER_MILLISECOND;

	GPlayer* player = NULL;
	while ((player = game->GetNextPlayer(player)) != NULL)
	{
		GInterfaceStatus* interface_status = NULL;
		while ((interface_status = player->GetNextInterfaceStatus(interface_status)) != NULL)
		{
			if (interface_status->LeashStatus->Activated && player->GetCreature() != NULL)
			{
				LH3DCreature* creature3d = player->GetCreature()->GetCreature3D();
				LHPoint       creature_point = creature3d->TransformedMatrices[creature3d->HeadGrowBone].GetPos();
				LHPoint       start_point;
				interface_status->GetInterface()->GetLeashStartPoint(&start_point, false);
				interface_status->GetInterface()->LocalLeash->Update(&creature_point, &start_point, seconds);
			}
		}
	}

	GInterface* my_interface = game->MyInterface();
	if (my_interface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
	{
		GameThingWithPos* attached = my_interface->status->LeashStatus->ObjectAttachedTo;
		LHPoint           hand_point = my_interface->hand.Get()->position;
		LH3DCreature*     creature3d = game->MyPlayer()->GetCreature()->GetCreature3D();
		if (attached != NULL)
		{
			LHPoint attached_point = attached->Pos.ConvertToLHPoint();
			LHPoint creature_point = creature3d->TransformedMatrices[creature3d->HeadGrowBone].GetPos();
			my_interface->Leash0x19c->Update(&creature_point, &hand_point, seconds);
			my_interface->Leash0x1a0->Update(&attached_point, &hand_point, seconds);
		}
	}
}

// Runs after the frame is drawn, which is when the positions of the creature's body are up to date.
// BW1W120 005ceab0 BW1M119 0107ff30
void GInterface::PostDrawProcess()
{
	UpdateAllLeashes();
	UpdateInterfaceCollide();
	UpdateCollideImmersion();
}

// Starts the fight of the creature that is fighting with the spot on the land, or shows that it cannot.
// BW1W120 005da4d0 BW1M119 01371ec0
bool32_t GInterface::SelectMapCoordToFight(const MapCoords& coords)
{
	Creature* fighter = GetFightingObject();
	InterfaceActionApplyRecievedPacket();
	if (fighter != NULL && fighter->IsAvailable() && fighter->ValidToSelectFightThisToMapCoord(status, coords) == 1)
	{
		return fighter->SelectFightThisToMapCoord(status, coords) == 1;
	}
	GParticleContainer::CreateSpotVisual(coords, SPOT_VISUAL_COMMAND_FAIL, 1.0f, fighter);
	return true;
}

// Fights with the spot on the land that was selected, or shows that it cannot.
// BW1W120 005da590 BW1M119 01371d30
bool32_t GInterface::ApplyMapCoordToFight(const MapCoords& coords)
{
	Creature* fighter = GetFightingObject();
	InterfaceActionApplyRecievedPacket();
	if (fighter != NULL && fighter->IsAvailable() && fighter->ValidToApplyFightThisToMapCoord(status, coords) == 1)
	{
		return fighter->ApplyFightThisToMapCoord(status, coords) == 1;
	}
	GParticleContainer::CreateSpotVisual(coords, SPOT_VISUAL_COMMAND_FAIL, 1.0f, fighter);
	return true;
}

// BW1W120 005dbf40 BW1M119 0100f650
void GInterface::UpdateStatusInfo(const MapCoords& coords, const LHPoint& velocity, const LHPoint& direction,
                                  const LHPoint& up, unsigned char sequence)
{
	status->UpdateInfo(coords, velocity, direction, up, sequence);
}

// BW1W120 005dbf70 BW1M119 01004900
void GInterface::UpdateStatusInfo(const MapCoords& coords, const LHPoint& point)
{
	status->UpdateHandInfo(coords, point);
}

// BW1W120 005dbf90 BW1M119 01001d80
void GInterface::UpdateStatusInfo(const LHPoint& camera_pos, const LHPoint& camera_focus)
{
	status->UpdateCameraInfo(camera_pos, camera_focus);
}

// How many interfaces a player can own, the real ones that is.
#define PLAYER_REAL_INTERFACE_COUNT 0x12

static void ValidateAllInterfaceStatus()
{
	for (GPlayer* player = GGame::g_game->GetNextPlayer(NULL); player != NULL;
	     player = GGame::g_game->GetNextPlayer(player))
	{
		for (unsigned long index = 0; index < PLAYER_REAL_INTERFACE_COUNT; index++)
		{
			GInterface* real_interface = player->GetRealInterface(index);
			if (real_interface != NULL)
			{
				real_interface->status->Process();
			}
		}
	}
}

// BW1W120 005ce750 BW1M119 013636d0
void GInterface::UnInit()
{
	if (status != NULL)
	{
		status->UnInit();
		status->ToBeDeleted(0);
		status = NULL;
	}
	if (liquid_particle_group != NULL)
	{
		if (LiquidParticleGroup::first == liquid_particle_group)
		{
			LiquidParticleGroup::first = liquid_particle_group->next;
		}
		else
		{
			LiquidParticleGroup* previous = LiquidParticleGroup::first;
			while (previous != NULL && previous->next != liquid_particle_group)
			{
				previous = previous->next;
			}
			if (previous != NULL)
			{
				previous->next = liquid_particle_group->next;
			}
		}
		delete liquid_particle_group;
		liquid_particle_group = NULL;
	}
}

// BW1W120 005ce480 BW1M119 01363bb0
void GInterface::ToBeDeleted(int delete_now)
{
	CHand* old_hand = hand.Get();
	if (old_hand != NULL)
	{
		delete old_hand;
		hand.Clear();
	}
	UnInit();
	GameThingWithPos::ToBeDeleted(delete_now);
}

// BW1W120 005cec50 BW1M119 01362d00
int GInterface::Get3DSoundPos(LHPoint* sound_pos)
{
	GestureSystem* gesture_system = GGame::g_game->gesture_system;
	if (gesture_system->GetPointCount() != 0)
	{
		*sound_pos = *gesture_system->GetWorldPoint(gesture_system->GetPointCount() - 1);
	}
	return true;
}

// BW1W120 005ced10 BW1M119 013629e0
Object* GInterface::GetInteractObject()
{
	Object* object = Collide.object;
	if (object != NULL && (object->Flags & GAME_THING_WITH_POS_FLAG_INTERACTING) && object->ValidAsInterfaceTarget())
	{
		return Collide.object;
	}
	return NULL;
}

// BW1W120 005ced60 BW1M119 01362920
Object* GInterface::RemoveFromCurrentHand()
{
	Object* object = status->RemoveFromCurrentHand();
	if (object != NULL && GGame::g_game->MyInterface() == this && !status->HandHoldingSomething)
	{
		GGame::g_game->MyInterface()->hand.Get()->ThrowObject();
	}
	return object;
}

// BW1W120 005d0510 BW1M119 01360310
void GInterface::ResolveLoad()
{
	field_0x4c = 0;
	interface_collide.pos.SetToZero();
	interface_collide.PosDistance = FLT_MAX;
	interface_collide.ClearObject();
	interface_collide.ClearBubble();
	interface_collide.ClearLeash();
}

// BW1W120 005d0560 BW1M119 01360280
void GInterface::ResolveLoadForCreature()
{
	InterfaceActionForceToNormal();
	status->LeashStatus->ResolveLoadForCreature();
	status->Flags &= ~GAME_THING_WITH_POS_FLAG_LOCKED_SELECT;
}

// BW1W120 005d05f0 BW1M119 01360150
void GInterface::Validate()
{
	InterfaceActionValidateObjectsForStates();
	ValidateAllInterfaceStatus();
}

// BW1W120 005d06e0 BW1M119 0135ff10
void GInterface::ToggleLeash()
{
	Creature* creature = GetPlayer()->GetCreature();
	if (creature == NULL || !creature->IsAvailable())
	{
		return;
	}
	GInterfaceStatus* leash_owner = creature->GetInterfaceStatusLeashOn();
	if (!creature->LeashEnabled[LEASH_TYPE_ROPE] || (leash_owner != NULL && leash_owner != status))
	{
		return;
	}
	GLeashStatus* leash_status = status->LeashStatus;
	if (leash_status->ObjectAttachedTo != NULL)
	{
		if (dynamic_cast<TownDesireFlags*>(leash_status->ObjectAttachedTo) != NULL)
		{
			creature->mind->TownDesireToHelp = TOWN_DESIRE_INFO_NONE;
			creature->mind->CanChooseTownDesireToHelp = true;
		}
		leash_status->ObjectAttachedTo = NULL;
		status->GetInterface()->StartImmersion(IMMERSION_EFFECT_TYPE_LEASH_PULL, IMM_EFFECT_DONT_CHANGE);
	}
	else
	{
		leash_status->SetOn(creature, !leash_status->Activated);
	}
}

// BW1W120 005d0730 BW1M119 0135feb0
Object* GInterface::GetLastRClickedObject()
{
	return (Object*)LastRClickedObject.GetBase();
}

// BW1W120 005d03d0 BW1M119 013607c0
void GInterface::KeyBoardStartSpellSelectionSystem()
{
	if (!IsPowerUpSystem() && status->IsHandReadyForObject())
	{
		StartSpellSelectionSystem(GSpellSystemInfo::GetInfo()->SpellGesture);
	}
}

// BW1W120 005d0410 BW1M119 013606d0
void GInterface::KeyBoardRepeatSpell()
{
	if (!IsPowerUpSystem() && status->IsHandReadyForObject() && GetPlayer()->ValidForRequestSpellPrevious(status))
	{
		GGame::g_game->SetPacket(PACKET_TYPE_REQUEST_SPELL_PREVIOUS, 0L, 0L);
	}
}

// BW1W120 005d5a30 BW1M119 0136d240
bool32_t GInterface::SendBubbleCollision(Bubble* bubble, float distance)
{
	if (!(flags.Flags & INTERFACE_LOCK_MASK))
	{
		if (Collide.BubbleDistance <= distance)
		{
			return false;
		}
		Collide.bubble = bubble;
		Collide.BubbleDistance = distance;
	}
	return true;
}

// BW1W120 005d95e0 BW1M119 0136f9b0
float GInterface::GetLocalLeashAppliedForce()
{
	return LocalLeash->Tautness;
}

// Where the far end of the leash is: on whatever it is attached to, else on the hand.
// BW1W120 005d8ea0 BW1M119 0136ffa0
void GInterface::GetLeashStartPoint(LHPoint* point, bool use_safe_buffer)
{
	GameThingWithPos* attached = status->LeashStatus->ObjectAttachedTo;
	if (attached == NULL)
	{
		if (GGame::g_game->MyInterface() != this)
		{
			*point = status->CameraPos;
		}
		else if (use_safe_buffer)
		{
			*point = status->ReportedHandPos;
		}
		else
		{
			*point = hand.Get()->TransformedMatrices[0].GetPos();
		}
		return;
	}
	if (attached->IsCreature())
	{
		LH3DCreature* creature3d = static_cast<Creature*>(attached)->GetCreature3D();
		LHMatrix*     matrices = use_safe_buffer ? creature3d->SafeBuffer0 : creature3d->TransformedMatrices;
		*point = matrices[creature3d->HeadGrowBone].GetPos();
		return;
	}
	if (!attached->IsObject())
	{
		*point = attached->Pos.GetLHPoint();
		point->y += attached->GetHeight() * LEASH_HALF;
		return;
	}
	Object*        object = static_cast<Object*>(attached);
	MultiMapFixed* building = object->AsMultiMapFixed();
	if (building != NULL && building->GetPercentBuilt() <= LEASH_HALF)
	{
		*point = object->Pos.GetLHPoint();
		return;
	}
	LHMatrix  world_matrix;
	LHMatrix* matrix;
	if (object->Game3dObject != NULL && !use_safe_buffer)
	{
		matrix = &object->Game3dObject->matrix;
	}
	else
	{
		object->GetWorldMatrix(&world_matrix);
		matrix = &world_matrix;
	}
	LHPoint base = matrix->GetPos();
	float   along_up = object->GetHeight() * LEASH_HALF / object->GetScale();
	point->x = base.x + matrix->m[3] * along_up;
	point->y = base.y + matrix->m[4] * along_up;
	point->z = base.z + matrix->m[5] * along_up;
}
