#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "SpellFlock.h"
#include "SpellFlockGround.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "SpellFlockFlying.h"
#include "Alignment.h"
#include "Animal.h"
#include "AnimalInfo.h"
#include "AnimalWolf.h"
#include "ContainerInfo.h"
#include "ControlHand.h"
#include "DefensiveShield.h"
#include "Flock.h"
#include "Game.h"
#include "GameInfo.h"
#include "Influence.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "JPSysInterface.h"
#include "Landscape.h"
#include "MagicEffectInfo.h"
#include "MagicFlockFlyingInfo.h"
#include "MagicFlockGroundInfo.h"
#include "ParticleContainer.h"
#include "Player.h"
#include "PSysInterface.h"
#include "PSysProcessInfo.h"
#include "Rand.h"
#include "SpellEventInfo.h"
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h> /* For NEW */
#include <math.h>

#define FLOCK_SPELL_ALLOCATION_LINE           144
#define FLOCK_SPELL_FLOCK_ID                  0xaba52
#define FLOCK_SPELL_MAP_UNITS_PER_METRE       6553.6f
#define FLOCK_SPELL_METRES_PER_MAP_UNIT       (10.0f / 65536.0f)
#define FLOCK_SPELL_MILLISECONDS_PER_SECOND   0.001f
#define FLOCK_SPELL_MIN_DIRECTION_SQUARED     0.0001f
#define FLOCK_SPELL_SIDE_CROSS_THRESHOLD      0.1f
#define FLOCK_SPELL_JITTER_RANGE              0.2f
#define FLOCK_SPELL_JITTER_OFFSET             0.1f
#define FLOCK_SPELL_FLYING_JITTER_X_RAND_LINE 463
#define FLOCK_SPELL_FLYING_JITTER_Z_RAND_LINE 464
#define FLOCK_SPELL_FLYING_SCALE_RAND_LINE    490
#define FLOCK_SPELL_FLYING_SCALE_MINIMUM      2.8f
#define FLOCK_SPELL_FLYING_SCALE_MAXIMUM      3.0f
#define FLOCK_SPELL_GROUND_JITTER_X_RAND_LINE 674
#define FLOCK_SPELL_GROUND_JITTER_Z_RAND_LINE 675
#define FLOCK_SPELL_GROUND_SCALE_RAND_LINE    701
#define FLOCK_SPELL_GROUND_SCALE_MINIMUM      1.5f
#define FLOCK_SPELL_GROUND_SCALE_MAXIMUM      2.0f
#define FLOCK_SPELL_EMIT_PER_SECOND           12.0f
#define FLOCK_SPELL_FLYING_ANGLE_VARIATION    2.0f
#define FLOCK_SPELL_GROUND_ANGLE_VARIATION    2.0f
#define FLOCK_SPELL_DEST_REDUCTION            0.5f
#define FLOCK_SPELL_DEST_MIN_DISTANCE         10.0f
#define FLOCK_SPELL_METRES_PER_CELL           10.0f
#define FLOCK_SPELL_FORMATION                 3
#define FLOCK_SPELL_ANIMALS_PER_PSYS_TARGET   1
#define FLOCK_SPELL_PROCESS_RESULT_FINISHED   5

static GMagicFlockFlyingInfo* GetFlyingInfo(const Spell* spell)
{
	return static_cast<GMagicFlockFlyingInfo*>(spell->GetMagicInfo());
}

static GMagicFlockGroundInfo* GetGroundInfo(const Spell* spell)
{
	return static_cast<GMagicFlockGroundInfo*>(spell->GetMagicInfo());
}

// The leader of a flock is the last of its members.
static Living* GetFlockLeader(const Flock* flock)
{
	return flock != NULL ? const_cast<Flock*>(flock)->Members.GetLast() : NULL;
}

static LHPoint ToMetres(const MapCoords& coords)
{
	return LHPoint(coords.x * FLOCK_SPELL_METRES_PER_MAP_UNIT, coords.altitude + LH3DIsland::GetAltitude(coords),
	               coords.z * FLOCK_SPELL_METRES_PER_MAP_UNIT);
}

