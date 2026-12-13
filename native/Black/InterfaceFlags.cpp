// Native implementation of the interface's lock flags, which upstream has not decompiled yet.
#include <Black/Game.h>
#include <Black/InterfaceFlags.h>

// The lock bits in the first byte of GInterfaceFlags::Flags.
static const uint32_t LOCK_FLAGS_MASK = 0xff;

// Locks the interface to the action being applied, unless it is already locked, and notes the turn it began.
// BW1W120 005d6540 BW1M119 015e1820
void GInterfaceFlags::SetApplyLock()
{
	if ((Flags & LOCK_FLAGS_MASK) == 0)
	{
		ApplyLock = 1;
		field_0xc = GGame::g_game->data.GetGameTurn();
	}
}
