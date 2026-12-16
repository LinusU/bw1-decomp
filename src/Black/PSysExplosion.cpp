#include "GameTimeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/RootsPile.h>
#include <Lionhead/LH3DLib/development/Water.h>
#include "PSysModifiers.h"
#include "PSysRules.h"

#include "Game3DObject.h"
#include "Object.h"
#include "PSysGlobal.h"
#include "DefensiveShield.h"
#include "Game.h"
#include "GameInfo.h"
#include "MagicEffectInfo.h"
#include "MagicInfo.h"
#include "MapCellConstants.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "SpellEventInfo.h"
#include "Utils.h"

uint32_t UR_Explosion::CollectionData::GetSaveType()
{
	return GAME_THING_TYPE_UR_EXPLOSION_COLLECTION_DATA;
}

char* UR_Explosion::CollectionData::GetDebugText()
{
	return PSYS_DEBUG_TEXT;
}

#define EXPLOSION_DEFAULT_SHIELD_RADIUS  5.0f
#define EXPLOSION_SHIELD_PROBE_HEIGHT    200.0f
#define EXPLOSION_SHIELD_OBJECT_RADIUS   2.0f
#define EXPLOSION_MIN_TRIBAL_POWER_SCALE 1.0f
#define EXPLOSION_MAX_TRIBAL_POWER_SCALE 5.0f
#define EXPLOSION_SEARCH_MARGIN          20.0f
#define EXPLOSION_ROOTS_SCALE            8.0f
#define EXPLOSION_WATER_CIRCLE_GROWTH    10.0f
#define EXPLOSION_WATER_CIRCLE_SCALES    3
#define EXPLOSION_DEBRIS_COUNT           5
#define EXPLOSION_DEBRIS_SPREAD          4.0f
#define EXPLOSION_DEBRIS_MIN_SCALE       0.8f
#define EXPLOSION_DEBRIS_MAX_SCALE       1.2f
#define EXPLOSION_DEBRIS_BLAST_UNUSED    6.0f
#define EXPLOSION_BLAST_CENTRE_DEPTH     5.0f
#define EXPLOSION_BEAM_DURATION          60
#define EXPLOSION_BEAM_SCALE             1.0f
#define EXPLOSION_SMOKE_SCALE            8.0f
#define EXPLOSION_SMOKE_SECONDS          4.0f
#define EXPLODE_OBJECT_MESH_FORCE        15.0f
#define EXPLODE_OBJECT_MESH_UNUSED       3.0f

struct ExplodeObjectInf
{
	LH3DMesh* Mesh;
	LHMatrix  Matrix;
	LHPoint   Centre;
	float     Force;
	float     Unused;
};

struct ExplodeObjectInf2 : public ExplodeObjectInf
{
};

// The first two lists are not used by the decompiled code yet; the original keeps them here.
struct ExplodeObjectUnused
{
	uint8_t field_0x0[0x1c];
};

struct ExplodeObjectList
{
	uint8_t                field_0x0[0x1c];
	GJVector<uint32_t> Items;
};

// BW1W120 00d4e350
static GJVector<ExplodeObjectList> UnusedObjectLists;

// A growing list like GJVector, with an allocator that keeps a flag.
struct ExplodeObjectUnusedList
{
	ExplodeObjectUnused* Data;
	long                 Capacity;
	long                 Size;
	long                 GrowthIncrement;
	uint32_t             field_0x10;
	bool                 Flag;

	ExplodeObjectUnusedList() : Data(NULL), Capacity(0), Size(0), GrowthIncrement(10), Flag(false) {}
	~ExplodeObjectUnusedList()
	{
		ExplodeObjectUnused* end = Data + Size;
		delete[] (char*)Data;
	}
};

// BW1W120 00d4e338
static ExplodeObjectUnusedList UnusedObjects;

// BW1W120 00d4e320
static GJVector<ExplodeObjectInf> Explosions;

// BW1W120 00d4e308
static GJVector<ExplodeObjectInf2> SecondaryExplosions;

