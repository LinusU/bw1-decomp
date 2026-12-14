// Native, non-matching implementations of the Spell functions that upstream has not decompiled yet.
#include <Black/Spell.h>

#include <Black/Game.h>
#include <Black/Global.h>
#include <Black/MagicFireBall.h>
#include <Black/MapShield.h>
#include <Black/Player.h>
#include <Black/PSysInterface.h>
#include <Black/Reaction.h>
#include <Black/SpellIcon.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedGraphic.h>
#include <Black/SpellWithObjects.h>

#define SPELL_PROCESS_RESULT_FINISHED 5
#define SPELL_DEBUG_MESSAGE_CATEGORY  7
#define MINI_MAP_ACTIVITY_SIZE        64
#define MINI_MAP_ACTIVITY_DECAY_STEP  0x20
#define MINI_MAP_ACTIVITY_MAX_DECAY   0x100

// How strongly each mini map cell was recently the scene of spell casting.
// BW1W120 00d9c370 BW1M119 inlined
static uint8_t MiniMapActivity[MINI_MAP_ACTIVITY_SIZE][MINI_MAP_ACTIVITY_SIZE];
// BW1W120 00c22570 BW1M119 inlined
static uint32_t MiniMapActivityDecay = MINI_MAP_ACTIVITY_DECAY_STEP;

// BW1W120 007215c0 BW1M119 0108f120
void Spell::ProcessMiniMap()
{
	if (GGame::g_game->ViewMode == GAME_VIEW_MODE_INSIDE_CITADEL)
	{
		for (int32_t x = 0; x < MINI_MAP_ACTIVITY_SIZE; x++)
		{
			for (int32_t z = 0; z < MINI_MAP_ACTIVITY_SIZE; z++)
			{
				uint8_t& activity = MiniMapActivity[z][x];
				if (activity > 0)
				{
					activity = activity > MiniMapActivityDecay ? activity - MiniMapActivityDecay : 0;
				}
			}
		}
		MiniMapActivityDecay = MINI_MAP_ACTIVITY_DECAY_STEP;
	}
	else if (MiniMapActivityDecay < MINI_MAP_ACTIVITY_MAX_DECAY)
	{
		MiniMapActivityDecay += MINI_MAP_ACTIVITY_DECAY_STEP;
	}
}

// BW1W120 00720390 BW1M119 0108f420
void Spell::ProcessMaintainRequests()
{
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL;)
	{
		Spell* following = spell->next;
		if (spell->IsAvailable() && spell->ProcessMaintainRequest() == SPELL_PROCESS_RESULT_FINISHED)
		{
			spell->ToBeDeleted(0);
		}
		spell = following;
	}
}

// BW1W120 00720300 BW1M119 0107fb80
void Spell::ProcessSpells()
{
	ProcessMiniMap();
	MapShield::ProcessShields();
	SpellSeedGraphic::ProcessSpellSeedGraphics();
	GPlayer::ProcessSpellIcons();
	ProcessMaintainRequests();
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL;)
	{
		Spell* following = spell->next;
		if (spell->IsAvailable() && (spell->ProcessSpellSeed() == SPELL_PROCESS_RESULT_FINISHED ||
		                             spell->Process() == SPELL_PROCESS_RESULT_FINISHED))
		{
			spell->ToBeDeleted(0);
		}
		spell = following;
	}
	GGlobal::Global.debug.SetMessage(SPELL_DEBUG_MESSAGE_CATEGORY, "Number Spells =%d\n",
	                                 GGame::g_game->GameLists.spells.count);
}

// BW1W120 007203f0 BW1M119 01020c10
void Spell::DrawSpells()
{
	GPlayer::DrawSpellIcons();
	SpellIcon::UpdateChargingData();
	MapShield::DrawShields();
	MagicFireBall::DrawCollisions();
	for (Spell* spell = GGame::g_game->GameLists.spells.head; spell != NULL; spell = spell->next)
	{
		spell->Draw();
	}
}

// BW1W120 0071fd90 BW1M119 01520dd0
void Spell::ToBeDeleted(int delete_now)
{
	GGame::g_game->GameLists.spells.Remove(this);
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
	if (SpellReaction.Get() != NULL)
	{
		Reaction::RemoveAllReactionsInitiatedByObject(this);
	}
	if (SpellSeedLink != NULL)
	{
		SpellSeedLink->ToBeDeleted(0);
	}
	ClearSpellSeedLink();
	CloseDown();
	DeleteSpellSeedGraphic();
	GameThingWithPos::ToBeDeleted(delete_now);
}

// BW1W120 00721300 BW1M119 0151e390
void SpellWithObjects::CloseDown()
{
	CoreCloseDown();
	if (GetSetObjectsDyingOnCloseDown())
	{
		for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
		{
			if (!(node->payload->Flags & GAME_THING_FLAG_UNAVAILABLE))
			{
				node->payload->SetDying();
			}
		}
	}
}

#include <Black/HandStateGrain.h>
#include <Black/InterfaceStatus.h>
#include <Black/MagicInfo.h>
#include <Black/Interface.h>
#include <Black/PSysInterface.h>

// BW1W120 007201d0 BW1M119 01520760
GMagicInfo* Spell::GetMagicInfo() const
{
	return GMagicInfo::Infos[magic_type];
}

// BW1W120 null BW1M119 015205f0
void Spell::SetInterfaceCasting(GInterfaceStatus* status)
{
	InterfaceStatus = status;
	CastByLocalInterface = status->GetInterface() == GGame::g_game->MyInterface();
}

// BW1W120 007218e0 BW1M119 0151d760
GInterfaceStatus* Spell::GetInterfaceStatus()
{
	return static_cast<GInterfaceStatus*>(InterfaceStatus);
}

// BW1W120 007201e0 BW1M119 01520710
bool32_t Spell::NetUnsafeIsMyInterfaceCasting()
{
	return CastByLocalInterface;
}

// BW1W120 00720230 BW1M119 01520570
bool32_t Spell::IsHumanPlayerCasting()
{
	return HumanPlayerCasting;
}

// BW1W120 00720270 BW1M119 01520470
bool32_t Spell::IsScriptCasting()
{
	return creator == GGame::g_game->GetNeutralPlayer();
}

// BW1W120 007202c0 BW1M119 015203d0
float Spell::GetSpellMagnitude()
{
	return SpellMagnitude[1];
}

// BW1W120 007202e0 BW1M119 01520310
void Spell::SetSpellMagnitude(float magnitude)
{
	SpellMagnitude[1] = magnitude;
	if (ParticleSystem != NULL)
	{
		ParticleSystem->SetMagnitude(magnitude);
	}
}

// BW1W120 00720190 BW1M119 015207a0
void Spell::CloseParticleSystem()
{
	if (ParticleSystem != NULL)
	{
		ParticleSystem->CloseDown();
	}
}

// BW1W120 00720160 BW1M119 01520810
void Spell::CoreCloseDown()
{
	if (!ClosedDown && CastByLocalInterface)
	{
		HandStateGrain::EndTimedPour();
	}
	ClosedDown = true;
	CloseParticleSystem();
}

// BW1W120 00720130 BW1M119 01520900
PARTICLE_TYPE Spell::GetParticleType()
{
	return GetMagicInfo()->ParticleType;
}
