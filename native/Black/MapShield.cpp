// Native, non-matching implementations of the MapShield functions that upstream has not decompiled yet.
#include <Black/MapShield.h>

#include <Black/GameOSFile.h>

// BW1W120 0072c350 BW1M119 015399e0
bool32_t MapShield::Load(GameOSFile& file)
{
	if (!SingleMapFixed::Load(file))
	{
		return false;
	}
	file.ReadPtr((GameThing**)&spell);
	file.ReadInfo((const GBaseInfo**)&SpellInfo);
	return true;
}

// BW1W120 0072c390 BW1M119 01539940
bool32_t MapShield::Save(GameOSFile& file)
{
	if (!SingleMapFixed::Save(file))
	{
		return false;
	}
	file.WritePtr((GameThing*)spell);
	file.WriteInfo((const GBaseInfo*)SpellInfo);
	return true;
}
