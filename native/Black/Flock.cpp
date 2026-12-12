// Native implementation of the flock construction that upstream has not decompiled yet.
#include <Black/Flock.h>

#include <Black/Game.h>
#include <Black/Living.h>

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

