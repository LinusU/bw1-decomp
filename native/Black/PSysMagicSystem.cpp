// Native implementation of the town centre particle system that upstream has not decompiled yet.
#include <Black/PSysInterface.h>
#include <Black/PSysProcessInfo.h>
#include <Black/TownCentre.h>

// BW1W120 0069bc10 BW1M119 0142fd70
void TownCentre::CreatePSys()
{
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
	psys = PSysInterface::Create(NULL, PARTICLE_TYPE_TOWN_BELIEF, LHPoint(0.0f, 0.0f, 0.0f), LHPoint(0.0f, 0.0f, 0.0f),
	                             1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
	if (psys != NULL)
	{
		psys->AddTarget(this);
	}
	ProcessPSys();
}

// BW1W120 0069bcc0 BW1M119 0102fe40
void TownCentre::ProcessPSys()
{
	if (psys != NULL)
	{
		PSysProcessInfo info;
		psys->Process(info);
	}
}
