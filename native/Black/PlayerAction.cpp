// Native, non-matching implementations of PlayerAction.cpp's split that upstream has not decompiled yet.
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
