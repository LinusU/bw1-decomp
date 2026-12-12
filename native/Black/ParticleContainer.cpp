// Native definitions of the particle container functions and statics that upstream has not decompiled yet.
#include <Black/ParticleContainer.h>

#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/GameOSFile.h>
#include <Black/PSysInterface.h>
#include <Black/PSysProcessInfo.h>
#include <Black/Reaction.h>
#include <Black/SpotVisualInfo.h>
#include <Black/Utils.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>

// BW1W120 00d44470
GSpotVisualInfo GSpotVisualInfo::Infos[SPOT_VISUAL_TYPE_LAST];

// BW1W120 0063e0f0 BW1M119 0109aa00
GParticleContainer::GParticleContainer(const MapCoords& coords, GameThingWithPos* thing, const GSpotVisualInfo* info,
                                       float scale)
	: GameThingWithPos(coords)
{
	SetToZero();
	this->thing = thing;
	GGame::g_game->GameLists.ParticleContainers.AddToFirst(this);
	if (info->Reaction != NUM_REACTION_FUNCTIONS)
	{
		GPlayer* player = thing != NULL ? thing->GetPlayer() : NULL;
		Reaction::CreateReaction(this, (uint8_t)info->Reaction, player, 0);
	}
	DeferredDrawing = info->DeferredDrawing == 1;
}
