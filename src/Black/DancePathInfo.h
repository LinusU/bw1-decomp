#ifndef BW1_DECOMP_DANCE_PATH_INFO_INCLUDED_H
#define BW1_DECOMP_DANCE_PATH_INFO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <list>     /* For std::list */

#include "Base.h" /* For class Base */

#include "GameThing.h" /* For struct GameThing */

class DancePath : public Base
{
public:
	virtual ~DancePath();
};

class DancePathInfo : public GameThing
{
public:
	std::list<DancePath*> Paths;
};

static_assert(sizeof(DancePathInfo) == 0x20, "Data type is of wrong size");

#endif /* BW1_DECOMP_DANCE_PATH_INFO_INCLUDED_H */
