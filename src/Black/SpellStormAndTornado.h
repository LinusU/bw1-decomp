#ifndef BW1_DECOMP_SPELL_STORM_AND_TORNADO_INCLUDED_H
#define BW1_DECOMP_SPELL_STORM_AND_TORNADO_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LHLib/ver5.0/LHListHead.h> /* For LHListHead */
#include <Lionhead/LHLib/ver5.0/LHListNode.h> /* For LHListNode */

#include "Spell.h" /* For struct Spell */

// Forward Declares

class Base;
class GameThing;
class Reaction;
struct MapCoords;

class SpellStormAndTornado : public Spell
{
public:
	// BW1W120 0072dcc0 BW1M119 01536ae0
	static void CreatePuttingOutFireReactionAtPosIfNecessary(MapCoords& pos);

	// All the storms that are alive.
	// BW1W120 00da07f8
	static LHListHead<SpellStormAndTornado> Storms;

	GameThing*                       Effect;                 /* 0xec */
	Reaction*                        PuttingOutFireReaction; /* 0xf0 */
	LHListNode<SpellStormAndTornado> next;                   /* 0xf4 */

	// Override methods

	// BW1W120 0072d990 BW1M119 01536890
	virtual ~SpellStormAndTornado();
	// BW1W120 0072da20 BW1M119 01537090
	virtual void ToBeDeleted(int param_1);
	// BW1W120 0072d960 BW1M119 015369e0
	virtual float GetRadius();
	// BW1W120 0072d950 BW1M119 01536980
	virtual float Get2DRadius();
	// BW1W120 0072d980 BW1M119 01536a90
	virtual char* GetDebugText();
	// BW1W120 0072d970 BW1M119 01536a50
	virtual uint32_t GetSaveType();

	// BW1W120 0072d900 BW1M119 01537510
	SpellStormAndTornado();
	// BW1W120 0072d9c0 BW1M119 01537210
	SpellStormAndTornado(MAGIC_TYPE type, GameThing* creator);
};

#endif /* BW1_DECOMP_SPELL_STORM_AND_TORNADO_INCLUDED_H */
