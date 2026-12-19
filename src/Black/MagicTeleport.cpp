#include "MagicTeleport.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Game3DObject.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "LH3DIsland.h"
#include "LH3DTech.h"
#include "Living.h"
#include "Landscape.h"
#include "MagicTeleportInfo.h"
#include "MapCoordsMeters.h"
#include "MobileStaticInfo.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysInterface.h"
#include "Reaction.h"
#include "SpellEventInfo.h"
#include "SpellSeed.h"
#include "SpellTeleport.h"
#include "Utils.h"
#include "Villager.h"
#include "GameReturns.h"
#include "HalfLifeConstants.h"

#if defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 100 ? 1 : 8))
#endif
#include "Game.h"
#include "GJUtils.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#define TELEPORT_RADIUS                6.0f
#define TELEPORT_DRAW_COLLISION_RADIUS 3.0f
#define TELEPORT_REACT_DISTANCE_MARGIN 1.2f
#define TELEPORT_SCALE_PER_RADIUS      0.01f
#define TELEPORT_COST_PER_METRE        0.001f
#define TELEPORT_UNFORCED_MIN_GAIN     0.0f
#define TELEPORT_FORCED_MIN_GAIN       (-1000000.0f)
#define TELEPORT_MAP_TO_LANDSCAPE      (10.0f / 65536.0f)

Spell* GMagicTeleportInfo::AllocSpell(GameThing* caster) const
{
	return NEW(27) SpellTeleport(GetMagicType(), caster);
}

MagicTeleport::MagicTeleport() : next(NULL), TeleportReaction(NULL), Spell(NULL), Player(NULL)
{
	PSys = NULL;
}

MagicTeleport::MagicTeleport(const MapCoords& coords, SpellTeleport* spell)
	: MobileStatic(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_TELEPORT], NULL, 0.0f, 1.0f), next(NULL),
	  TeleportReaction(NULL), Spell(NULL), Player(NULL)
{
	PSys = NULL;
	Spell = spell;
	Player = Spell->GetPlayer();
	if (Player != NULL)
	{
		Player->teleports.AddToFirst(this);
		TeleportReaction = Reaction::CreateReaction(this, REACTION_REACT_TO_TELEPORT, GetPlayer(), 0);
	}
}

bool32_t SpellTeleport::InitWithPos(GameThing* creator, const MapCoords& pos, SpellCastData* cast_data,
                                    const PSysProcessInfo& process_info)
{
	MagicTeleport* teleport = MagicTeleport::Create(pos, this);
	if (teleport != NULL)
	{
		Objects.Add(teleport);
	}
	return Spell::InitWithPos(creator, pos, cast_data, process_info);
}

float SpellTeleport::PayForTeleport(float cost)
{
	return PayFor(cost, true);
}

GMagicTeleportInfo* SpellTeleport::GetMagicInfo() const
{
	GMagicInfo* info = GMagicInfo::Infos[magic_type];
	if (dynamic_cast<GMagicTeleportInfo*>(info) != NULL)
	{
		return (GMagicTeleportInfo*)info;
	}
	return NULL;
}

bool32_t MagicTeleport::Load(GameOSFile& file)
{
	if (MobileStatic::Load(file))
	{
		file.ReadPtr((GameThing**)&TeleportReaction);
		file.ReadPtr((GameThing**)&Spell);
		file.ReadPtr((GameThing**)&Player);
		return true;
	}
	return false;
}

bool32_t MagicTeleport::Save(GameOSFile& file)
{
	if (MobileStatic::Save(file))
	{
		file.WritePtr(TeleportReaction);
		file.WritePtr(Spell);
		file.WritePtr(Player);
		return true;
	}
	return false;
}

bool32_t MagicTeleport::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeSetOnFire(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeThrownByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeStonedAndEatenByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanBeFoughtByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicTeleport::CanActAsAContainer(Creature* creature)
{
	return false;
}

uint32_t MagicTeleport::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_TELEPORT;
}

char* MagicTeleport::GetDebugText()
{
	return "MagicTeleport:";
}

void MagicTeleport::SetToZero()
{
	PSys = NULL;
}

MagicTeleport* MagicTeleport::Create(const MapCoords& pos, SpellTeleport* spell)
{
	MagicTeleport* teleport = NEW(164) MagicTeleport(pos, spell);
	if (teleport != NULL)
	{
		teleport->CallVirtualFunctionsForCreation(pos);
		teleport->SetScale(teleport->GetScale() * 1.18f);
	}
	return teleport;
}

void MagicTeleport::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileStatic::CallVirtualFunctionsForCreation(coords);
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		PSys = PSysInterface::Create(NULL, PARTICLE_TYPE_TELEPORT_VORTEX, point, LHPoint(0.0f, 0.0f, 0.0f), 1.0f,
		                             PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->SetPlayer(GetPlayer());
		}
	}
}

MagicTeleport::~MagicTeleport() {}

