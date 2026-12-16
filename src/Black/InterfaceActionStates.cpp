#include "Interface.h"
#include <Black/Game.h>

// The lock bits in the first byte of GInterfaceFlags::Flags.
static const uint32_t LOCK_FLAGS_MASK = 0xff;

// Bits of GInterfaceFlags::field_0x9_2 that name a queued action.
static const uint8_t DROP_FLAG = 0x1;

static const uint8_t DOUBLE_APPLY_FLAG = 0x2;

// BW1W120 005d5190 BW1M119 010268f0
bool32_t GInterface::InterfaceActionStateNormal()
{
	ResetActionState();
	if (flags.Flags)
	{
		if (flags.SelectLockOff || flags.ApplyLockOff)
		{
			flags.Flags = 0;
			return true;
		}
		if (!GGame::g_game->Paused)
		{
			if (flags.RSystemInProgress)
			{
				return true;
			}
			if (flags.field_0x9_2 & DOUBLE_APPLY_FLAG)
			{
				InterfaceActionDoubleApply();
				return true;
			}
			if (flags.Select)
			{
				InterfaceActionSelect();
				return true;
			}
			if (flags.Apply)
			{
				InterfaceActionApply();
				return true;
			}
			if (flags.field_0x9_2 & DROP_FLAG)
			{
				InterfaceActionDrop();
				return true;
			}
		}
		else if (!(flags.Flags & LOCK_FLAGS_MASK) && flags.Select)
		{
			InterfaceActionSetLandscapeMovement();
		}
	}
	return true;
}

// BW1W120 005d4a40 BW1M119 01001ca0
bool32_t GInterface::InterfaceActionStateLandscape()
{
	if (flags.SelectLockOff)
	{
		flags.SelectLockOff = 0;
		flags.Select = 0;
	}
	if (flags.ApplyLockOff)
	{
		flags.ApplyLockOff = 0;
		flags.Apply = 0;
	}
	if (flags.Select == 1 || flags.Apply == 1)
	{
		return 20;
	}
	flags.Flags = 0;
	ResetActionState();
	return true;
}
