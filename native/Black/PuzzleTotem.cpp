// Native, non-matching implementations of the PuzzleTotem functions that upstream has not decompiled yet.
#include <Black/PuzzleGame.h>

// BW1W120 006da5d0 BW1M119 0112f6a0
bool32_t PuzzleTotem::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return IsFunctional() != 0;
}
