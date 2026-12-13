// Native, non-matching implementations of the MagicFireBall functions that upstream has not decompiled yet.
#include <Black/MagicFireBall.h>

#include <Black/Game.h>
#include <Black/PSysAtomCore.h>
#include <Black/PSysRules.h>

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

// Only the empty case is native so far; making fire balls known to the hand's collision traps.
// BW1W120 00682950 BW1M119 01017bf0
void MagicFireBall::DrawCollisions()
{
	if (GGame::g_game->GameLists.MagicFireBalls.head != NULL)
	{
		bw1_trap_missing_function("MagicFireBall::DrawCollisions drawing of fire ball collisions [BW1W120 00682950]");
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
