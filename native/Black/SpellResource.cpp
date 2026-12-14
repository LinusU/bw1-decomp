// Native, non-matching implementations of the SpellResource functions that upstream has not decompiled yet.
#include <Black/SpellResource.h>

#include <Black/GameOSFile.h>
#include <Black/MagicResourceInfo.h>
#include <Black/MapCoords.h>
#include <Black/Player.h>
#include <Black/Pot.h>
#include <Black/SpellEventInfo.h>

#define SPELL_RESOURCE_MAP_UNITS_PER_METRE 6553.6f

static GMagicResourceInfo* GetResourceInfo(const Spell* spell)
{
	return static_cast<GMagicResourceInfo*>(spell->GetMagicInfo());
}

// The resource lands for the casting player's leader, when there is a player.
static uint32_t AddResourceForSpell(const MapCoords& pos, Spell* spell, RESOURCE_TYPE type, uint32_t amount,
                                    bool speed_up)
{
	if (spell == NULL)
	{
		return 0;
	}
	GInterfaceStatus* status = NULL;
	if (spell->GetPlayer() != NULL)
	{
		status = spell->GetPlayer()->GetLeaderInterfaceStatus();
	}
	return Pot::AddResourceToPos(pos, status, type, amount, false, speed_up);
}

// BW1W120 00724c80 BW1M119 015274a0
void SpellResource::SetToZero()
{
	FirstEventDone = false;
}

// BW1W120 00724c90 BW1M119 015273d0
bool SpellResource::HasEnoughChantsAndLifeForRecast()
{
	GMagicResourceInfo* info = GetResourceInfo(this);
	return (float)(int32_t)(info->ChantsPerUnit * info->FirstEventAmount) <= Life;
}

// BW1W120 00724d80 BW1M119 01527130
bool32_t SpellResource::SpellEvent(const SpellEventInfo& info)
{
	bool32_t result = Spell::SpellEvent(info);
	if (info.Type == SPELL_EVENT_TYPE_START || ClosedDown)
	{
		return result;
	}
	GMagicResourceInfo* magicInfo = GetResourceInfo(this);
	MapCoords           pos;
	pos.x = (int32_t)(info.Pos.x * SPELL_RESOURCE_MAP_UNITS_PER_METRE);
	pos.z = (int32_t)(info.Pos.z * SPELL_RESOURCE_MAP_UNITS_PER_METRE);
	pos.altitude = 0.0f;
	uint32_t amount = FirstEventDone ? magicInfo->EventAmount : magicInfo->FirstEventAmount;
	PayFor((float)(magicInfo->ChantsPerUnit * amount), false);
	FirstEventDone = true;
	if (pos.InBounds() && pos.IsDryLand() && GetSpellStrength() > 0.0f)
	{
		uint32_t scaledAmount = (int32_t)(GetTribalPower() * (float)amount);
		if (magicInfo->ResourceType == RESOURCE_TYPE_FOOD)
		{
			AddResourceForSpell(pos, this, RESOURCE_TYPE_FOOD, scaledAmount, magicInfo->SpeedUp == true);
		}
		else
		{
			AddResourceForSpell(pos, this, RESOURCE_TYPE_WOOD, scaledAmount, false);
		}
	}
	return result;
}

// BW1W120 007252f0 BW1M119 015269a0
bool32_t SpellResource::Load(GameOSFile& file)
{
	if (!Spell::Load(file))
	{
		return false;
	}
	file.ReadIt(FirstEventDone);
	return true;
}

// BW1W120 00725350 BW1M119 015268c0
bool32_t SpellResource::Save(GameOSFile& file)
{
	if (!Spell::Save(file))
	{
		return false;
	}
	file.WriteIt(FirstEventDone);
	return true;
}
