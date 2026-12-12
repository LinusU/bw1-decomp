// Native, non-matching implementations of GInterfaceStatus functions that upstream has not decompiled yet.
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/Game.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/LeashStatus.h>
#include <Black/SoundGuidance.h>
#include <Black/VirtualInfluence.h>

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

// BW1W120 005dba00 BW1M119 01376eb0
void GInterfaceStatus::SetToZero(GInterface* param_1)
{
	memset(&field_0x94, 0, sizeof(field_0x94));
	memset(&field_0xe8, 0, sizeof(field_0xe8));
	memset(&HandVelocity, 0, sizeof(HandVelocity));
	memset(&HandMoveStart, 0, sizeof(HandMoveStart));
	memset(&ReportedHandPos, 0, sizeof(ReportedHandPos));
	memset(&field_0xa4, 0, sizeof(field_0xa4));
	HandHoldingSomething = false;
	ObjectInteract = NULL;
	MultiPickupTicks = 0;
	field_0x9c = 0;
	CameraTurns = 0;
	HandSpeed = 0;
	field_0x104 = 0;
	field_0x108 = 0;
	field_0x118 = 0;
	HandMoveDuration = 0;
	HandMoveTime = 0;
	LastSpellGained = (SPELL_SEED_TYPE)-1;
	field_0x38 = 0;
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

// BW1W120 005dc2f0 BW1M119 0107d890
bool32_t GInterfaceStatus::IsSpaceInHands()
{
	if (!HandHoldingSomething)
	{
		return true;
	}
	return !magic_hand[HandHoldingSomething - 1].HasObjectInHand;
}

// BW1W120 005dbc20 BW1M119 0105b400
GPlayer* GInterfaceStatus::GetPlayer()
{
	return GGame::g_game->GetPlayer(player_number);
}
