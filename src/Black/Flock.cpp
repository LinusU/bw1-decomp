#include "GameTimeConstants.h"
#include "Flock.h"
#include <Black/GameOSFile.h>
#include <Black/Game.h>
#include <Black/Animal.h>
#include <Black/CitadelHeart.h>
#include <Black/ContainerInfo.h>

#define FLOCK_FIRST_RANK                5
#define FLOCK_SEPARATED_ALLOCATION_LINE 201
// Three words that Flock::Save writes ahead of its pointers and that nothing reads.
#define FLOCK_SAVED_UNUSED_WORD_ZERO 0
#define FLOCK_SAVED_UNUSED_WORD_NONE (-1)

static void RemoveMemberNode(SLL<Living, &Living::FlockOrder>& members, SLLNode<Living>* node)
{
	if (node == members.First)
	{
		members.First = node->Next;
		if (members.First != NULL)
		{
			members.First->Prev = NULL;
		}
		else
		{
			members.Last = NULL;
		}
		members.Current = members.First;
	}
	else if (node == members.Last)
	{
		members.Last = node->Prev;
		members.Last->Next = NULL;
		members.Current = members.Last;
	}
	else
	{
		node->Prev->Next = node->Next;
		node->Next->Prev = node->Prev;
		members.Current = node->Prev;
	}
	delete node;
	members.Size--;
}

uint32_t Flock::GetSaveType()
{
	return GAME_THING_TYPE_FLOCK;
}

char* Flock::GetDebugText()
{
	return "Flock:";
}

Town* Flock::GetTown()
{
	return town.Get();
}

void Flock::ToBeDeleted(bool32_t delete_now)
{
	DeleteDependancys();
	GameThingWithPos::ToBeDeleted(delete_now);
}

SCRIPT_OBJECT_TYPE Flock::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_FLOCK;
}

uint32_t Flock::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FLOCK;
}

uint32_t Flock::GetCreatureBeliefListType()
{
	return 0;
}

bool32_t Flock::IsSuitableForCreatureActivity()
{
	return true;
}

bool32_t Flock::IsActivityObjectWhichAngerAppliesTo(Creature* creature)
{
	return true;
}

bool32_t Flock::IsActivityObjectWhichCompassionAppliesTo(Creature* creature)
{
	return false;
}

bool32_t Flock::IsActivityObjectWhichPlayfulnessAppliesTo(Creature* creature)
{
	return true;
}

bool32_t Flock::IsFlock() const
{
	return true;
}

bool32_t Flock::IsScriptContainer() const
{
	return true;
}

const char* Flock::GetText()
{
	return "Flock";
}

void Flock::ResetForIteration()
{
	Members.Current = Members.First;
}

