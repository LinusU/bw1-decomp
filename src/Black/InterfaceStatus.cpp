#include "GameTimeConstants.h"
#include "InterfaceStatus.h"
#include "LeashStatus.h"

#include "GameOSFile.h" /* For class GameOSFile */
#include "Player.h"     /* For class GPlayer */
#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/GestureSystem.h>
#include <Black/Interface.h>
#include <Black/SpellSeed.h>
#include <Black/GameInfo.h>
#include <Black/PhysicsObject.h>
#include <Black/SoundGuidance.h>
#include <Black/VirtualInfluence.h>

#define INTERFACE_STATUS_SAVE_MARKER 0xa2c2a

// Metres covered by one unit of a map coordinate.
static const float STATUS_METRES_PER_MAP_UNIT = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;

// The hand is considered still while it has moved less than this far in total.
static const float HAND_STILL_DISTANCE = 1.0f;

// Share of the difference to the new hand velocity or acceleration that is taken up each turn.
static const float HAND_SMOOTHING = 0.6f;

// Below this speed the hand has no meaningful heading.
static const float HAND_MIN_SPEED = 0.0001f;

static const float MILLISECONDS_PER_SECOND = 1000.0f;

uint32_t GInterfaceStatus::GetSaveType()
{
	return GAME_THING_TYPE_GPLAYER_INTERFACE_STATUS;
}

char* GInterfaceStatus::GetDebugText()
{
	return "InterfaceStatus:";
}

const char* GInterfaceStatus::GetText()
{
	return "Interface Status";
}

GInterface* GInterfaceStatus::GetInterface()
{
	return iface;
}

SPELL_SEED_TYPE GInterfaceStatus::GetLastSpellGained()
{
	return LastSpellGained;
}

void GInterfaceStatus::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

uint32_t GLeashStatus::GetSaveType()
{
	return GAME_THING_TYPE_GLEASH_STATUS;
}

// BW1W120 005db860 BW1M119 01377130
GInterfaceStatus::GInterfaceStatus()
{
	memset(&HandPhysics.ThrowAngularVelocity, 0, sizeof(HandPhysics.ThrowAngularVelocity));
	memset(&HandPhysics.HandAngles, 0, sizeof(HandPhysics.HandAngles));
	LeashStatus = NULL;
	SetToZero(NULL);
	LeashStatus = NEW(37) GLeashStatus();
	LeashStatus->InterfaceStatus = this;
	guidance = NEW(39) GGuidance();
	influence = NULL;
}

// BW1W120 005db940 BW1M119 01382a70
GLeashStatus::~GLeashStatus() {}

// BW1W120 005db990 BW1M119 01377020
GInterfaceStatus::~GInterfaceStatus()
{
	delete guidance;
	delete LeashStatus;
}

// BW1W120 005dba00 BW1M119 01376eb0
void GInterfaceStatus::SetToZero(GInterface* param_1)
{
	memset(&field_0x94, 0, sizeof(field_0x94));
	memset(&HandMove, 0, sizeof(HandMove));
	memset(&HandVelocity, 0, sizeof(HandVelocity));
	memset(&HandMoveStart, 0, sizeof(HandMoveStart));
	memset(&ReportedHandPos, 0, sizeof(ReportedHandPos));
	memset(&CurrentHandPos, 0, sizeof(CurrentHandPos));
	HandHoldingSomething = false;
	ObjectInteract = NULL;
	MultiPickupTicks = 0;
	UnlockValue = 0;
	CameraTurns = 0;
	HandSpeed = 0;
	HandHeading = 0;
	HandCurvature = 0;
	HandLateralAcceleration = 0;
	HandMoveDuration = 0;
	HandMoveTime = 0;
	LastSpellGained = (SPELL_SEED_TYPE)-1;
	LastSpellGainedTurn = 0;
	if (LeashStatus != NULL)
	{
		LeashStatus->SetToZero();
		LeashStatus->InterfaceStatus = this;
	}
	LastDroppedObject = NULL;
	LastPickedUpObject = NULL;
	MultiPickupPlayer = NULL;
	iface = param_1;
}

