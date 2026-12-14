// Native, non-matching implementations of the SpellFlock functions that upstream has not decompiled yet.
#include <Black/MagicFlockFlyingInfo.h>
#include <Black/PSysInterface.h>
#include <Black/SpellFlockFlying.h>

// BW1W120 007239b0 BW1M119 01525230
SpellFlockFlying::~SpellFlockFlying()
{
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
}

// BW1W120 00723140 BW1M119 015261e0
MESH_LIST GMagicFlockFlyingInfo::GetMeshFromAlignment(float alignment) const
{
	return alignment < AlignmentThreshold ? MSH_A_BAT_1 : MSH_A_SPELL_DOVE;
}
