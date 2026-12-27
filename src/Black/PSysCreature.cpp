#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "ColourConstants.h"
#include "HalfLifeConstants.h"
#include <chlasm/SoundAction.h> /* For enum SOUND_SPELL_CREATURE_WHISPS */

#include "PSysAtomCore.h"
#include "PSysRules.h"
#include "Creature.h"
#include "CreatureReceiveSpell.h"
#include "Game.h"
#include "MagicCreatureSpellInfo.h"
#include "PSysManager.h"
#include "PSysPCreator.h"
#include "ParticleCreator.h"
#include "SpellCreature.h"

#define FREEZE_SPREAD_FRACTION 0.29999998f

#define GENERIC_SPELL_HEIGHT_TAPER_START      0.7f
#define GENERIC_SPELL_HEIGHT_TAPER_RECIPROCAL 3.3333333f
#define GENERIC_SPELL_ORBIT_SCALE             1.2f
#define GENERIC_SPELL_WOBBLE_X_RATE           1.3f
#define GENERIC_SPELL_WOBBLE_Y_RATE           1.13f
#define GENERIC_SPELL_WOBBLE_Y_SLOW_RATE      0.53f
#define GENERIC_SPELL_WOBBLE_Z_RATE           0.9f
#define GENERIC_SPELL_WOBBLE_Z_FAST_RATE      2.72f
#define GENERIC_SPELL_MIN_ALPHA               20.0f
#define GENERIC_SPELL_ALPHA_RANGE             30.0f

const float GenericSpellFadeInTime = 0.5f;

// Finds the creature that the creature spell on the parent atom's collection is cast on.
// BW1W120 inlined BW1M119 inlined
static Creature* FindSpellCreature(AtomCollection* collection)
{
	if (collection->ParentAtom == NULL)
	{
		return NULL;
	}
	AtomCollection*         parentCollection = collection->ParentAtom->Collection;
	const UR_CreatureSpell* spell;
	parentCollection->FindModifier(spell);
	if (spell == NULL)
	{
		return NULL;
	}
	UR_CreatureSpell::CollectionData* spellData;
	parentCollection->GetModifierData(spell, spellData);
	return spellData->Target.Pointer;
}

UR_CreatureSpell::UR_CreatureSpell(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags ^= PSYS_MODIFIER_FLAGS_CREATES_ATOMS;
	SoundCreatureSpell.Action = SOUND_SPELL_CREATURE_WHISPS;
	SoundCreatureSpell.Looping = true;
	SoundCreatureSpell.SoftRelease = true;
}

// BW1W120 00677f90 BW1M119 013f4980
bool UR_CreatureSpell::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		if (collection->Manager->Targets.GetNumObjects() != 0)
		{
			data->Target.Pointer = dynamic_cast<Creature*>(collection->Manager->Targets.TakeTargetObject());
			if (data->Target.Pointer != NULL)
			{
				data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
			}
		}
		if (data->Target.Pointer == NULL)
		{
			return false;
		}

		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = NEW(60) RenderParticleCreatureRef(data->Target.Pointer);
		atom->LocalPos = data->Target.Pointer->GetCreature3D()->position;
		atom->StartSound(SoundCreatureSpell);
		if (!collection->Manager->IsScriptCasting())
		{
			PSysSoundAction castSound = SoundCreatureSpellCast;
			if (collection->Manager->IsCreatureCasting())
			{
				castSound.Action = SOUND_SPELL_CREATURE_SPELL_CAST_BY_OTHER_CREATURE;
			}
			atom->StartSound(castSound);
		}
	}

	if (data->Target.Pointer != NULL)
	{
		if (data->Target.Pointer->IsAvailable() == true)
		{
			data->Target.GameTurnValidated = GGame::g_game->GetGameTurn();
		}
		else
		{
			data->Target.Pointer = NULL;
		}
	}

	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (collection->Manager->IsInState(closeDown))
	{
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			atom->StopAllSounds();
		}
	}
	return true;
}