static void AddExplodeObject(LH3DObject* object, const LHMatrix& matrix, const LHPoint& centre, float force,
                             float unused, bool use_second_rule)
{
	LH3DMesh* mesh = object->GetMesh();
	if (mesh == NULL)
	{
		return;
	}
	ExplodeObjectInf2 inf;
	inf.Mesh = mesh;
	inf.Matrix = matrix;
	inf.Centre = centre;
	inf.Force = force;
	inf.Unused = unused;
	if (use_second_rule)
	{
		SecondaryExplosions.PushBack(inf);
	}
	else
	{
		Explosions.PushBack(inf);
	}
}

static void AddWaterCircle(const LHPoint& position, float growth)
{
	for (unsigned long i = 0; i < GWATER_MAX_CIRCLES; i++)
	{
		if (!GWater::g_circle[i].IsValid())
		{
			GWater::g_circle[i].SetValid(true);
			GWater::g_circle[i].Pos.Set(position);
			GWater::g_circle[i].Growth = growth;
			GWater::g_circle[i].Age = 0;
			GWater::g_circle[i].Size = 1.0f;
			GWater::g_circle[i].Aspect = 1.0f;
			GWater::g_circle[i].Frame = GWATER_PLOUF_FRAME;
			GWater::g_circle[i].Angle = 0.0f;
			GWater::g_circle[i].Colour = 0xffffffff;
			GWater::g_circle[i].AgeSpeed = 1.0f;
			GWater::g_count_activated_circle++;
			return;
		}
	}
}

static bool ValidatePointer(GTPointer<Object>& pointer)
{
	if (pointer.Pointer == NULL)
	{
		return false;
	}
	if (pointer.Pointer->IsAvailable() == true)
	{
		pointer.GameTurnValidated = GGame::g_game->GetGameTurn();
		return true;
	}
	pointer.Pointer = NULL;
	return false;
}

// BW1W120 0067e090 BW1M119 01401d20
UR_Explosion::UR_Explosion(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	MaxObjectsToDelete = 20;
	MaxObjectsToExplode = 20;
	BeamDelay = 0.0f;
	InitialDelay = 3.5f;
	MaxDistance = 100.0f;
	BlastSpeed = 10.0f;
	SpreadSpeed = 10.0f;
	TimeToDoEventsFor = 5.0f;
	SmokeDelay = 3.0f;
}

// BW1W120 0067e140 BW1M119 01401c10
UR_Explosion::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), NumObjectsExploded(0), NumObjectsDeleted(0)
{
	ObjectsRemain = false;
	Radius = 0.0f;
	SmokeStarted = false;
	BeamStarted = false;
	Beam = NULL;
	Blocked = false;
	FirstUpdate = true;
}

