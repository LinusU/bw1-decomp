#include "GameTimeConstants.h"
#include "SpellFlock.h"
#include "SpellFlockGround.h"
#include "GameOSFile.h" /* For class GameOSFile */

void SpellFlock::CloseDown()
{
	SpellWithObjects::CloseDown();
}

bool32_t SpellFlock::Load(GameOSFile& file)
{
	if (SpellWithObjects::Load(file))
	{
		file.ReadPtr((GameThing**)&flock);
		file.ReadIt(NumberCreated);
		file.ReadIt(CreateProgress);
		file.ReadIt(PreviousSpawnPos);
		file.ReadIt(field_0x10c);
		return true;
	}
	return false;
}

bool32_t SpellFlockGround::Load(GameOSFile& file)
{
	return SpellFlock::Load(file) != false;
}

bool32_t SpellFlockGround::Save(GameOSFile& file)
{
	return SpellFlock::Save(file) != false;
}
