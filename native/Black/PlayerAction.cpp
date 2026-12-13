// Native, non-matching implementations of PlayerAction.cpp's split that upstream has not decompiled yet.
#include <Black/GameOSFile.h>
#include <Black/GestureSystemPacketData.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/MapCoords.h>
#include <Black/Player.h>
#include <Black/PlayerComputer.h>

// BW1W120 00652300 BW1M119 0149f370
void PlayerActionState::DropObjectInHand()
{
	GInterfaceStatus* status = GetPlayer()->GetLeaderInterfaceStatus();
	if (status == NULL || status->IsSpaceInHands())
	{
		return;
	}
	GestureSystemPacketData data;
	data.SetCastPosition(MapCoords(HandPoint));
	status = GetPlayer()->GetLeaderInterfaceStatus();
	status->HandPhysics.ThrowVelocity.SetNull();
	status->HandPhysics.ThrowAngularVelocity.SetNull();
	status->HandPhysics.HandPos = HandPoint;
	status->HandPhysics.HandAngles.SetNull();
	GetPlayer()->GetLeaderInterfaceStatus()->GetInterface()->ApplyCoordToHandObject(&data);
}

// BW1W120 00651740 BW1M119 014a0c20
bool32_t PlayerActionState::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)ComputerPlayer);
	file.WriteSafe(SubActions);
	file.WriteIt(NeedPreSubAction);
	file.WriteIt(PreSubActionInserted);
	file.WriteIt(SubActionPart);
	file.WriteIt(StartTurn);
	file.WriteIt(EstimatedTime);
	file.WriteIt(Timer);
	file.WriteIt(field_0x48);
	file.WriteIt(PlayerNumber);
	file.WriteIt(HandPoint);
	file.WriteIt(TargetPoint);
	file.WriteIt(HandSpeed);
	file.WritePtr((GameThing*)SpellTarget);
	file.WriteIt(GestureProgress);
	file.WriteIt(HandPointBeforeGesture);
	return true;
}

// BW1W120 00651a20 BW1M119 014a03d0
bool32_t PlayerActionState::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&ComputerPlayer);
	file.ReadSafe(SubActions);
	file.ReadIt(NeedPreSubAction);
	file.ReadIt(PreSubActionInserted);
	file.ReadIt(SubActionPart);
	file.ReadIt(StartTurn);
	file.ReadIt(EstimatedTime);
	file.ReadIt(Timer);
	file.ReadIt(field_0x48);
	file.ReadIt(PlayerNumber);
	file.ReadIt(HandPoint);
	file.ReadIt(TargetPoint);
	file.ReadIt(HandSpeed);
	file.ReadPtr((GameThing**)&SpellTarget);
	file.ReadIt(GestureProgress);
	file.ReadIt(HandPointBeforeGesture);
	return true;
}

// BW1W120 00651d20 BW1M119 014a02f0
void PlayerActionState::SaveExtraData(GameOSFile& file)
{
	uint32_t playerNumber = GetPlayer()->GetPlayerNumber();
	file.WriteIt(playerNumber);
}

// BW1W120 00650c40 BW1M119 014a20b0
PlayerSubAction::~PlayerSubAction()
{
	Arguments.DeleteAll();
}

// BW1W120 00651d80 BW1M119 014a0130
bool32_t PlayerSubAction::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Type);
	file.WriteSafe(Arguments);
	return true;
}

// BW1W120 00651e70 BW1M119 0149fc50
bool32_t PlayerSubAction::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Type);
	file.ReadSafe(Arguments);
	return true;
}

// BW1W120 00651f80 BW1M119 0149f8b0
bool32_t PlayerSubActionArgument::Save(GameOSFile& file)
{
	if (!GameThing::Save(file))
	{
		return false;
	}
	file.WriteIt(Type);
	file.WritePtr((GameThing*)Thing);
	file.WriteArray(Text, sizeof(Text));
	file.WriteIt(IntValue);
	file.WritePtr(field_0x60);
	file.WriteIt(FloatValue);
	file.WriteIt(PointValue);
	return true;
}

// BW1W120 00652140 BW1M119 0149f4d0
bool32_t PlayerSubActionArgument::Load(GameOSFile& file)
{
	if (!GameThing::Load(file))
	{
		return false;
	}
	file.ReadIt(Type);
	file.ReadPtr((GameThing**)&Thing);
	file.ReadArray(Text);
	file.ReadIt(IntValue);
	file.ReadPtr(&field_0x60);
	file.ReadIt(FloatValue);
	file.ReadIt(PointValue);
	return true;
}