// BW1W120 0067e200 BW1M119 01401410
void UR_Explosion::InitCollection(AtomCollection* collection, CollectionData* data) const
{
	PSysManager* manager = collection->Manager;
	float        shieldRadius = EXPLOSION_DEFAULT_SHIELD_RADIUS;
	if (manager->OwnerSpell != NULL)
	{
		shieldRadius = ((Spell*)manager->OwnerSpell)->GetMagicInfo()->GetMagicEffectInfo()->GetRadius();
	}
	DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(data->Origin, shieldRadius);
	if (shield != NULL)
	{
		LHPoint above(data->Origin.x, data->Origin.y + EXPLOSION_SHIELD_PROBE_HEIGHT, data->Origin.z);
		LHPoint hitPoint;
		shield->FindIntersect(above, data->Origin, shieldRadius, &hitPoint);
		shield->SetHitPoint(hitPoint);
		SpellEventInfo info(SPELL_EVENT_TYPE_SPELL, data->Origin);
		info.Target = shield->GetOwnerSpell();
		if (!manager->SpellEvent(info))
		{
			data->Blocked = true;
		}
	}
	data->Objects.SetSize(0);
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (data->Blocked == true || manager->IsInState(closeDown) == true)
	{
		return;
	}

	MapCoords originCoords(data->Origin);
	if (originCoords.IsDryLand())
	{
		NEW(184) RootsPile(data->Origin, PSysManager::PSysFloatRand(TWO_PI), EXPLOSION_ROOTS_SCALE, MSH_T_ROOTS_PILE);
	}
	else
	{
		AddWaterCircle(data->Origin, EXPLOSION_WATER_CIRCLE_GROWTH * 0.5f);
		AddWaterCircle(data->Origin, EXPLOSION_WATER_CIRCLE_GROWTH * 0.7f);
		AddWaterCircle(data->Origin, EXPLOSION_WATER_CIRCLE_GROWTH);
	}

	MapCoords centre;
	centre.SetX(data->Origin.x);
	centre.SetZ(data->Origin.z);
	centre.SetAltitude(0.0f);
	MapCoords coords = centre;

	float maxDistance = MaxDistance;
	if (manager->OwnerSpell != NULL)
	{
		float power = ((Spell*)manager->OwnerSpell)->GetTribalPower();
		power = min(EXPLOSION_MAX_TRIBAL_POWER_SCALE, power);
		power = max(EXPLOSION_MIN_TRIBAL_POWER_SCALE, power);
		maxDistance *= power;
	}
	long size = (long)ceil((maxDistance + EXPLOSION_SEARCH_MARGIN) / MetresPerMapCell);
	long count = size * size;
	long spiralX = 1;
	long spiralZ = 1;
	while (count != 0)
	{
		if (coords.InBounds() == true)
		{
			MapCellIterator it = coords.ToMap()->GetFirstIterator();
			while (it.object != NULL)
			{
				if (coords.IsEqual(it->Pos.ToMap()) && it->IsAvailable() == true &&
				    GUtils::GetDistanceInMetres(centre, it->Pos) < it->Get2DRadius() + maxDistance)
				{
					GTPointer<Object> entry;
					entry.Pointer = it.object;
					entry.GameTurnValidated = GGame::g_game->GetGameTurn();
					data->Objects.PushBack(entry);
					data->ObjectsRemain = true;
				}
				it.object = it.object->GetMapChild(*it.cell);
				it.MoveToMobileObsIfNeededAndPoss();
			}
		}
		coords += *GUtils::Spiral(spiralX, spiralZ);
		count--;
	}

	data->Radius = 0.0f;
	for (long i = 0; i < EXPLOSION_DEBRIS_COUNT; i++)
	{
		LH3DObject* debris = LH3DObject::Create(LH3DObject::STATIC);
		if (debris == NULL)
		{
			continue;
		}
		debris->SetMesh(LH3DMesh::GetPackedMesh(MSH_Z_SPELLROCK01), NULL, NULL);
		float   offsetZ = PSysManager::PSysFloatRand(-EXPLOSION_DEBRIS_SPREAD, EXPLOSION_DEBRIS_SPREAD);
		LHPoint position(PSysManager::PSysFloatRand(-EXPLOSION_DEBRIS_SPREAD, EXPLOSION_DEBRIS_SPREAD) + data->Origin.x,
		                 data->Origin.y, offsetZ + data->Origin.z);
		float   scale = PSysManager::PSysFloatRand(EXPLOSION_DEBRIS_MIN_SCALE, EXPLOSION_DEBRIS_MAX_SCALE);
		debris->SetPosition(position, PSysManager::PSysFloatRand(TWO_PI), scale);
		LHPoint blastCentre;
		AddExplodeObject(debris, debris->matrix, *data->GetBlastCentre(&blastCentre), BlastSpeed,
		                 EXPLOSION_DEBRIS_BLAST_UNUSED, false);
		debris->Release();
	}
}

// BW1W120 0067e8c0 BW1M119 inlined
LHPoint* UR_Explosion::CollectionData::GetBlastCentre(LHPoint* centre) const
{
	centre->x = Origin.x;
	centre->y = Origin.y - EXPLOSION_BLAST_CENTRE_DEPTH;
	centre->z = Origin.z;
	return centre;
}

