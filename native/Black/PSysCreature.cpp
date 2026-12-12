// Native implementations of the particle rules that upstream has not decompiled yet.
#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/Creature.h>
#include <Black/Creature3D.h>
#include <Black/Game.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysManager.h>
#include <Black/PSysModifiers.h>
#include <Black/PSysPCreator.h>
#include <Black/PSysRules.h>
#include <Black/ParticleCreator.h>
#include <chlasm/SoundAction.h>

#define FREEZE_SPREAD_FRACTION 0.3f

// BW1W120 00677e70 BW1M119 013f4d50
UR_CreatureSpell::UR_CreatureSpell(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	SoundCreatureSpell.Action = SOUND_SPELL_CREATURE_WHISPS;
	SoundCreatureSpell.Looping = 1;
	SoundCreatureSpell.SoftRelease = 1;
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

	float& emitTime = reinterpret_cast<float&>(data->EmitTime);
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

	float& emitTime = reinterpret_cast<float&>(data->EmitTime);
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
