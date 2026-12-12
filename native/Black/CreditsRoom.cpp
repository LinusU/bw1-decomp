#include <Black/CreditsRoom.h>

#define CREDITS_ROOM_MAX_DID_YOU_KNOW 0x30

uint32_t CreditsRoom::DidYouKnowCount[DYK_LAST];

static uint32_t DidYouKnow[DYK_LAST][CREDITS_ROOM_MAX_DID_YOU_KNOW];

bool32_t CreditsRoom::HasDidYouKnowBeenSeen(unsigned long script_id, DYK_CATEGORY category)
{
	if (category > DYK_MISC)
	{
		return false;
	}
	uint32_t count = DidYouKnowCount[category];
	if (count >= CREDITS_ROOM_MAX_DID_YOU_KNOW)
	{
		return false;
	}
	for (uint32_t i = 0; i < count; i++)
	{
		if (DidYouKnow[category][i] == script_id)
		{
			return true;
		}
	}
	return false;
}

void CreditsRoom::AddDidYouKnow(unsigned long script_id, DYK_CATEGORY category)
{
	if (category > DYK_MISC)
	{
		return;
	}
	uint32_t count = DidYouKnowCount[category];
	if (count >= CREDITS_ROOM_MAX_DID_YOU_KNOW)
	{
		return;
	}
	for (uint32_t i = 0; i < count; i++)
	{
		if (DidYouKnow[category][i] == script_id)
		{
			return;
		}
	}
	DidYouKnow[category][count] = script_id;
	DidYouKnowCount[category] = count + 1;
}
