// Native, non-matching implementations of GInterface's Immersion force-feedback mouse support. The
// Immersion Foundation Classes are a Windows-only DLL, so no force-feedback mouse is ever created
// (ImmersionMouse stays NULL, as it does on a machine without the hardware) and every effect request is a
// no-op.
#include <Black/Interface.h>

// BW1W120 005ce3f0 BW1M119 01363de0
void GInterface::SetupStatics() {}

// BW1W120 005ce410 BW1M119 01363d80
void GInterface::ReleaseStatics() {}

// BW1W120 005d8a10 BW1M119 0136f240
void GInterface::StartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long iterations) {}

// BW1W120 005d89f0 BW1M119 0136f2e0
void GInterface::ActualStartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long iterations) {}

// BW1W120 005d8d00 BW1M119 0136f050
void GInterface::SetPeriodAndDurationKeepingRatio(IMMERSION_EFFECT_TYPE type, float period) {}

// BW1W120 005d8af0 BW1M119 0136f110
void GInterface::StopAllImmersion() {}

// BW1W120 005d8a80 BW1M119 0136f1a0
void GInterface::StopImmersion(IMMERSION_EFFECT_TYPE type) {}

// BW1W120 005d8610 BW1M119 0136f3c0
bool32_t GInterface::IsImmersionPlaying(IMMERSION_EFFECT_TYPE type)
{
	return false;
}

// BW1W120 005d8320 BW1M119 010935d0
void GInterface::UpdateCollideImmersion() {}