// BW1W120 005dbb00 BW1M119 01376e00
void GInterfaceStatus::ToBeDeleted(int delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (LeashStatus != NULL)
	{
		LeashStatus->ToBeDeleted(0);
		LeashStatus = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
	iface = NULL;
}

// BW1W120 005dbc20 BW1M119 0105b400
GPlayer* GInterfaceStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(player_number);
}

// BW1W120 005dbc60 BW1M119 01059c70
void GInterfaceStatus::ProcessHandInfo()
{
	LHPoint previous_move = HandMove;
	HandMove = CurrentHandPos - ReportedHandPos;
	HandMoveTotal += HandMove;

	if (sqrtf(HandMoveTotal * HandMoveTotal) < HAND_STILL_DISTANCE)
	{
		CameraTurns++;
	}
	else
	{
		CameraTurns = 0;
		HandMoveTotal = LHPoint(0.0f, 0.0f, 0.0f);
	}

	float   turns_per_second = MILLISECONDS_PER_SECOND / GGameInfo::Info.MillisecondsPerGameTurn;
	LHPoint new_velocity = HandMove * turns_per_second;
	HandVelocity += (new_velocity - HandVelocity) * HAND_SMOOTHING;

	LHPoint sideways(previous_move.z, 0.0f, -previous_move.x);
	float   lateral_speed = 0.0f;
	if (sideways.x != 0.0f || sideways.z != 0.0f)
	{
		sideways *= 1.0f / sqrtf(sideways * sideways);
		lateral_speed = sideways * HandMove;
	}
	HandLateralAcceleration +=
		(lateral_speed * turns_per_second * turns_per_second - HandLateralAcceleration) * HAND_SMOOTHING;

	HandSpeed = sqrtf(HandVelocity * HandVelocity);
	HandHeading = Atan2Positive(HandVelocity.x, HandVelocity.z);
	HandCurvature = HandSpeed > HAND_MIN_SPEED ? -(HandLateralAcceleration / HandSpeed) : 0.0f;

	ReportedHandPos = CurrentHandPos;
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

// BW1W120 005dbfb0 BW1M119 0101f220
void GInterfaceStatus::UpdateInfo(const MapCoords& coords, const LHPoint& velocity, const LHPoint& direction,
                                  const LHPoint& up, unsigned char sequence)
{
	CurrentHandPos = velocity;
	Pos = coords;
	CameraPos = direction;
	CameraFoc = up;
	field_0x11c = sequence;
	HandMoveDuration = HandMoveTime;
	HandMoveTime = 0;
	HandMoveStart = ReportedHandPos;
}

// BW1W120 005dc060 BW1M119 01097ae0
void GInterfaceStatus::UpdateHandInfo(const MapCoords& coords, const LHPoint& point)
{
	CurrentHandPos = point;
	Pos = coords;
	HandMoveDuration = HandMoveTime;
	HandMoveTime = 0;
	HandMoveStart = ReportedHandPos;
}

// BW1W120 005dc0d0 BW1M119 01001df0
void GInterfaceStatus::UpdateCameraInfo(const LHPoint& camera_pos, const LHPoint& camera_focus)
{
	CameraPos = camera_pos;
	CameraFoc = camera_focus;
}

// BW1W120 005dc110 BW1M119 01376780
void GInterfaceStatus::SetObjectInteract(Object* object)
{
	ObjectInteract = object;
	MultiPickupTicks = 0;
}

// BW1W120 005dc130 BW1M119 01077b40
Object* GInterfaceStatus::GetFirstObjectInCurrentHand()
{
	if (HandHoldingSomething)
	{
		GMagicHand& hand = magic_hand[HandHoldingSomething - 1];
		if (hand.HasObjectInHand)
		{
			return hand.GetObjectFromHand();
		}
	}
	return NULL;
}

// BW1W120 005dc170 BW1M119 01376650
void GInterfaceStatus::CleanupHand(GMagicHand* hand)
{
	if (hand != NULL && !hand->HasObjectInHand && hand == &magic_hand[HandHoldingSomething - 1])
	{
		HandHoldingSomething = false;
	}
}

// BW1W120 005dc1e0 BW1M119 01376500
Object* GInterfaceStatus::RemoveFromCurrentHand()
{
	if (!HandHoldingSomething)
	{
		return NULL;
	}
	GMagicHand* hand = &magic_hand[HandHoldingSomething - 1];
	if (!hand->HasObjectInHand)
	{
		return NULL;
	}
	Object* object = hand->RemoveFromHand(this);
	if (object != NULL && GGame::g_game->MyInterface()->status == this)
	{
		GGame::g_game->gesture_system->Reset();
	}
	CleanupHand(hand);
	if (object != NULL)
	{
		GInterfaceStatus* previous_dropper = object->GetInterfaceStatusWhoLastDroppedMe();
		if (previous_dropper != NULL)
		{
			previous_dropper->LastDroppedObject = NULL;
		}
		LastDroppedObject = object;
		object->ConsiderCreatureMimickingWhenObjectLands();
	}
	return object;
}

// BW1W120 005dc2a0 BW1M119 01376440
bool32_t GInterfaceStatus::AddToNewHand(Object* object)
{
	if (HandHoldingSomething)
	{
		return false;
	}
	HandHoldingSomething = true;
	return magic_hand[0].AddToHand(object, this);
}

// BW1W120 005dc2f0 BW1M119 0107d890
bool32_t GInterfaceStatus::IsSpaceInHands()
{
	if (!HandHoldingSomething)
	{
		return true;
	}
	return !magic_hand[HandHoldingSomething - 1].HasObjectInHand;
}

// Takes the object off the land and into the hand.
// BW1W120 005dc330 BW1M119 013761b0
bool32_t GInterfaceStatus::AddToCurrentHandArray(Object* object)
{
	if (object->Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS)
	{
		Object* removed = PhysicsObject::RemoveObject(object, false, false);
		Reaction::RemoveAllReactionsOfTypeInitiatedByObject(object, REACTION_REACT_TO_FLYING_OBJECT);
		if (removed == NULL)
		{
			return false;
		}
		object = removed;
		if (object->IsAvailable() != 1)
		{
			return false;
		}
	}
	else
	{
		if (object->IsObjectInMap())
		{
			object->RemoveMapObject();
		}
	}
	Reaction::DisableReactionsWhenInitiatorInHand(object);
	bool32_t added = false;
	if (HandHoldingSomething)
	{
		added = magic_hand[HandHoldingSomething - 1].AddToHand(object, this);
	}
	if (added != 1 && AddToNewHand(object) != 1)
	{
		return false;
	}
	GInterfaceStatus* previous_holder = object->GetInterfaceStatusWhoLastPickedMeUp();
	if (previous_holder != NULL)
	{
		previous_holder->LastPickedUpObject = NULL;
	}
	LastPickedUpObject = object;
	MultiPickupPlayer = object->Pos.CalculateMostInfluentialPlayer();
	if (GGame::g_game->MyInterfaceStatus() == this)
	{
		GGame::g_game->gesture_system->Reset();
	}
	if (GGame::g_game->MyInterfaceStatus() == this)
	{
		GGame::g_game->MyInterface()->hand.Get()->SetHeldObject(object);
	}
	return true;
}

// BW1W120 005dc4e0 BW1M119 01074c20
void GInterfaceStatus::Process()
{
	ProcessHandInfo();
	influence->Process();
	if (this == GGame::g_game->MyInterface()->status)
	{
		guidance->ProcessHeartBeatSFX();
	}

	if (ObjectInteract != NULL)
	{
		MultiPickupTicks++;
		bool keep_interacting = false;
		if (ObjectInteract->IsAvailable() == 1)
		{
			if (ObjectInteract->IsCreature() ||
			    Influence::CalculatePlayerInfluence(MapCoords(ReportedHandPos), GetPlayer(), 0, INFL_CALC_TYPE_DEFAULT,
			                                        true) > 0.0f)
			{
				keep_interacting = ObjectInteract->ProcessInInteract(this) == 1;
			}
		}
		if (!keep_interacting)
		{
			ObjectInteract = NULL;
			MultiPickupTicks = 0;
			if (GGame::g_game->MyInterface()->status == this)
			{
				GGame::g_game->MyInterface()->InterfaceActionForceToNormal();
			}
		}
	}

	if (LastPickedUpObject != NULL && LastPickedUpObject->IsAvailable() != 1)
	{
		LastPickedUpObject = NULL;
	}
	if (LastDroppedObject != NULL && LastDroppedObject->IsAvailable() != 1)
	{
		LastDroppedObject = NULL;
	}

	ValidateHands();
	LeashStatus->Validate();
	ProcessHands();
}

// BW1W120 005dc600 BW1M119 01017560
void GInterfaceStatus::DebugText(int param_1) {}

// BW1W120 005dc610 BW1M119 01070850
void GInterfaceStatus::ValidateHands()
{
	bool32_t changed = false;
	for (uint8_t hand = 0; hand < HandHoldingSomething; hand++)
	{
		changed |= magic_hand[hand].Validate(this);
	}
	if (changed)
	{
		TidyHands();
		GInterface* my_interface = GGame::g_game->MyInterface();
		if (this == my_interface->status && my_interface->hand.Get()->HeldObject)
		{
			GGame::g_game->MyInterface()->hand.Get()->ThrowObject();
		}
	}
}

// BW1W120 005dc6a0 BW1M119 010709e0
void GInterfaceStatus::ProcessHands()
{
	bool32_t changed = false;
	for (uint8_t hand = 0; hand < HandHoldingSomething; hand++)
	{
		changed |= magic_hand[hand].Process(this);
	}
	if (changed)
	{
		TidyHands();
	}
}

// BW1W120 005dc6f0 BW1M119 01375de0
void GInterfaceStatus::TidyHands()
{
	// There is room for a single hand, so no later hand can take the place of an empty one.
	if (HandHoldingSomething && !magic_hand[0].HasObjectInHand)
	{
		HandHoldingSomething = false;
	}
}

// BW1W120 005dc830 BW1M119 01096240
SpellSeed* GInterfaceStatus::GetSpellSeedInMagicHand()
{
	if (!HandHoldingSomething)
	{
		return NULL;
	}
	Object* object = GetFirstObjectInCurrentHand();
	if (object->info->type != OBJECT_TYPE_MAGIC && object->info->type != OBJECT_TYPE_MAGIC_LIVING &&
	    !object->IsSpellSeed())
	{
		return NULL;
	}
	return static_cast<SpellSeed*>(GetFirstObjectInCurrentHand());
}

// BW1W120 005dc870 BW1M119 01375b90
void GInterfaceStatus::PlaceObjectInMagicHand(Object* object)
{
	GetInterface()->PlaceObjectInMagicHand(object);
}

// BW1W120 005dc890 BW1M119 0107d920
bool32_t GInterfaceStatus::IsHandReadyForObject()
{
	return IsSpaceInHands() && !(Flags & GAME_THING_WITH_POS_FLAG_LOCKED_SELECT);
}

// BW1W120 005dc8d0 BW1M119 01375a50
MapCoords GInterfaceStatus::GetHandMapCoords()
{
	return MapCoords(ReportedHandPos);
}

// BW1W120 005dc8f0 BW1M119 01375780
void GInterfaceStatus::UpdateSpellInfo(Spell* spell, PSysProcessInfo* info)
{
	info->GesturePosition = ReportedHandPos;
	info->InterfacePosition =
		LHPoint((float)Pos.x * STATUS_METRES_PER_MAP_UNIT, LH3DIsland::GetAltitude(Pos) + Pos.altitude,
		        (float)Pos.z * STATUS_METRES_PER_MAP_UNIT);
	info->CameraForwardUnitVector = CameraFoc - CameraPos;
	info->CameraForwardUnitVector.Normalise();
	info->HandVelocity = HandVelocity;
}

// BW1W120 005dca20 BW1M119 inlined
void GInterfaceStatus::SetLastSpellGained(SPELL_SEED_TYPE type)
{
	LastSpellGained = type;
	LastSpellGainedTurn = GGame::g_game->data.RealGameTurn;
}

// BW1W120 005dca50 BW1M119 01374f90
bool32_t GInterfaceStatus::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	uint32_t marker = INTERFACE_STATUS_SAVE_MARKER;
	file.WriteIt(marker);
	file.WriteIt(player_number);
	file.WriteIt(MultiPickupTicks);
	file.WriteIt(HandPhysics);
	magic_hand[0].Save(file);
	file.WriteIt(HandHoldingSomething);
	file.WriteIt(field_0x94);
	file.WriteIt(UnlockValue);
	file.WriteIt(CameraTurns);
	file.WriteIt(CurrentHandPos);
	file.WriteIt(CameraPos);
	file.WriteIt(CameraFoc);
	file.WriteIt(ReportedHandPos);
	file.WriteIt(HandMove);
	file.WriteIt(HandSpeed);
	file.WriteIt(HandHeading);
	file.WriteIt(HandCurvature);
	file.WriteIt(HandVelocity);
	file.WriteIt(HandLateralAcceleration);
	file.WriteIt((int&)field_0x11c);
	file.WritePtr((GameThing*)iface);
	file.WritePtr((GameThing*)LeashStatus);
	file.WriteIt(LastSpellGained);
	file.WriteIt(LastSpellGainedTurn);
	return true;
}

