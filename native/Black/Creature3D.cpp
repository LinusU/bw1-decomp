// Native implementations of LH3DCreature functions that upstream has not decompiled yet.
#include <Black/Creature3D.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h> /* For LH3DIsland::GetAltitude */

// BW1W120 0047f720 BW1M119 011f08d0
float LH3DCreature::GetAltitude(const LHPoint& pos)
{
	return LH3DIsland::GetAltitude(pos);
}
