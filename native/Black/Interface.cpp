// Native, non-matching implementations of GInterface functions that upstream has not decompiled yet.
#include <float.h>
#include <string.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */

#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/HelpSystem.h>
#include <Black/Script.h>
#include <Black/Interface.h>
#include <Black/LiquidParticle.h>
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Black/InterfaceStatus.h>
#include <Black/Player.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHPlayer.h>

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
	MessageBuffers.field_0x10 = 0;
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
	field_0x378 = 0;
	Leash0x1a0 = NULL;
	Leash0x19c = NULL;
	Leash0x198 = NULL;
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
	Leash0x198 = leash;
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
