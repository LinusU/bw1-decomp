// Native, non-matching implementations of the villager reaction functions that upstream has not decompiled yet.
#include <Black/Global.h>
#include <Black/Town.h>

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

// Only the case of the display being off is native so far; drawing how impressed the villagers are traps.
// BW1W120 007635d0 BW1M119 010158b0
void Town::DisplayHowImpressed()
{
	if (GGlobal::Global.debug.ShowHowImpressed)
	{
		bw1_trap_missing_function("Town::DisplayHowImpressed drawing of the beliefs [BW1W120 007635d0]");
	}
}