// BW1W120 006781a0 BW1M119 013f43b0
bool UR_CreatureSpellItch::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	if (data->FirstUpdate)
	{
		for (long i = 0; i < NumAtoms; i++)
		{
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
		}
		data->FirstUpdate = false;
	}

	Creature* creature = FindSpellCreature(collection);
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}

	LHPoint bonePos = *creature3d->GetBonePos(creature3d->GrowBone);
	LHPoint mirrorBonePos = *creature3d->GetBonePos(creature3d->GetMirrorBone(creature3d->GrowBone));
	LHPoint centre = (bonePos + mirrorBonePos) * 0.5f;
	LHPoint radius = (bonePos - centre) * 1.5f;
	LHPoint sideways(radius.z, 0.0f, -radius.x);
	if (sideways.x != 0.0f || sideways.y != 0.0f || sideways.z != 0.0f)
	{
		sideways = sideways * (radius.GetNorme() / sideways.GetNorme());
	}

	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		if (collection->GetAge() > PauseBeforeGotoCreature)
		{
			float angle = (float)fmod(collection->GetAge() * OrbitSpeed, TWO_PI);
			atom->LocalPos = radius * cos(angle) + centre + sideways * sin(angle);
		}
		else
		{
			collection->Manager->GetCurrentGesturePosn(&atom->LocalPos);
		}
	}
	return true;
}

// BW1W120 00678610 BW1M119 013f3df0
bool UR_CreatureSpellFreeze::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	data->FirstUpdate = false;

	Creature* creature = FindSpellCreature(collection);
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}

	float& emitTime = data->EmitTime;
	emitTime += (float)MaxAtoms / DieAge * PSysManager::TimeStep;
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (!collection->Manager->IsInState(closeDown))
	{
		while ((float)data->NumEmitted < emitTime && collection->Atoms.Count < MaxAtoms)
		{
			data->NumEmitted++;
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
			atom->BaseScale *= creature3d->Size1;

			float spread = creature3d->Size1 * FREEZE_SPREAD_FRACTION;
			long  bone = creature3d->RightFoot;
			if (PSysManager::PSysFloatRand(1.0f) >= 0.5f)
			{
				bone = creature3d->GetMirrorBone(creature3d->RightFoot);
			}
			const LHMatrix& boneMatrix = creature3d->GetSafeBuffer()[bone];
			LHPoint         pos = boneMatrix.GetPos();
			LHPoint         offset;
			PSysManager::PSysRandR3(&offset);
			pos += offset * spread;
			collection->GlobalToLocal(&pos);
			atom->LocalPos = pos;

			LHPoint direction;
			PSysManager::PSysRandR3(&direction);
			atom->Velocity = direction * (InitSpeed * creature3d->Size1);
		}
	}

	for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
	{
		AtomCore* next = atom->Next;
		float     age = atom->GetAtomAge();
		LHPoint   pos = atom->LocalPos;
		float     minHeight = MinHeight * creature3d->Size1;
		float     altitude = LH3DIsland::GetAltitude(pos);
		if (pos.y - altitude < minHeight)
		{
			atom->LocalPos = LHPoint(pos.x, altitude + minHeight, pos.z);
		}
		if (age > DieAge)
		{
			collection->DeleteFromAtomList(atom);
		}
		atom = next;
	}
	return true;
}

// BW1W120 00678a50 BW1M119 013f3960
bool UR_CreatureSpellCompassion::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	CollectionData* data;
	collection->GetModifierData(this, data);
	data->FirstUpdate = false;

	AtomCore* parentAtom = collection->ParentAtom;
	Creature* creature = FindSpellCreature(collection);
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}
	if ((float)MaxAtoms / DieAge <= 0.0f)
	{
		return false;
	}

	float& emitTime = data->EmitTime;
	emitTime += PSysManager::TimeStep * ((float)MaxAtoms / DieAge);
	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (!collection->Manager->IsInState(closeDown))
	{
		while ((float)data->NumEmitted < emitTime && collection->Atoms.Count < MaxAtoms)
		{
			data->NumEmitted++;
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, NextGroups);
			atom->Particle = PCreator->CreateParticle(atom);
			atom->BaseScale *= creature3d->Size1;

			LHPoint pos;
			parentAtom->GetRandomSurfacePos(&pos);
			collection->GlobalToLocal(&pos);
			atom->LocalPos = pos;

			LHPoint direction;
			PSysManager::PSysRandR3(&direction);
			atom->Velocity = direction * (InitSpeed * creature3d->Size1);
		}
	}

	for (AtomCore* atom = collection->Atoms.First; atom != NULL;)
	{
		AtomCore* next = atom->Next;
		if (atom->GetAtomAge() > DieAge)
		{
			collection->DeleteFromAtomList(atom);
		}
		atom = next;
	}
	return true;
}