// Where the next animal is born: spread along the path of the gesture since the previous game turn, and a little
// off the line.
static void GetSpawnPos(SpellFlock* spell, const MapCoords& previous, float previous_progress, int x_rand_line,
                        int z_rand_line, MapCoords* exact, MapCoords* jittered)
{
	float spread = spell->CreateProgress - previous_progress;
	float fraction = spread != 0.0f ? ((float)spell->NumberCreated - previous_progress) / spread : 1.0f;
	exact->x = previous.x + (int32_t)((float)(spell->PreviousSpawnPos.x - previous.x) * fraction);
	exact->z = previous.z + (int32_t)((float)(spell->PreviousSpawnPos.z - previous.z) * fraction);
	exact->altitude = (spell->PreviousSpawnPos.altitude - previous.altitude) * fraction + previous.altitude;

	*jittered = *exact;
	float jitterX = GAME_FLOAT_RAND(x_rand_line, FLOCK_SPELL_JITTER_RANGE) - FLOCK_SPELL_JITTER_OFFSET;
	jittered->x =
		(int32_t)(((float)exact->x * FLOCK_SPELL_METRES_PER_MAP_UNIT + jitterX) / FLOCK_SPELL_METRES_PER_MAP_UNIT);
	float jitterZ = GAME_FLOAT_RAND(z_rand_line, FLOCK_SPELL_JITTER_RANGE) - FLOCK_SPELL_JITTER_OFFSET;
	jittered->z =
		(int32_t)(((float)exact->z * FLOCK_SPELL_METRES_PER_MAP_UNIT + jitterZ) / FLOCK_SPELL_METRES_PER_MAP_UNIT);
}

