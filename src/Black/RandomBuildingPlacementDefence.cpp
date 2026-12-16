#include <Lionhead/LHLib/ver5.0/LHLinkedList.h> /* For class LHLinkedList */

#include "GameTimeConstants.h" /* For SecondsPerYear */

struct DefencePlacement;

struct DefenceSelection
{
	int index;
	DefenceSelection() : index(-1) {}
};

static DefenceSelection                s_Selection;
static LHLinkedList<DefencePlacement*> s_Placements;