bool UR_CreatureSpellGeneric::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	PSysManager* manager = collection->Manager;
	LHPoint      gesturePos;
	manager->GetCurrentGesturePosn(&gesturePos);
	CollectionData* data;
	collection->GetModifierData(this, data);

	Creature* creature = FindSpellCreature(collection);
	if (creature == NULL)
	{
		return false;
	}
	LH3DCreature* creature3d = creature->GetCreature3D();
	if (creature3d == NULL)
	{
		return false;
	}

	SpellCreature* spell = NULL;
	if (manager->OwnerSpell != NULL)
	{
		spell = static_cast<Spell*>(manager->OwnerSpell)->IsSpellCreature();
	}
	if (spell == NULL)
	{
		return false;
	}
	int spellType = spell->GetMagicInfo()->SpellType;
	if (spellType == CREATURE_RECEIVE_SPELL_ANTI_SPELL)
	{
		return false;
	}

	if (data->FirstUpdate)
	{
		data->FirstUpdate = false;
		data->Start = creature3d->position;
		data->End = gesturePos;
	}

	if (collection->GetAge() > DelayBeforeEmit)
	{
		if ((float)NumAtoms > data->EmitTime)
		{
			data->EmitTime += (float)NumAtoms * PSysManager::TimeStep / EmitDuration;
			if ((float)NumAtoms < data->EmitTime)
			{
				data->EmitTime = (float)NumAtoms;
			}
		}
	}
	while ((float)data->NumEmitted < data->EmitTime)
	{
		data->NumEmitted++;
		AtomCore* atom = AtomCore::Create();
		collection->InitNewAtom(atom, NextGroups);
		atom->Particle = PCreator->CreateParticle(atom);
		AtomData* atomData;
		atom->GetModifierData(this, atomData);
		atomData->BaseScale = atom->BaseScale;
		atomData->ThetaSpeed = PSysManager::PSysFloatRand(0.5f, 1.5f) * ThetaSpeed;
		if (PSysManager::PSysFloatRand(1.0f) < 0.5f)
		{
			atomData->ThetaSpeed *= -1.0f;
		}
		atomData->PhiSpeed = PSysManager::PSysFloatRand(0.5f, 1.5f) * PhiSpeed;
	}

	unsigned long closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (spellType == CREATURE_RECEIVE_SPELL_INVISIBLE && !manager->IsInState(closeDown) &&
	    creature3d->DynamicShadow != NULL)
	{
		collection->Alpha =
			(uint8_t)((1.0f - creature->ReceiveSpell->data[CREATURE_RECEIVE_SPELL_INVISIBLE].GetTimeRatio()) *
		              LH3D_COLOR_OPAQUE);
	}

	closeDown = PSYS_MANAGER_STATE_CLOSE_DOWN;
	if (!manager->IsInState(closeDown) && manager->IsCreatureCasting())
	{
		LHPoint startDirection(data->Start.x - data->End.x, 0.0f, data->Start.z - data->End.z);
		LHPoint creatureDirection(creature3d->position.x - gesturePos.x, 0.0f, creature3d->position.z - gesturePos.z);
		float   inverseLength =
			InverseSquareRoot(startDirection.x * startDirection.x + startDirection.z * startDirection.z);
		startDirection.x *= inverseLength;
		startDirection.z *= inverseLength;
		inverseLength =
			InverseSquareRoot(creatureDirection.x * creatureDirection.x + creatureDirection.z * creatureDirection.z);
		creatureDirection.x *= inverseLength;
		creatureDirection.z *= inverseLength;
		float dot = creatureDirection * startDirection;
		if (cos(spell->GetMaxDirnChangeWhenCtrCasting()) > dot)
		{
			spell->CloseDown();
		}
	}

	LH3DIsland::GetAltitude((const LH3DMapCoords&)creature->coords);
	creature->Get2DRadius();
	creature->GetHeight();

	LHMatrix* bones = creature3d->GetSafeBuffer();
	LHPoint   minPos;
	LHPoint   maxPos;
	for (int i = 0; i < creature3d->NumBoneMatrices; i++)
	{
		LHPoint bonePos = bones[i].GetPos();
		if (i == 0)
		{
			minPos = bonePos;
			maxPos = bonePos;
		}
		else
		{
			if (bonePos.x < minPos.x)
			{
				minPos.x = bonePos.x;
			}
			if (bonePos.y < minPos.y)
			{
				minPos.y = bonePos.y;
			}
			if (bonePos.z < minPos.z)
			{
				minPos.z = bonePos.z;
			}
			if (bonePos.x > maxPos.x)
			{
				maxPos.x = bonePos.x;
			}
			if (bonePos.y > maxPos.y)
			{
				maxPos.y = bonePos.y;
			}
			if (bonePos.z > maxPos.z)
			{
				maxPos.z = bonePos.z;
			}
		}
	}

	LHPoint centre((maxPos.x + minPos.x) * 0.5f, (maxPos.y + minPos.y) * 0.5f, (maxPos.z + minPos.z) * 0.5f);
	centre.y = minPos.y;
	float sizeX = maxPos.x - minPos.x;
	float height = maxPos.y - minPos.y;
	float sizeZ = maxPos.z - minPos.z;
	float radius = (float)sqrt(sizeZ * sizeZ + sizeX * sizeX) * 0.5f;

	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		float     atomAge = atom->GetAtomAge();
		AtomData* atomData;
		atom->GetModifierData(this, atomData);

		atomData->Theta = (float)fmod(PSysManager::TimeStep * atomData->ThetaSpeed + atomData->Theta, TWO_PI);
		atomData->Phi = (float)fmod(PSysManager::TimeStep * atomData->PhiSpeed + atomData->Phi, TWO_PI);
		float heightFraction = ((float)cos(atomData->Phi) + 1.0f) * 0.5f;
		float taper;
		if (heightFraction < GENERIC_SPELL_HEIGHT_TAPER_START)
		{
			taper = 1.0f;
		}
		else
		{
			float edge = (heightFraction - GENERIC_SPELL_HEIGHT_TAPER_START) * GENERIC_SPELL_HEIGHT_TAPER_RECIPROCAL;
			taper = 1.0f - edge * edge * TaperFrac;
		}

		LHPoint orbit(centre);
		LHPoint offset((float)cos(atomData->Theta) * taper * radius * GENERIC_SPELL_ORBIT_SCALE,
		               heightFraction * height * GENERIC_SPELL_ORBIT_SCALE,
		               (float)sin(atomData->Theta) * taper * radius * GENERIC_SPELL_ORBIT_SCALE);
		orbit += offset;

		float   phase = atomAge * OscillationAgeScale;
		LHPoint wobble(
			(float)sin(phase * GENERIC_SPELL_WOBBLE_X_RATE) + (float)sin(phase),
			(float)sin(phase * GENERIC_SPELL_WOBBLE_Y_RATE) + (float)sin(phase * GENERIC_SPELL_WOBBLE_Y_SLOW_RATE),
			(float)sin(phase * GENERIC_SPELL_WOBBLE_Z_RATE) + (float)sin(phase * GENERIC_SPELL_WOBBLE_Z_FAST_RATE));
		wobble *= OscillationAmplitude;
		orbit += wobble * radius;

		float blend = atom->GetAtomAge() / PositionBlendDuration;
		if (blend <= 0.0f)
		{
			blend = 0.0f;
		}
		else if (blend >= 1.0f)
		{
			blend = 1.0f;
		}
		atom->LocalPos =
			gesturePos + LHPoint(orbit.x - gesturePos.x, orbit.y - gesturePos.y, orbit.z - gesturePos.z) * blend;
		atom->BaseScale = atomData->BaseScale * creature3d->Size1;

		float fade = atom->GetAtomAge() / GenericSpellFadeInTime;
		if (fade <= 0.0f)
		{
			fade = 0.0f;
		}
		else if (fade >= 1.0f)
		{
			fade = 1.0f;
		}
		atom->SetAlpha((uint8_t)(fade * GENERIC_SPELL_ALPHA_RANGE + GENERIC_SPELL_MIN_ALPHA));
	}
	return true;
}