// Moves the gesture position on and remembers where it was, for the animals born between the two.
static void AdvanceSpawnPos(SpellFlock* spell, MapCoords* previous, float* previous_progress)
{
	float emitPerSecond = spell->GetNumToEmitPerSecond();
	*previous_progress = spell->CreateProgress;
	spell->CreateProgress +=
		emitPerSecond * (float)GGameInfo::Info.MillisecondsPerGameTurn * FLOCK_SPELL_MILLISECONDS_PER_SECOND;
	*previous = spell->PreviousSpawnPos;
	const LHPoint& gesture = spell->ProcessInfo.GesturePosition;
	spell->PreviousSpawnPos.x = (int32_t)(gesture.x * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	spell->PreviousSpawnPos.z = (int32_t)(gesture.z * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	MapCoords gestureCell;
	gestureCell.x = (int32_t)(gesture.x * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	gestureCell.z = (int32_t)(gesture.z * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	gestureCell.altitude = 0.0f;
	spell->PreviousSpawnPos.altitude = gesture.y - LH3DIsland::GetAltitude(gestureCell);
}

// The spell may only raise animals where its caster has any say.
static bool CanSpawnAt(SpellFlock* spell, const MapCoords& pos)
{
	if (!pos.InBounds())
	{
		return false;
	}
	if (spell->IsHumanPlayerCasting() &&
	    Influence::CalculatePlayerInfluence(spell->Pos, spell->GetPlayer(), 0, (INFL_CALC_TYPE)0, true) <= 0.0f)
	{
		return false;
	}
	return true;
}

// The first animal born leads the flock, and fires off the spell event. The others follow its destination.
static SpellEventInfo MakeLeaderEvent(Living* leader)
{
	LHPoint movement;
	leader->GetMovementDirection(&movement);
	return SpellEventInfo(SPELL_EVENT_TYPE_ATOM, leader->Pos.GetLHPoint(), movement);
}

// BW1W120 007230e0 BW1M119 01526370
float SpellFlockFlying::GetNumToEmitPerSecond()
{
	return FLOCK_SPELL_EMIT_PER_SECOND;
}

// BW1W120 007230f0 BW1M119 01526320
float SpellFlockGround::GetNumToEmitPerSecond()
{
	return FLOCK_SPELL_EMIT_PER_SECOND;
}

// BW1W120 00723100 BW1M119 01526240
Spell* GMagicFlockFlyingInfo::AllocSpell(GameThing* caster) const
{
	return NEW(52) SpellFlockFlying(MagicType, caster);
}

// BW1W120 00723140 BW1M119 015261e0
MESH_LIST GMagicFlockFlyingInfo::GetMeshFromAlignment(float alignment) const
{
	return alignment < AlignmentThreshold ? MSH_A_BAT_1 : MSH_A_SPELL_DOVE;
}

// BW1W120 00723180 BW1M119 01526100
Spell* GMagicFlockGroundInfo::AllocSpell(GameThing* caster) const
{
	return NEW(79) SpellFlockGround(MagicType, caster);
}

// BW1W120 00723210 BW1M119 01525fc0
void SpellFlock::SetToZero()
{
	flock = NULL;
	NumberCreated = 0;
	CreateProgress = 0.0f;
	field_0x10c = 0;
	PreviousSpawnPos.x = 0;
	PreviousSpawnPos.z = 0;
	PreviousSpawnPos.altitude = 0.0f;
}

// BW1W120 00723240 BW1M119 01525f20
float SpellFlock::CalculateCostToMaintain()
{
	GMagicEffectInfo* effectInfo = GetMagicEffectInfo();
	return (float)Objects.count * effectInfo->CostPerEvent + effectInfo->CostToMaintain;
}


void SpellFlock::CloseDown()
{
	SpellWithObjects::CloseDown();
}

// BW1W120 00723280 BW1M119 01525dd0
bool SpellFlock::NeedsContinualPackets(GInterfaceStatus* status)
{
	if (NumberCreated < GetNumberToCreate() && IsHumanPlayerCasting() && status->GetPlayer() == GetPlayer())
	{
		return true;
	}
	return Spell::NeedsContinualPackets(status);
}

// The spell starts where the casting hand is, and brings along the flock that the animals will belong to.
// BW1W120 007232d0 BW1M119 01525c10
int SpellFlock::InitWithPos(GameThing* spell_creator, const MapCoords& pos, SpellCastData* data,
                            const PSysProcessInfo& info)
{
	const LHPoint& gesture = info.GesturePosition;
	PreviousSpawnPos.x = (int32_t)(gesture.x * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	PreviousSpawnPos.z = (int32_t)(gesture.z * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	MapCoords gestureCell;
	gestureCell.x = (int32_t)(gesture.x * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	gestureCell.z = (int32_t)(gesture.z * FLOCK_SPELL_MAP_UNITS_PER_METRE);
	gestureCell.altitude = 0.0f;
	PreviousSpawnPos.altitude = gesture.y - LH3DIsland::GetAltitude(gestureCell);

	flock = NEW(FLOCK_SPELL_ALLOCATION_LINE) Flock(
		pos, (const GFlockInfo*)&GContainerInfo::Definitions[CONTAINER_INFO_FLOCK], GetPlayer(), FLOCK_SPELL_FLOCK_ID);
	flock->FlockDistance = flock->DomainRadius;
	return Spell::InitWithPos(spell_creator, pos, data, info);
}

// Deflects the animals off magical shields, then keeps the flock's own position on its leader.
// BW1W120 007233d0 BW1M119 01525a20
uint32_t SpellFlock::Process()
{
	if (!ClosedDown)
	{
		for (LHLinkedNode<Object*>* node = Objects.GetStart(); node != NULL; node = node->next.Get())
		{
			Object*          object = node->payload;
			LHPoint          pos = object->Pos.GetLHPoint();
			LHPoint          previousPos = object->coords.GetLHPoint();
			DefensiveShield* shield =
				TDefensiveShields::HasCrossedIntoMagicalShield(previousPos, pos, object->GetRadius());
			if (shield != NULL)
			{
				SpellEventInfo event(SPELL_EVENT_TYPE_SPELL, pos);
				event.Target = shield->GetOwnerSpell();
				if (!SpellEvent(event))
				{
					object->SetDying();
				}
				shield->SetHitPoint(pos);
			}
		}
	}
	uint32_t result = SpellWithObjects::Process();
	if (flock != NULL)
	{
		if (flock->IsAvailable() != true)
		{
			flock = NULL;
			return result;
		}
		Living* leader = GetFlockLeader(flock);
		if (leader != NULL)
		{
			flock->Pos = leader->Pos;
		}
	}
	return result;
}

// BW1W120 00723530 BW1M119 015259c0
float SpellFlockFlying::GetDistanceToTravel()
{
	return GetFlyingInfo(this)->DistanceToTravel;
}

// BW1W120 00723540 BW1M119 01525960
float SpellFlockGround::GetDistanceToTravel()
{
	return GetGroundInfo(this)->DistanceToTravel;
}

// BW1W120 00723550 BW1M119 01525910
float SpellFlockFlying::GetAngleVariation()
{
	return FLOCK_SPELL_FLYING_ANGLE_VARIATION;
}

// BW1W120 00723560 BW1M119 015258c0
float SpellFlockGround::GetAngleVariation()
{
	return FLOCK_SPELL_GROUND_ANGLE_VARIATION;
}

// Works out where the animal born at `from` ends up, by pushing a vector as far as the gesture sends it.
// BW1W120 00723570 BW1M119 01525390
bool32_t SpellFlock::GetDestPos(const MapCoords& from, MapCoords* dest)
{
	const LHPoint& gesture = ProcessInfo.GesturePosition;
	const LHPoint& forward = ProcessInfo.CameraForwardUnitVector;
	LHPoint        castPos = SpellCastPos.GetLHPoint();
	float          sideSign;
	LHPoint        direction;
	bool           evenCreated = (NumberCreated & 1) == 0;
	if (!IsHumanPlayerCasting())
	{
		direction = LHPoint(castPos.x - gesture.x, 0.0f, castPos.z - gesture.z);
		if (direction.x * direction.x + direction.z * direction.z < FLOCK_SPELL_MIN_DIRECTION_SQUARED)
		{
			direction = LHPoint(1.0f, 0.0f, 0.0f);
		}
		sideSign = evenCreated ? 1.0f : -1.0f;
	}
	else
	{
		direction = LHPoint(forward.x, 0.0f, forward.z);
		if (direction.x * direction.x + direction.z * direction.z < FLOCK_SPELL_MIN_DIRECTION_SQUARED)
		{
			direction = LHPoint(1.0f, 0.0f, 0.0f);
		}
		LHPoint spawnPos = from.GetLHPoint();
		LHPoint offset(spawnPos.x - castPos.x, 0.0f, spawnPos.z - castPos.z);
		if (offset.x * offset.x + offset.z * offset.z < FLOCK_SPELL_MIN_DIRECTION_SQUARED)
		{
			offset = LHPoint(1.0f, 0.0f, 0.0f);
		}
		float offsetScale = 1.0f / sqrtf(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
		offset *= offsetScale;
		float directionScale =
			1.0f / sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
		direction *= directionScale;
		float cross = offset.z * direction.x - offset.x * direction.z;
		if (cross > FLOCK_SPELL_SIDE_CROSS_THRESHOLD)
		{
			sideSign = 1.0f;
		}
		else if (cross < -FLOCK_SPELL_SIDE_CROSS_THRESHOLD)
		{
			sideSign = -1.0f;
		}
		else
		{
			sideSign = evenCreated ? 1.0f : -1.0f;
		}
	}

	float    angle = GetAngleVariation() * (float)NumberCreated * sideSign / (float)GetNumberToCreate();
	float    cosine = cosf(angle);
	float    sine = sinf(angle);
	LHMatrix rotation;
	rotation.SetIdentity();
	rotation.m[0] = cosine;
	rotation.m[8] = cosine;
	rotation.m[2] = sine;
	rotation.m[6] = -sine;
	rotation.TransformVector(direction);

	float distance = GetDistanceToTravel();
	do
	{
		float   length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
		LHPoint step = direction * (distance / length);
		*dest = from;
		dest->SetMapX(
			(uint16_t)(((float)dest->MapX() * FLOCK_SPELL_METRES_PER_CELL + step.x) / FLOCK_SPELL_METRES_PER_CELL));
		dest->SetMapZ(
			(uint16_t)(((float)dest->MapZ() * FLOCK_SPELL_METRES_PER_CELL + step.z) / FLOCK_SPELL_METRES_PER_CELL));
		distance *= FLOCK_SPELL_DEST_REDUCTION;
	} while (!dest->InBounds() && distance > FLOCK_SPELL_DEST_MIN_DISTANCE);
	return dest->InBounds();
}

// BW1W120 007239b0 BW1M119 01525230
SpellFlockFlying::~SpellFlockFlying()
{
	if (ParticleSystem != NULL)
	{
		delete ParticleSystem;
		ParticleSystem = NULL;
	}
}

// BW1W120 007239e0 BW1M119 015251e0
void SpellFlockFlying::SetToZero()
{
	ParticleSystem = NULL;
	field_0x114 = 0;
	field_0x118 = 0;
	field_0x11c = 0;
}

// BW1W120 00723a30 BW1M119 015250b0
PARTICLE_TYPE SpellFlockFlying::GetParticleType()
{
	float alignment = GetPlayer()->alignment->Value;
	return alignment < GetFlyingInfo(this)->AlignmentThreshold ? PARTICLE_TYPE_FLOCK_FLYING_RAIN_EVIL
	                                                           : PARTICLE_TYPE_FLOCK_FLYING_RAIN_GOOD;
}

// The casting player's hand also gets a gesture effect of its own, in the colour of the flock's alignment.
// BW1W120 00723a80 BW1M119 01524e80
int SpellFlockFlying::InitWithPos(GameThing* spell_creator, const MapCoords& pos, SpellCastData* data,
                                  const PSysProcessInfo& info)
{
	int   result = SpellFlock::InitWithPos(spell_creator, pos, data, info);
	float alignment = GetPlayer()->alignment->Value;
	bool  evil = alignment < GetFlyingInfo(this)->AlignmentThreshold;
	if (NetUnsafeIsMyInterfaceCasting())
	{
		LHPoint metresPos(pos.x * FLOCK_SPELL_METRES_PER_MAP_UNIT, pos.altitude + LH3DIsland::GetAltitude(pos),
		                  pos.z * FLOCK_SPELL_METRES_PER_MAP_UNIT);
		LHPoint velocity(0.0f, 0.0f, 0.0f);
		ParticleSystem = GJPSysInterface::Create(
			NULL, evil ? PARTICLE_TYPE_FLOCK_FLYING_CAST_EVIL : PARTICLE_TYPE_FLOCK_FLYING_CAST_GOOD, metresPos,
			velocity, 1.0f, PSysInterface::NET_GAME_TYPE_LOCAL);
		if (ParticleSystem != NULL)
		{
			ParticleSystem->SetPlayer(GetPlayer());
		}
	}
	return result;
}

// BW1W120 00723b80 BW1M119 01524dd0
int SpellFlockFlying::GetNumberToCreate()
{
	return (int)(GetTribalPower() * (float)GetFlyingInfo(this)->NumberToCreate);
}

// Births the birds, bats or doves of the spell: as many as the gesture has covered.
// BW1W120 00723bc0 BW1M119 015247b0
uint32_t SpellFlockFlying::Process()
{
	Living* leader = GetFlockLeader(flock);
	if (leader != NULL)
	{
		Pos = leader->Pos;
	}
	GMagicFlockFlyingInfo* info = GetFlyingInfo(this);
	if (NumberCreated >= GetNumberToCreate())
	{
		if (ParticleSystem != NULL)
		{
			ParticleSystem->CloseDown();
		}
		return SpellFlock::Process();
	}
	MapCoords previous;
	float     previousProgress;
	AdvanceSpawnPos(this, &previous, &previousProgress);
	while (NumberCreated < CreateProgress)
	{
		NumberCreated++;
		float              alignment = GetPlayer() != NULL ? GetPlayer()->alignment->Value : 0.0f;
		const GAnimalInfo* animalInfo =
			&GAnimalInfo::Infos[alignment < info->AlignmentThreshold ? ANIMAL_INFO_SPELL_BAT : ANIMAL_INFO_SPELL_DOVE];
		MapCoords exact;
		MapCoords pos;
		GetSpawnPos(this, previous, previousProgress, FLOCK_SPELL_FLYING_JITTER_X_RAND_LINE,
		            FLOCK_SPELL_FLYING_JITTER_Z_RAND_LINE, &exact, &pos);
		if (!CanSpawnAt(this, pos))
		{
			continue;
		}
		MapCoords dest;
		dest.x = 0;
		dest.z = 0;
		dest.altitude = 0.0f;
		if (GetDestPos(exact, &dest) != true)
		{
			continue;
		}
		dest.altitude = animalInfo->ageToScale.values[0];
		Animal* animal = Animal::CreateFromType(pos, animalInfo, NULL, flock, 0);
		if (animal == NULL)
		{
			continue;
		}
		animal->SetPos(pos);
		animal->SetScale(GAME_FLOAT_RAND(FLOCK_SPELL_FLYING_SCALE_RAND_LINE,
		                                 FLOCK_SPELL_FLYING_SCALE_MAXIMUM - FLOCK_SPELL_FLYING_SCALE_MINIMUM) +
		                 GetScale() * FLOCK_SPELL_FLYING_SCALE_MINIMUM);
		animal->SetGameAngle((uint16_t)GUtils::GetAngleFromXZ(pos, dest));
		Objects.Add(animal);
		GLandscape::DrawListRebuildCount = 1;
		if (Spell::ParticleSystem != NULL && NumberCreated % FLOCK_SPELL_ANIMALS_PER_PSYS_TARGET == 0)
		{
			Spell::ParticleSystem->AddTarget(animal);
		}
		leader = GetFlockLeader(flock);
		if (leader == NULL)
		{
			continue;
		}
		if (leader == animal)
		{
			SpellEvent(MakeLeaderEvent(leader));
			animal->SetupMoveToPos(dest, ANIMAL_STATE_START_WANDER);
			animal->SetState(0, ANIMAL_STATE_SPECIAL_MOVE_TO_POS);
			flock->FormationState = ANIMAL_STATE_FOLLOW_FLOCK;
			flock->Formation = FLOCK_SPELL_FORMATION;
			flock->DestinationState = ANIMAL_STATE_DECIDE_WHAT_TO_DO;
		}
		else
		{
			animal->SetupMoveToPos(*leader->GetDestPos(), ANIMAL_STATE_START_WANDER);
			animal->SetState(0, ANIMAL_STATE_SPECIAL_MOVE_TO_POS);
		}
	}
	return SpellFlock::Process();
}

// BW1W120 00724100 BW1M119 01524610
void SpellFlockFlying::Draw()
{
	if (ParticleSystem != NULL)
	{
		uint32_t milliseconds = LH3DTech::g_game_time_inc > 1 ? LH3DTech::g_game_time_inc : 1;
		ParticleSystem->SetMagnitude(GGame::g_game->MyInterface()->hand.Get()->DistanceScale);
		PSysProcessInfo processInfo;
		if (ParticleSystem->Process(processInfo, milliseconds) == FLOCK_SPELL_PROCESS_RESULT_FINISHED)
		{
			delete ParticleSystem;
			ParticleSystem = NULL;
			Spell::Draw();
			return;
		}
		ParticleSystem->Draw(1.0f, true);
	}
	Spell::Draw();
}

// BW1W120 00724220 BW1M119 01524560
int SpellFlockGround::InitWithPos(GameThing* spell_creator, const MapCoords& pos, SpellCastData* data,
                                  const PSysProcessInfo& info)
{
	return SpellFlock::InitWithPos(spell_creator, pos, data, info);
}

// BW1W120 00724250 BW1M119 015244b0
int SpellFlockGround::GetNumberToCreate()
{
	return (int)(GetTribalPower() * (float)GetGroundInfo(this)->NumberToCreate);
}

// BW1W120 00724290 BW1M119 01524470
PARTICLE_TYPE SpellFlockGround::GetParticleType()
{
	return PARTICLE_TYPE_FLOCK_GROUND_DUST;
}

// Births the wolves of the spell: as many as the gesture has covered.
// BW1W120 007242a0 BW1M119 01523ea0
uint32_t SpellFlockGround::Process()
{
	Living* leader = GetFlockLeader(flock);
	if (leader != NULL)
	{
		Pos = leader->Pos;
	}
	GMagicFlockGroundInfo* info = GetGroundInfo(this);
	if (NumberCreated >= GetNumberToCreate())
	{
		return SpellFlock::Process();
	}
	MapCoords previous;
	float     previousProgress;
	AdvanceSpawnPos(this, &previous, &previousProgress);
	while (NumberCreated < CreateProgress)
	{
		NumberCreated++;
		MapCoords exact;
		MapCoords pos;
		GetSpawnPos(this, previous, previousProgress, FLOCK_SPELL_GROUND_JITTER_X_RAND_LINE,
		            FLOCK_SPELL_GROUND_JITTER_Z_RAND_LINE, &exact, &pos);
		if (!CanSpawnAt(this, pos))
		{
			continue;
		}
		MapCoords dest;
		dest.x = 0;
		dest.z = 0;
		dest.altitude = 0.0f;
		if (GetDestPos(exact, &dest) != true)
		{
			continue;
		}
		dest.altitude = 0.0f;
		Animal* animal = Animal::CreateFromType(pos, &GAnimalInfo::Infos[ANIMAL_INFO_SPELL_WOLF], NULL, flock, 0);
		if (animal == NULL)
		{
			continue;
		}
		animal->SetPlayer(GetPlayer());
		animal->SetScale(GAME_FLOAT_RAND(FLOCK_SPELL_GROUND_SCALE_RAND_LINE,
		                                 FLOCK_SPELL_GROUND_SCALE_MAXIMUM - FLOCK_SPELL_GROUND_SCALE_MINIMUM) +
		                 GetScale() * FLOCK_SPELL_GROUND_SCALE_MINIMUM);
		animal->SetGameAngle((uint16_t)GUtils::GetAngleFromXZ(pos, dest));
		Objects.Add(animal);
		GParticleContainer::CreateSpotVisual(pos, SPOT_VISUAL_MAGIC_OBJECT_CREATED, 1.0f, NULL);
		GLandscape::DrawListRebuildCount = 1;
		if (Spell::ParticleSystem != NULL)
		{
			Spell::ParticleSystem->AddTarget(animal);
		}
		SpellWolf* wolf = dynamic_cast<SpellWolf*>(animal);
		leader = GetFlockLeader(flock);
		if (leader == NULL || wolf == NULL)
		{
			continue;
		}
		if (leader == animal)
		{
			SpellEvent(MakeLeaderEvent(leader));
			wolf->SetFinalDestPos(exact, dest, info->FinalDestinationWidth);
		}
		else
		{
			wolf->SetFinalDestPos(exact, *leader->GetDestPos(), info->FinalDestinationWidth);
		}
	}
	return SpellFlock::Process();
}


bool32_t SpellFlock::Load(GameOSFile& file)
{
	if (SpellWithObjects::Load(file))
	{
		file.ReadPtr((GameThing**)&flock);
		file.ReadIt(NumberCreated);
		file.ReadIt(CreateProgress);
		file.ReadIt(PreviousSpawnPos);
		file.ReadIt(field_0x10c);
		return true;
	}
	return false;
}

// BW1W120 007248a0 BW1M119 01523b10
bool32_t SpellFlock::Save(GameOSFile& file)
{
	if (!SpellWithObjects::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)flock);
	file.WriteIt(NumberCreated);
	file.WriteIt(CreateProgress);
	file.WriteIt(PreviousSpawnPos);
	file.WriteIt(field_0x10c);
	return true;
}

// BW1W120 007249d0 BW1M119 015239a0
bool32_t SpellFlockFlying::Load(GameOSFile& file)
{
	if (!SpellFlock::Load(file))
	{
		return false;
	}
	file.ReadIt(field_0x114);
	file.ReadIt(field_0x118);
	file.ReadIt(field_0x11c);
	return true;
}

// BW1W120 00724ac0 BW1M119 01523820
bool32_t SpellFlockFlying::Save(GameOSFile& file)
{
	if (!SpellFlock::Save(file))
	{
		return false;
	}
	file.WriteIt(field_0x114);
	file.WriteIt(field_0x118);
	file.WriteIt(field_0x11c);
	return true;
}


bool32_t SpellFlockGround::Load(GameOSFile& file)
{
	return SpellFlock::Load(file) != false;
}

bool32_t SpellFlockGround::Save(GameOSFile& file)
{
	return SpellFlock::Save(file) != false;
}