// BW1W120 0067e900 BW1M119 01400bd0
void UR_Explosion::UpdateCollection(AtomCollection* collection, CollectionData* data) const
{
	if (data->Beam != NULL && data->Beam->IsAvailable() != true)
	{
		data->Beam = NULL;
	}
	data->Radius += PSysManager::TimeStep * SpreadSpeed;
	data->ObjectsRemain = false;
#if defined(BW1_NATIVE)
	long i;
	for (i = 0; i < data->Objects.Size; i++)
#else
	for (long i = 0; i < data->Objects.Size; i++)
#endif
	{
		ValidatePointer(data->Objects[i]);
		if (data->Objects[i].Pointer != NULL)
		{
			data->ObjectsRemain = true;
		}
	}
	if (data->NumObjectsExploded >= MaxObjectsToExplode && data->NumObjectsDeleted >= MaxObjectsToDelete)
	{
		data->ObjectsRemain = false;
	}
	if (!data->ObjectsRemain)
	{
		data->Objects.SetSize(0);
	}

	bool handled = false;
	for (i = 0; i < data->Objects.Size && !handled; i++)
	{
		GTPointer<Object>& slot = data->Objects[i];
		Object*            object = slot.Pointer;
		if (object == NULL || object->Game3dObject == NULL)
		{
			continue;
		}
		LHPoint position;
		GLandscape::ConvertMapCoordToLandscapePoint(object->Pos, position);
		LHPoint offset = position - data->Origin;
		float   reach = object->GetRadius() + data->Radius;
		if (reach * reach < offset.x * offset.x + offset.y * offset.y + offset.z * offset.z)
		{
			continue;
		}

		DefensiveShield* shield = TDefensiveShields::IsPointInAMagicalShield(position, EXPLOSION_SHIELD_OBJECT_RADIUS);
		if (shield != NULL)
		{
			shield->SetHitPoint(position);
			SpellEventInfo info(SPELL_EVENT_TYPE_SPELL, position, offset);
			info.Target = shield->GetOwnerSpell();
			if (!collection->Manager->SpellEvent(info))
			{
				slot.Pointer = NULL;
			}
		}
		ValidatePointer(slot);
		if (slot.Pointer != NULL)
		{
			Object* actual = (Object*)slot.Pointer->GetActualObjectToEffect(collection->GetPlayer(), true);
			slot.Pointer = actual;
			if (actual != NULL)
			{
				slot.GameTurnValidated = GGame::g_game->GetGameTurn();
			}
		}
		if (slot.Pointer != NULL)
		{
			LHPoint target;
			GLandscape::ConvertMapCoordToLandscapePoint(slot.Pointer->Pos, target);
			SpellEventInfo info(SPELL_EVENT_TYPE_DESTROY, target);
			info.Target = slot.Pointer;
			if (collection->Manager->SpellEvent(info) == true)
			{
				handled = true;
				ValidatePointer(slot);
				Object* victim = slot.Pointer;
				if (victim != NULL && victim->IsCreature() == false && data->NumObjectsExploded < MaxObjectsToExplode)
				{
					data->NumObjectsExploded++;
					LHPoint blastCentre;
					PSysGlobal::ExplodeObjectMesh(victim, *data->GetBlastCentre(&blastCentre), BlastSpeed,
					                              EXPLOSION_DEBRIS_BLAST_UNUSED, false);
				}
				if (slot.Pointer != NULL && data->NumObjectsDeleted < MaxObjectsToDelete)
				{
					data->NumObjectsDeleted++;
					if (PSysGlobal::ExplosionsDestroyObjects)
					{
						slot.Pointer->DestroyedByBeam();
					}
				}
			}
			slot.Pointer = NULL;
		}
	}
}