// Forgets every pair that was recorded for the living thing.
static void RemovePairsOfLiving(LHLinkedList<LivingDestPosPair>& pairs, Living* living)
{
	LHLinkedNode<LivingDestPosPair>* previous = NULL;
	LHLinkedNode<LivingDestPosPair>* node = pairs.GetStart();
	while (node != NULL)
	{
		LHLinkedNode<LivingDestPosPair>* next = node->next.Get();
		if (node->payload.LivingThing == living)
		{
			if (previous == NULL)
			{
				pairs.head.Set(next);
			}
			else
			{
				previous->next.Set(next);
			}
			pairs.count--;
			delete node;
		}
		else
		{
			previous = node;
		}
		node = next;
	}
}

// Drops the living things that are gone or no longer under this teleport's reaction.
// BW1W120 005fcba0 BW1M119 null
static void ForgetStaleLivings(MagicTeleport* teleport)
{
	LHLinkedList<LivingDestPosPair>& pairs = teleport->LivingMapCoordsPairs;
	LHLinkedNode<LivingDestPosPair>* node = pairs.GetStart();
	while (node != NULL)
	{
		Living* living = node->payload.LivingThing;
		if (living != NULL && living->IsAvailable() == 1 && living->GetReaction() == teleport->TeleportReaction)
		{
			node = node->next.Get();
			continue;
		}
		RemovePairsOfLiving(pairs, living);
		node = pairs.GetStart();
	}
}

GMobileStaticInfo* MagicTeleport::GetMobileStaticInfo()
{
	return &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_TELEPORT];
}

GPlayer* MagicTeleport::GetPlayer()
{
	return Player;
}

bool32_t MagicTeleport::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (Spell != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		return Spell->SpellSeedLink.Get()->ValidForPlaceInHand(status);
	}
	return false;
}

bool32_t MagicTeleport::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (Spell != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		status->PlaceObjectInMagicHand(Spell->SpellSeedLink.Get());
	}
	return false;
}

bool32_t MagicTeleport::IsSolidToNewAbode()
{
	return true;
}

bool32_t MagicTeleport::ValidToApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() != GetPlayer())
	{
		return false;
	}
	return GetPlayer()->teleports.count != 1;
}

bool32_t MagicTeleport::ApplyVillagerDirectlyToTeleport(GInterfaceStatus* status, Villager* villager)
{
	villager->SetTopState(VILLAGER_STATE_FLYING);
	status->GetInterface()->RemoveCurrentHandObjectAndPlaceOnMap(Pos, villager);
	villager->SetTopState(VILLAGER_STATE_LANDED);
	villager->DecideWhatToDo();
	MapCoords dest;
	villager->GetFinalDestPos(&dest);
	AddLivingMapCoordsPair(villager, dest);
	if (DoTeleport(villager, true) == true)
	{
		villager->DecideWhatToDo();
		return GAME_RETURNS_KEEP_IN_HAND;
	}
	return GAME_RETURNS_PLACE_ON_MAP;
}

bool MagicTeleport::ShouldLivingThingReact(Living* living)
{
	bool     result = false;
	GPlayer* player = GetPlayer();
	if (player == NULL)
	{
		return false;
	}
	if (!living->IsMoving())
	{
		return false;
	}
	MapCoords dest;
	living->GetFinalDestPos(&dest);
	for (MagicTeleport* teleport = player->teleports.head; teleport != NULL; teleport = teleport->next)
	{
		if (teleport == this)
		{
			continue;
		}
		uint32_t distanceToDest = GUtils::FastDistance(living->Pos, dest);
		uint32_t distanceViaOther = GUtils::FastDistance(teleport->Pos, dest) + GUtils::FastDistance(living->Pos, Pos);
		if (distanceToDest > distanceViaOther * 1.2f)
		{
			result = true;
			break;
		}
	}
	return result;
}

void MagicTeleport::AddLivingMapCoordsPair(Living* living, const MapCoords& pos)
{
	MapCoords                        position = pos;
	LHLinkedNode<LivingDestPosPair>* node = LivingMapCoordsPairs.GetStart();
	if (node != NULL)
	{
		while (node->payload.LivingThing != living)
		{
			node = node->next.Get();
			if (node == NULL)
			{
				break;
			}
		}
		if (node != NULL)
		{
			node = LivingMapCoordsPairs.GetStart();
			LHLinkedNode<LivingDestPosPair>* previous = NULL;
			while (node != NULL)
			{
				LHLinkedNode<LivingDestPosPair>* following = node->next.Get();
				if (node->payload.LivingThing == living)
				{
					if (node == LivingMapCoordsPairs.GetStart())
					{
						LivingMapCoordsPairs.head.Set(following);
					}
					else
					{
						previous->next.Set(following);
					}
					LivingMapCoordsPairs.count--;
					delete node;
				}
				else
				{
					previous = node;
				}
				node = following;
			}
		}
	}
	if (living != NULL)
	{
		LivingDestPosPair pair;
		pair.LivingThing = living;
		pair.Pos = position;
		LHLinkedNode<LivingDestPosPair>* added =
			new LHLinkedNode<LivingDestPosPair>(pair, LivingMapCoordsPairs.GetStart());
		if (added != NULL)
		{
			LivingMapCoordsPairs.head.Set(added);
			LivingMapCoordsPairs.count++;
		}
	}
}