// BW1W120 005dcdc0 BW1M119 013748e0
bool32_t GInterfaceStatus::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	uint32_t marker;
	file.ReadIt(marker);
	file.ReadIt(player_number);
	file.ReadIt(MultiPickupTicks);
	file.ReadIt(HandPhysics);
	magic_hand[0].Load(file);
	file.ReadIt(HandHoldingSomething);
	file.ReadIt(field_0x94);
	file.ReadIt(UnlockValue);
	file.ReadIt(CameraTurns);
	file.ReadIt(CurrentHandPos);
	file.ReadIt(CameraPos);
	file.ReadIt(CameraFoc);
	file.ReadIt(ReportedHandPos);
	file.ReadIt(HandMove);
	file.ReadIt(HandSpeed);
	file.ReadIt(HandHeading);
	file.ReadIt(HandCurvature);
	file.ReadIt(HandVelocity);
	file.ReadIt(HandLateralAcceleration);
	file.ReadIt((int&)field_0x11c);
	file.ReadPtr((GameThing**)&iface);
	file.ReadPtr((GameThing**)&LeashStatus);
	file.ReadIt(LastSpellGained);
	file.ReadIt(LastSpellGainedTurn);
	return true;
}

// BW1W120 005dd190 BW1M119 013747a0
void GInterfaceStatus::ResolveLoad()
{
	guidance->Init(*this);
}

// BW1W120 005dd1a0 BW1M119 013746a0
void GInterfaceStatus::Init(uint8_t player_number, GInterface* iface)
{
	SetToZero(iface);
	this->player_number = player_number;
	if (LeashStatus != NULL)
	{
		LeashStatus->player_number = player_number;
	}
	guidance->Init(*this);
	if (influence == NULL)
	{
		influence = NEW(869) GVirtualInfluence(this);
	}
}

// BW1W120 005dd220 BW1M119 01374610
void GInterfaceStatus::UnInit()
{
	guidance->Close();
	if (influence != NULL)
	{
		influence->ToBeDeleted(true);
	}
	influence = NULL;
}
