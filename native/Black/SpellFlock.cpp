// Native, non-matching implementations of the SpellFlock functions that upstream has not decompiled yet.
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
