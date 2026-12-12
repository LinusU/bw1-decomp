// Native implementation of the flock construction that upstream has not decompiled yet.
#include <Black/Flock.h>

#include <Black/Game.h>
#include <Black/Animal.h>
#include <Black/Living.h>

#define FLOCK_FIRST_RANK 5

// BW1W120 005302e0 BW1M119 010e9370
void Flock::SetToZero()
{
	TurnsSinceLeaderReturned = 0;
	FlyingHeight = 0.0f;
	FormationState = ANIMAL_STATE_DECIDE_WHAT_TO_DO;
	Formation = 0;
	FollowShepherd = false;
	FeedingDisabled = false;
}

// BW1W120 0052fc20 BW1M119 010ea580
void Flock::SetDomainCentrePos(const MapCoords& pos)
{
	Living* leader = Members.GetLast();
	if (leader != NULL)
	{
		leader->goal = pos;
	}
	Pos = pos;
}

// BW1W120 0052f780 BW1M119 010eb000
Flock::Flock(const MapCoords& coords, const GFlockInfo* info, GPlayer* player, uint32_t magic)
	: Container(coords, (const GContainerInfo*)info, player), Shepherd(NULL), SavedThing(NULL)
{
	GGame::g_game->GameLists.flocks.Add(this);
	ID = magic;
	SetToZero();
	SetDomainCentrePos(coords);
	SavedDomainCentre = coords;
	DomainRadius = FLOCK_DEFAULT_DOMAIN_RADIUS;
	FlockDistance = FLOCK_DEFAULT_DISTANCE;
	citadel_heart.Clear();
	LandingPos = coords;
}

// BW1W120 0052fa50 BW1M119 010ea8a0
bool32_t Flock::AddLivingToFlock(Living* living)
{
	Flock* previous_flock = living->flock.Get();
	if (previous_flock != NULL && previous_flock != this && previous_flock->Shepherd == living)
	{
		previous_flock->Shepherd = NULL;
	}
	living->RemoveFromFlock();
	if (Members.IsThisInList(living))
	{
		return false;
	}
	Members.Add(living);
	living->SetFlock(this);
	return true;
}

// BW1W120 0052fb50 BW1M119 010ea6c0
void Flock::RemoveLivingFromFlock(Living* living, bool32_t delete_if_empty)
{
	SLLNode<Living>* node = Members.First;
	while (node != NULL && node->Data != living)
	{
		node = node->Next;
	}
	if (node != NULL)
	{
		if (node == Members.First)
		{
			Members.First = node->Next;
			if (Members.First != NULL)
			{
				Members.First->Prev = NULL;
			}
			else
			{
				Members.Last = NULL;
			}
			Members.Current = Members.First;
		}
		else if (node == Members.Last)
		{
			Members.Last = node->Prev;
			Members.Last->Next = NULL;
			Members.Current = Members.Last;
		}
		else
		{
			node->Prev->Next = node->Next;
			node->Next->Prev = node->Prev;
			Members.Current = node->Prev;
		}
		delete node;
		Members.Size--;
	}
	living->flock.Clear();
	if (node != NULL && Members.Size == 0 && delete_if_empty)
	{
		ToBeDeleted(false);
	}
}

// BW1W120 00530570 BW1M119 0106ac10
MapCoords* Flock::GetFlockPos()
{
	Living* first = Members.GetFirst();
	if (first != NULL)
	{
		return &first->Pos;
	}
	return &Pos;
}

// BW1W120 005304a0 BW1M119 010e8ea0
Animal* Flock::FindAnimal(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t),
                          SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward())
	{
		Living* member = Members.GetCurrent();
		if (member->IsAnimal() && callback(member, type, subtype))
		{
			return (Animal*)member;
		}
	}
	return NULL;
}

// BW1W120 00530510 BW1M119 010e8d70
Living* Flock::FindLiving(int(__cdecl* callback)(GameThingWithPos*, SCRIPT_OBJECT_TYPE, uint32_t),
                          SCRIPT_OBJECT_TYPE type, uint32_t subtype)
{
	for (Members.Current = Members.First; Members.GetCurrent() != NULL; Members.MoveForward())
	{
		Living* member = Members.GetCurrent();
		if (callback(member, type, subtype))
		{
			return member;
		}
	}
	return NULL;
}

// BW1W120 0052fc70 BW1M119 010ea2e0
bool32_t Flock::ForceLeaderInFlock(Living* living)
{
	Living* leader = Members.Last != NULL ? Members.Last->Data : NULL;
	if (leader == living)
	{
		return true;
	}
	living->FlockRank = leader != NULL ? leader->FlockRank + 1 : FLOCK_FIRST_RANK;
	SLLNode<Living>* node = Members.First;
	while (node != NULL && node->Data != living)
	{
		node = node->Next;
	}
	if (node == NULL)
	{
		AddLivingToFlock(living);
		return true;
	}
	if (node == Members.First && node == Members.Last)
	{
		Members.First = NULL;
		Members.Last = NULL;
		Members.Current = NULL;
	}
	else if (node == Members.First)
	{
		Members.First = node->Next;
		Members.First->Prev = NULL;
		Members.Current = Members.First;
	}
	else if (node == Members.Last)
	{
		Members.Last = node->Prev;
		Members.Last->Next = NULL;
		Members.Current = Members.Last;
	}
	else
	{
		node->Prev->Next = node->Next;
		node->Next->Prev = node->Prev;
		Members.Current = node->Prev;
	}
	delete node;
	Members.Size--;
	Members.Add(living);
	return true;
}
