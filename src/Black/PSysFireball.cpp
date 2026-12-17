#include "ParticleConstants.h"
#include "HalfLifeConstants.h"
#include "MagicFireBall.h"
#include "MagicFireBallInfo.h"
#include "Game.h"
#include "PSysAtomCore.h"
#include "PSysRules.h"

GMagicFireBallInfo GMagicFireBallInfo::Infos[MAGIC_FIREBALL_TYPE_LAST];

uint32_t MagicFireBall::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_FIREBALL;
}

void MagicFireBall::InsertMapObject() {}

void MagicFireBall::Draw() {}

GBaseInfo* GMagicFireBallInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = MAGIC_FIREBALL_TYPE_LAST;
	return Infos;
}

bool32_t MagicFireBall::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeSetOnFire(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeThrownByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeStonedAndEatenByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeFoughtByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanActAsAContainer(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBecomeAPhysicsObject()
{
	return false;
}

char* MagicFireBall::GetDebugText()
{
	return "FireBall:";
}

uint32_t MagicFireBall::SaveObject(LHOSFile&, const MapCoords*)
{
	return 0;
}

MagicFireBall::~MagicFireBall() {}

// BW1W120 00682910 BW1M119 014066a0
GMagicFireBallInfo::~GMagicFireBallInfo() {}

// BW1W120 00682950 BW1M119 01017bf0
void MagicFireBall::DrawCollisions()
{
	for (MagicFireBall* fire_ball = GGame::g_game->GameLists.MagicFireBalls.head; fire_ball != NULL;
	     fire_ball = fire_ball->next.Get())
	{
		fire_ball->DrawCollision();
	}
}

// BW1W120 00682c30 BW1M119 01406ff0
void MagicFireBall::ToBeDeleted(int delete_now)
{
	if (Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	if (Atom != NULL)
	{
		const AttatchFireBallToAtom* attach_rule;
		Atom->Collection->FindModifier(attach_rule);
		if (attach_rule != NULL)
		{
			for (GJDoubleLinkList<BaseAtomModifierData>::Iterator it(Atom->ModifierData); !it.IsFinished(); it++)
			{
				if (it->Modifier == attach_rule)
				{
					static_cast<AttatchFireBallToAtom::AtomData*>(it.GetRef())->FireBall = NULL;
					break;
				}
			}
		}
		Atom->Collection->DeleteFromAtomList(Atom);
	}
	GGame::g_game->GameLists.MagicFireBalls.Remove(this);
	Object::ToBeDeleted(delete_now);
}