Living* Flock::IterateToNext()
{
	Living* living = Members.Current != NULL ? Members.Current->Data : NULL;
	Members.MoveForward();
	return living;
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

// BW1W120 0052f920 BW1M119 010e7890
Flock::~Flock() {}

// BW1W120 0052f950 BW1M119 010ead80
Flock::Flock(Living* leader)
	: Container(leader->Pos, &GContainerInfo::Definitions[CONTAINER_INFO_FLOCK], GGame::g_game->GetNeutralPlayer()),
	  Shepherd(NULL), SavedThing(NULL)
{
	GGame::g_game->GameLists.flocks.Add(this);
	SetToZero();
	SetDomainCentrePos(leader->Pos);
	SavedDomainCentre = leader->Pos;
	DomainRadius = FLOCK_DEFAULT_DOMAIN_RADIUS;
	FlockDistance = FLOCK_DEFAULT_DISTANCE;
	AddLivingToFlock(leader);
	citadel_heart.Clear();
	LandingPos = leader->Pos;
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

// BW1W120 0052fe10 BW1M119 010ea170
Flock* Flock::SeperateLivingIntoNewFlock(Living* living, bool32_t delete_if_empty)
{
	RemoveLivingFromFlock(living, delete_if_empty);
	Flock* flock = NEW(FLOCK_SEPARATED_ALLOCATION_LINE) Flock(living);
	flock->DomainRadius = DomainRadius;
	flock->FlockDistance = FlockDistance;
	return flock;
}

// BW1W120 0052fe60 BW1M119 010e9c60
void Flock::DeleteDependancys()
{
	if (GetTown() != NULL)
	{
		GetTown()->FlockList.Remove(this, false);
	}
	if (Shepherd != NULL)
	{
		Shepherd->SetFlock(NULL);
	}
	GGame::g_game->GameLists.flocks.Remove(this, false);
	while (Members.First != NULL)
	{
		SLLNode<Living>* node = Members.First;
		Living*          member = node->Data;
		if (member != NULL && member->flock.Get() == this)
		{
			member->SetFlock(NULL);
		}
		else
		{
			RemoveMemberNode(Members, node);
		}
	}
	Shepherd = NULL;
	town = NULL;
	if (citadel_heart.Get() != NULL)
	{
		citadel_heart->AlignmentFlock = NULL;
		citadel_heart = NULL;
	}
}

// BW1W120 00530140 BW1M119 010e9710
void Flock::DeleteAllLivingInFlock()
{
	Members.Current = Members.First;
	while (Members.Current != NULL && Members.Current->Data != NULL)
	{
		Members.Current->Data->ToBeDeleted(false);
	}
}

// BW1W120 00530210 BW1M119 010e94a0
void Flock::MergeWithOtherFlock(Flock* flock)
{
	flock->Members.Current = flock->Members.First;
	while (flock->Members.GetCurrent() != NULL)
	{
		MaxMembers += flock->MaxMembers;
		Animal* animal = dynamic_cast<Animal*>(Members.GetCurrent());
		if (animal != NULL && MaxMembers > animal->GetInfo()->MaxFlockSize)
		{
			MaxMembers = animal->GetInfo()->MaxFlockSize;
		}
		AddLivingToFlock(flock->Members.GetCurrent());
	}
}

// BW1W120 005302a0 BW1M119 010e93d0
Flock* Flock::MergeSmallerFlockIntoLarger(Flock* first, Flock* second)
{
	if (first->Members.GetSize() >= second->Members.GetSize() &&
	    (second->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) == 0)
	{
		first->MergeWithOtherFlock(second);
		return first;
	}
	second->MergeWithOtherFlock(first);
	return second;
}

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

// BW1W120 00530570 BW1M119 0106ac10
MapCoords* Flock::GetFlockPos()
{
	Living* leader = Members.GetLast();
	if (leader != NULL)
	{
		return &leader->Pos;
	}
	return &Pos;
}

// BW1W120 005305a0 BW1M119 010e8590
bool32_t Flock::Save(GameOSFile& file)
{
	if (!Container::Save(file))
	{
		return false;
	}
	int unusedWord = FLOCK_SAVED_UNUSED_WORD_ZERO;
	file.WriteIt(unusedWord);
	unusedWord = FLOCK_SAVED_UNUSED_WORD_NONE;
	file.WriteIt(unusedWord);
	file.WriteIt(unusedWord);
	file.WritePtr((GameThing*)Shepherd);
	file.WritePtr((GameThing*)town.Get());
	file.WritePtr((GameThing*)citadel_heart.Get());
	uint32_t count = Members.Size;
	file.WriteIt(count);
	for (SLLNode<Living>* node = Members.First; node != NULL; node = node->Next)
	{
		file.WritePtr((GameThing*)node->Data);
	}
	file.WriteIt(MaxMembers);
	file.WriteIt(TurnsSinceLeaderReturned);
	file.WriteIt(DomainRadius);
	file.WriteIt(FlockDistance);
	file.WriteIt(FlyingHeight);
	file.WriteIt(FollowShepherd);
	file.WriteIt(FeedingDisabled);
	file.WriteIt(SavedDomainCentre);
	file.WriteIt(LandingPos);
	file.WriteIt(FormationState);
	file.WriteIt(DestinationState);
	file.WriteIt(Formation);
	file.WritePtr(SavedThing);
	file.WriteIt(ID);
	return true;
}

// BW1W120 00530930 BW1M119 010e7cf0
bool32_t Flock::Load(GameOSFile& file)
{
	if (!Container::Load(file))
	{
		return false;
	}
	int unusedWord;
	file.ReadIt(unusedWord);
	file.ReadIt(unusedWord);
	file.ReadIt(unusedWord);
	file.ReadPtr((GameThing**)&Shepherd);
	file.ReadPtr((GameThing**)&town);
	file.ReadPtr((GameThing**)&citadel_heart);
	uint32_t count;
	file.ReadIt(count);
	for (uint32_t i = 0; i < count; i++)
	{
		Living* member;
		file.ReadPtr((GameThing**)&member);
		if (member != NULL)
		{
			Members.Add(member);
		}
	}
	file.ReadIt(MaxMembers);
	file.ReadIt(TurnsSinceLeaderReturned);
	file.ReadIt(DomainRadius);
	file.ReadIt(FlockDistance);
	file.ReadIt(FlyingHeight);
	file.ReadIt(FollowShepherd);
	file.ReadIt(FeedingDisabled);
	file.ReadIt(SavedDomainCentre);
	file.ReadIt(LandingPos);
	file.ReadIt(FormationState);
	file.ReadIt(DestinationState);
	file.ReadIt(Formation);
	file.ReadPtr(&SavedThing);
	file.ReadIt(ID);
	return true;
}