int MagicTeleport::DoTeleport(Living* living, bool force)
{
	GPlayer* owner = GetPlayer();
	if (owner == NULL)
	{
		return false;
	}
	LivingDestPosPair pair;
	pair.LivingThing = living;
	LHLinkedNode<LivingDestPosPair>* node = LivingMapCoordsPairs.GetStart();
	while (node != NULL && node->payload.LivingThing != pair.LivingThing)
	{
		node = node->next.Get();
	}
	if (node == NULL)
	{
		return false;
	}
	MapCoords* from = &node->payload.Pos;
	float      bestGain = TELEPORT_UNFORCED_MIN_GAIN;
	if (force)
	{
		bestGain = TELEPORT_FORCED_MIN_GAIN;
	}
	MagicTeleport* best = NULL;
	for (MagicTeleport* other = owner->teleports.head; other != NULL; other = other->next)
	{
		if (other != this)
		{
			float gain =
				GUtils::GetDistanceInMetres(from, &living->Pos) - GUtils::GetDistanceInMetres(from, &other->Pos);
			if (gain > bestGain)
			{
				bestGain = gain;
				best = other;
			}
		}
	}
	if (best == NULL)
	{
		return false;
	}
	if (Spell != NULL)
	{
		Spell->SpellEvent(SpellEventInfo(SPELL_EVENT_TYPE_ATOM,
		                                 LHPoint((float)(long)Pos.WholeX() * TELEPORT_MAP_TO_LANDSCAPE, Pos.altitude,
		                                         (float)(long)Pos.WholeZ() * TELEPORT_MAP_TO_LANDSCAPE)));
		GMagicTeleportInfo* teleportInfo = dynamic_cast<GMagicTeleportInfo*>(Spell->GetMagicInfo());
		Spell->PayFor(-bestGain * teleportInfo->field_0x58 * TELEPORT_COST_PER_METRE, true);
	}
	GParticleContainer::CreateSpotVisual(living->Pos, SPOT_VISUAL_VILLAGER_TELEPORT, 1.0f, NULL);
	GParticleContainer::CreateSpotVisual(best->Pos, SPOT_VISUAL_VILLAGER_TELEPORT, 1.0f, NULL);
	MapCoords destination = best->Pos;
	living->MoveByTeleport(destination);
	return true;
}

void MagicTeleport::ActualMoveMapObject(const MapCoords& coords)
{
	Object::ActualMoveMapObject(coords);
	if (Game3dObject != NULL)
	{
		float            scale = GetScale();
		float            yAngle = GetYAngle();
		const MapCoords& pos = Pos;
		LH3DObject*      object3d = Game3dObject;
		{
			LHPoint position;
			GLandscape::ConvertMapCoordToLandscapePoint(pos, position);
			object3d->LH3DObject::SetPosition(position, yAngle, scale);
		}
	}
}

float MagicTeleport::Get2DRadius()
{
	return TELEPORT_RADIUS;
}

void MagicTeleport::Draw()
{
	float   altitude = Pos.altitude;
	LHPoint point;
	point.y = LH3DIsland::GetAltitude(Pos) + altitude;
	point.x = (float)(long)Pos.WholeX() * TELEPORT_MAP_TO_LANDSCAPE;
	point.z = (float)(long)Pos.WholeZ() * TELEPORT_MAP_TO_LANDSCAPE;
	if (Spell != NULL && Spell->SpellSeedLink.Get() != NULL)
	{
		GInterface::SendInvisibleDrawCollision(this, &point, TELEPORT_DRAW_COLLISION_RADIUS);
	}
	if (PSys != NULL)
	{
		PSysProcessInfo info;
		PSys->Process(info, LH3DTech::g_game_time_inc);
		PSys->Draw(1.0f, true);
	}
}

void GPlayer::ProcessTeleports()
{
	FOREACH_LH_LIST_HEAD_SAFE(MagicTeleport, teleport, teleports)
	{
		if (teleport->IsAvailable() == true)
		{
			teleport->ProcessTeleport();
		}
	}
}

// BW1W120 005fc310 BW1M119 013b8630
void MagicTeleport::ToBeDeleted(int delete_now)
{
	Reaction::RemoveAllReactionsInitiatedByObject(this);
	if (TeleportReaction != NULL)
	{
		delete TeleportReaction;
		TeleportReaction = NULL;
	}
	if (!(Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		GPlayer* owner = GetPlayer();
		if (owner == NULL)
		{
			return;
		}
		owner->teleports.Remove(this);
		while (LivingMapCoordsPairs.GetStart() != NULL)
		{
			RemovePairsOfLiving(LivingMapCoordsPairs, LivingMapCoordsPairs.GetStart()->payload.LivingThing);
		}
	}
	MobileStatic::ToBeDeleted(delete_now);
}

float GMagicTeleportInfo::GetRadius() const
{
	return MAGIC_TELEPORT_RADIUS_METRES;
}

bool MagicTeleport::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t MagicTeleport::CanBecomeAPhysicsObject()
{
	return false;
}

bool32_t MagicTeleport::IsEffectReceiver(EffectValues* values)
{
	return false;
}