// BW1W120 0067ece0 BW1M119 014007f0
bool UR_Explosion::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	data->Origin = *collection->GetCurrentParentPos();
	data->Origin.y = LH3DIsland::GetAltitude(data->Origin);
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (!data->Blocked && !collection->Manager->IsInState(closeDown) && data->FirstUpdate &&
	    collection->GetAge() > InitialDelay)
	{
		InitCollection(collection, data);
		data->FirstUpdate = false;
	}
	if (!data->Blocked && !collection->Manager->IsInState(closeDown))
	{
		if (!data->FirstUpdate && collection->GetAge() < InitialDelay + TimeToDoEventsFor)
		{
			SpellEventInfo info(SPELL_EVENT_TYPE_ATOM, data->Origin);
			collection->Manager->SpellEvent(info);
		}
		if (!data->BeamStarted && collection->GetAge() > BeamDelay)
		{
			data->Beam = GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
				MapCoords(data->Origin), SPOT_VISUAL_BEAM_EXPLOSION_FX, EXPLOSION_BEAM_SCALE, EXPLOSION_BEAM_DURATION,
				NULL);
			data->BeamStarted = true;
		}
		if (!data->SmokeStarted && collection->GetAge() > SmokeDelay)
		{
			data->SmokeStarted = true;
			SPOT_VISUAL_TYPE type = SPOT_VISUAL_SMOKE;
			if (!MapCoords(data->Origin).IsDryLand())
			{
				type = SPOT_VISUAL_STEAM;
			}
			GParticleContainer::CreateSpotVisualWithSpecifiedDuration(
				MapCoords(data->Origin), type, EXPLOSION_SMOKE_SCALE,
				(long)GGameInfo::Info.ConvertRealWorldSecondsToGameTicks(EXPLOSION_SMOKE_SECONDS), NULL);
		}
	}
	else
	{
		if (data->Beam != NULL)
		{
			static_cast<GParticleContainer*>(data->Beam)->CloseDown();
			data->Beam = NULL;
		}
		data->Objects.SetSize(0);
	}
	UpdateCollection(collection, data);
	return true;
}

// BW1W120 006811d0 BW1M119 inlined
void PSysGlobal::ClearSecondaryExplosions()
{
	SecondaryExplosions.SetSize(0);
}

// BW1W120 00681200 BW1M119 inlined
void PSysGlobal::ClearExplosions()
{
	Explosions.SetSize(0);
}

void PSysGlobal::ExplodeObjectMesh(Object* object, bool unused)
{
	ExplodeObjectMesh(object, object->Pos.GetLHPoint(), PSYS_GLOBAL_EXPLODE_OBJECT_MESH_FORCE,
	                  PSYS_GLOBAL_EXPLODE_OBJECT_MESH_UNUSED, false);
}

void PSysGlobal::ExplodeObjectMesh(Object* object, const LHPoint& point, float force, float unused,
                                   bool use_second_rule)
{
	if (object != NULL && object->Game3dObject != NULL)
	{
		LHMatrix matrix;
		object->GetWorldMatrix(&matrix);
		AddExplodeObject(object->Game3dObject, matrix, point, force, unused, use_second_rule);
	}
}

// BW1W120 006814e0 BW1M119 0108c3b0
bool UR_ExplodeObject::ModifyAtomCollection(AtomCollection* collection) const
{
	while (Explosions.Size != 0)
	{
		ExplodeObjectInf inf = Explosions[Explosions.Size - 1];
		Explosions.SetSize(Explosions.Size - 1);
		ExplodeMesh(collection, NextGroups, inf.Mesh, inf.Matrix, MaxTrigsPerFrag, inf.Centre, inf.Force);
	}
	return true;
}

// BW1W120 00681560 BW1M119 0108c530
bool UR_ExplodeObject2::ModifyAtomCollection(AtomCollection* collection) const
{
	while (SecondaryExplosions.Size != 0)
	{
		ExplodeObjectInf2 inf = SecondaryExplosions[SecondaryExplosions.Size - 1];
		SecondaryExplosions.SetSize(SecondaryExplosions.Size - 1);
		ExplodeMesh2(collection, NextGroups, inf.Mesh, inf.Matrix, MaxDepth, inf.Centre, inf.Force);
	}
	return true;
}
