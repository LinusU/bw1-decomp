#include "ParticleContainer.h"
#include "SpotVisualInfo.h"
#include "Game.h"
#include "GameInfo.h"
#include "GameOSFile.h"
#include "PSysInterface.h"
#include "Utils.h"

// BW1W120 00d44470
GSpotVisualInfo GSpotVisualInfo::Infos[SPOT_VISUAL_TYPE_LAST];

GBaseInfo* GSpotVisualInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = 0;
	return NULL;
}

void GParticleContainer::SetParticleStrength(float strength)
{
	ParticleStrength = strength;
}

// BW1W120 0063e070 BW1M119 01119ad0
GSpotVisualInfo::~GSpotVisualInfo() {}

// BW1W120 0063e090 BW1M119 0106ac90
void GParticleContainer::ProcessParticleContainers()
{
	GParticleContainer* next;
	for (GParticleContainer* container = GGame::g_game->GameLists.ParticleContainers.head; container != NULL;
	     container = next)
	{
		next = container->next;
		if (container->IsAvailable() && container->Process() == GPARTICLE_CONTAINER_PROCESS_FINISHED)
		{
			container->ToBeDeleted(0);
		}
	}
}

// BW1W120 0063e0d0 BW1M119 01029870
void GParticleContainer::DrawParticleContainers()
{
	for (GParticleContainer* container = GGame::g_game->GameLists.ParticleContainers.head; container != NULL;
	     container = container->next)
	{
		container->Draw();
	}
}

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

// BW1W120 0063e1b0 BW1M119 010a0640
void GParticleContainer::SetToZero()
{
	psys = NULL;
	DeferredDrawing = false;
	ParticleStrength = 1.0f;
	thing = NULL;
}

// BW1W120 0063e1d0 BW1M119 0111a0d0
void GParticleContainer::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.ParticleContainers.Remove(this);
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (psys != NULL)
	{
		delete psys;
		psys = NULL;
	}
	GameThingWithPos::ToBeDeleted(delete_now);
}

// BW1W120 0063e240 BW1M119 01029870
void GParticleContainer::Draw()
{
	if (psys == NULL)
	{
		return;
	}
	if (DeferredDrawing)
	{
		psys->AddDrawing(GGame::g_game->TurnFraction, *psys->GetOrigin());
	}
	else
	{
		psys->Draw(true);
	}
}

// BW1W120 0063e280 BW1M119 0105b480
uint32_t GParticleContainer::Process()
{
	if (thing.Get() != NULL && !thing->IsAvailable())
	{
		thing = NULL;
		CloseDown();
	}
	if (TurnsRemaining >= 0)
	{
		TurnsRemaining--;
		if (TurnsRemaining <= 0)
		{
			CloseDown();
		}
	}
	if (psys == NULL)
	{
		return GPARTICLE_CONTAINER_PROCESS_FINISHED;
	}
	PSysProcessInfo info;
	info.Strength = ParticleStrength;
	psys->SetOrigin(Pos.GetLHPoint());
	return psys->Process(info, GGameInfo::Info.MillisecondsPerGameTurn);
}

// BW1W120 0063e370 BW1M119 01119fe0
void GParticleContainer::CloseDown()
{
	if (psys != NULL)
	{
		psys->CloseDown();
	}
}

// BW1W120 0063e380 BW1M119 01119f60
void GParticleContainer::AddTarget(const LHPoint& target)
{
	if (psys != NULL)
	{
		psys->AddTarget(target);
	}
}

// BW1W120 0063e3a0 BW1M119 01119ee0
void GParticleContainer::AddTarget(GameThing* target)
{
	if (psys != NULL)
	{
		psys->AddTarget(target);
	}
}

// BW1W120 0063e3c0 BW1M119 01000fb0
void GParticleContainer::SetPlayer(GPlayer* player)
{
	if (psys != NULL)
	{
		psys->SetPlayer(player);
	}
}

// BW1W120 0063e3f0 BW1M119 01119d70
void GParticleContainer::SetScale(float scale)
{
	if (psys != NULL)
	{
		psys->SetMagnitude(scale);
	}
}

// BW1W120 0063e410 BW1M119 01011210
bool32_t GParticleContainer::Init(const MapCoords& coords, PARTICLE_TYPE type, float scale, long duration)
{
	Pos = coords;
	LHPoint position(GUtils::ConvertWholeDistanceToMeters(coords.x), LH3DIsland::GetAltitude(coords) + coords.altitude,
	                 GUtils::ConvertWholeDistanceToMeters(coords.z));
	LHPoint velocity(0.0f, 0.0f, 0.0f);
	TurnsRemaining = duration;
	psys = PSysInterface::Create(NULL, type, position, velocity, scale, PSysInterface::NET_GAME_TYPE_GAME);
	return psys != NULL;
}

// BW1W120 0063e4b0 BW1M119 0109de20
GParticleContainer* GParticleContainer::Create(const MapCoords& coords, GameThingWithPos* thing,
                                               const GSpotVisualInfo* info, float scale, long duration)
{
	if (info->ParticleType == 0)
	{
		return NULL;
	}
	GParticleContainer* container = NEW(225) GParticleContainer(coords, thing, info, scale);
	if (!container->Init(coords, info->ParticleType, scale, duration))
	{
		container->ToBeDeleted(0);
		return NULL;
	}
	if (thing != NULL && info->AddsTarget != 0)
	{
		container->AddTarget(thing);
	}
	return container;
}

// BW1W120 0063e540 BW1M119 01001ee0
GParticleContainer* GParticleContainer::CreateSpotVisual(const MapCoords& pos, SPOT_VISUAL_TYPE type, float scale,
                                                         GameThingWithPos* thing)
{
	if (type >= SPOT_VISUAL_TYPE_LAST)
	{
		return NULL;
	}
	const GSpotVisualInfo* info = &GSpotVisualInfo::Infos[type];
	return Create(pos, thing, info, scale, info->DefaultDuration);
}

// BW1W120 0063e580 BW1M119 01003070
GParticleContainer* GParticleContainer::CreateSpotVisualWithSpecifiedDuration(const MapCoords& pos,
                                                                              SPOT_VISUAL_TYPE type, float scale,
                                                                              long duration, GameThingWithPos* thing)
{
	if (type >= SPOT_VISUAL_TYPE_LAST)
	{
		return NULL;
	}
	return Create(pos, thing, &GSpotVisualInfo::Infos[type], scale, duration);
}

// BW1W120 0063e5d0 BW1M119 01119890
bool32_t GParticleContainer::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WriteIt(DeferredDrawing);
	file.WritePtr(thing.Get());
	file.WriteSafe((PSysBase* const&)psys);
	file.WriteIt(TurnsRemaining);
	file.WriteIt(ParticleStrength);
	return true;
}

// BW1W120 0063e6d0 BW1M119 011196e0
bool32_t GParticleContainer::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	file.ReadIt(DeferredDrawing);
	file.ReadPtr((GameThing**)&thing);
	file.ReadSafe((PSysBase*&)psys);
	file.ReadIt(TurnsRemaining);
	file.ReadIt(ParticleStrength);
	return true;
}
