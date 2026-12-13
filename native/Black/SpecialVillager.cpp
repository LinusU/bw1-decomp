// Native, non-matching implementations of the special villager start-up code that upstream has not
// decompiled yet. The original adds the names of the player's mail contacts to the table of special
// villagers (LHMail is Windows MAPI); the native game has no mail client, so only the built-in ones remain.
#include <Black/SpecialVillager.h>

#include <Black/Rand.h>
#include <Black/VillagerInfo.h>

#include <Black/Bubble.h>
#include <Black/Living.h>
#include <Black/Player.h>
#include <Black/Town.h>
#include <Black/villagernames.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHLib/ver5.0/LHString.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <string.h>
#include <wchar.h>
#include <Black/SpecialVillagerInfo.h>

#define SPECIAL_VILLAGER_INFO_CAPACITY 0x94

static uint32_t SpecialVillagerInfoCount = 0;

static uint32_t GetSpecialVillagerInfoCount()
{
	return GGame::g_game->IsMultiplayerGame() ? SPECIAL_VILLAGER_INFO_LAST : SpecialVillagerInfoCount;
}

// BW1W120 0071f4b0 BW1M119 0114f0c0
GSpecialVillagerInfo* GSpecialVillagerInfo::GetRandomName(int sex, int job, int param_3)
{
	uint32_t count = GetSpecialVillagerInfoCount();
	if (count == 0)
	{
		return NULL;
	}
	uint32_t index = GAME_RAND(249, count);
	for (uint32_t tried = 0; tried < count; tried++)
	{
		GSpecialVillagerInfo* candidate = &InfoList[index];
		bool                  sex_matches = sex == -1 || sex == (int)candidate->field_0x44;
		bool                  job_matches = job == 0 || job == (int)candidate->field_0x48 || candidate->field_0x48 == 0;
		if (sex_matches && job_matches && candidate->field_0x5c == 0 && candidate->name[0] != '\0')
		{
			return candidate;
		}
		index = (index + 1) % count;
	}
	return NULL;
}

// BW1W120 0071f0e0 BW1M119 inlined
SpecialVillager::SpecialVillager(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                 bool32_t skeleton, GSpecialVillagerInfo* info)
	: Villager(coords, villager_info, age, skeleton)
{
	InfoIndex = (uint32_t)(info - GSpecialVillagerInfo::InfoList);
	GetSpecialInfo()->field_0x5c++;
	if (age != 1)
	{
		age = GetSpecialInfo()->field_0x40;
	}
	SetAge(age);
}

// BW1W120 0071f170 BW1M119 0114f530
SpecialVillager::~SpecialVillager()
{
	GSpecialVillagerInfo* info = GetSpecialInfo();
	if (info != NULL)
	{
		info->field_0x5c--;
	}
}

// BW1W120 0071f1a0 BW1M119 0114f3c0
SpecialVillager* SpecialVillager::Create(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                         bool32_t skeleton, GSpecialVillagerInfo* info)
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return NULL;
	}
	if (info == NULL)
	{
		info = GSpecialVillagerInfo::GetRandomName(villager_info->sex, 0, 1);
		if (info == NULL)
		{
			return NULL;
		}
	}
	SpecialVillager* villager = NEW(137) SpecialVillager(coords, villager_info, age, skeleton, info);
	if (villager != NULL)
	{
		villager->CallVirtualFunctionsForCreation(coords);
		info->field_0x5c++;
	}
	return villager;
}

// BW1W120 0071f8f0 BW1M119 0114e8e0
void SpecialVillager::InitOnStartup()
{
	SpecialVillagerInfoCount = SPECIAL_VILLAGER_INFO_LAST;
	GSpecialVillagerInfo::InfoList = NEW(388) GSpecialVillagerInfo[SPECIAL_VILLAGER_INFO_CAPACITY];
	for (uint32_t i = 0; i < SPECIAL_VILLAGER_INFO_LAST; i++)
		GSpecialVillagerInfo::InfoList[i] = GSpecialVillagerInfo::Infos[i];
}

// BW1W120 0071f930 BW1M119 0114e750
void GSpecialVillagerInfo::OnClearMap()
{
	for (uint32_t i = 0; i < GetSpecialVillagerInfoCount(); i++)
		InfoList[i].field_0x5c = 0;
}

// BW1W120 00d9b154
GSpecialVillagerInfo* GSpecialVillagerInfo::InfoList;

#define SPECIAL_VILLAGER_SPEECH_LENGTH        0x400
#define SPECIAL_VILLAGER_SPEECH_BUBBLE_WIDTH  250.0f
#define SPECIAL_VILLAGER_SPEECH_BUBBLE_HEIGHT 175.0f
#define SPECIAL_VILLAGER_SPEECH_TEXT_SIZE     19.0f
#define SPECIAL_VILLAGER_SPEECH_SCROLL_POS    1000.0f
#define SPECIAL_VILLAGER_SPEECH_DISPLAY_TIME  6.0f
#define SPECIAL_VILLAGER_SPEECH_ABOVE_HEAD    1.5f
#define SPECIAL_VILLAGER_SPEECH_COLOUR        0xffffffff

namespace
{
// BW1W120 00d9c368
Bubble* SpeechBubble;
// BW1W120 00d9c36c
SpecialVillager* Speaker;
// BW1W120 00d9a954
wchar_t SpeechText[SPECIAL_VILLAGER_SPEECH_LENGTH];

// BW1W120 0071eee0 BW1M119 inlined
bool32_t SpeechBubbleCallback(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font)
{
	*(uint32_t*)colour = SPECIAL_VILLAGER_SPEECH_COLOUR;
	*font = GatheringText::gamefont[GAME_FONT_NEUTRAL];
	*scale = 1.0f;
	if (index == 0)
	{
		*text = SpeechText;
		return true;
	}
	return false;
}

// BW1W120 0071ef40 BW1M119 inlined
bool32_t __stdcall SpeechBubbleCallbackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                            float* scale, GatheringText** font)
{
	if (user != 0)
	{
		return SpeechBubbleCallback(index, colour, text, scale, font);
	}
	return false;
}
} // namespace

// BW1W120 0071ef70 BW1M119 0114f7f0
void SpecialVillager::MakeHimSpeak(wchar_t* text)
{
	if (text != NULL)
	{
		Speaker = this;
		wcsncpy(SpeechText, text, SPECIAL_VILLAGER_SPEECH_LENGTH - 1);
		if (SpeechBubble == NULL)
		{
			SpeechBubble = NEW(50) Bubble();
		}
		SpeechBubble->Font = GatheringText::gamefont[GAME_FONT_NEUTRAL];
		SpeechBubble->SetDefaultSizes(SPECIAL_VILLAGER_SPEECH_BUBBLE_WIDTH, SPECIAL_VILLAGER_SPEECH_BUBBLE_HEIGHT,
		                              SPECIAL_VILLAGER_SPEECH_TEXT_SIZE);
		SpeechBubble->ScrollPos = SPECIAL_VILLAGER_SPEECH_SCROLL_POS;
		SpeechBubble->TextHeight = 0.0f;
		SpeechBubble->DisplayTime = SPECIAL_VILLAGER_SPEECH_DISPLAY_TIME;
		SpeechBubble->DistanceAlpha = 1.0f;
		SpeechBubble->Near.FadeDistance = 1.0f;
		return;
	}
	if (Speaker == this)
	{
		Speaker = NULL;
		if (SpeechBubble != NULL)
		{
			delete SpeechBubble;
			SpeechBubble = NULL;
		}
	}
}

// BW1W120 0071f3d0 BW1M119 0102ff00
void SpecialVillager::Draw()
{
	Villager::Draw();
	if (SpeechBubble != NULL && Speaker == this && Game3dObject != NULL)
	{
		LHPoint position = Game3dObject->matrix.GetPos();
		position.y += SPECIAL_VILLAGER_SPEECH_ABOVE_HEAD;
		SpeechBubble->UpdateAndDraw(SpeechBubbleCallbackStub, (unsigned long)this, position, NULL, 0);
		if (SpeechBubble->DisplayTime <= 0.0f ||
		    (GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			MakeHimSpeak(NULL);
		}
	}
}

#define SPECIAL_VILLAGER_NAME_HEIGHT        1.75f
#define SPECIAL_VILLAGER_NAME_FADE_MINIMUM  0.01f
#define SPECIAL_VILLAGER_NAME_COLOUR_OPAQUE 0xff

// BW1W120 0071f240 BW1M119 0106b580
bool SpecialVillager::DrawVillagerInfo()
{
	if (SpeechBubble != NULL && Speaker == this && Game3dObject != NULL)
	{
		return false;
	}
	if (Villager::DrawVillagerInfo())
	{
		return false;
	}
	float name_fade = GGame::g_game->VillagerNamesFade;
	if (!(name_fade > SPECIAL_VILLAGER_NAME_FADE_MINIMUM) && !(status & LIVING_STATUS_SHOW_NAME))
	{
		return false;
	}
	if ((GGame::g_game->GameFlags & GAME_FLAG_SHOW_VILLAGER_INFO) || (status & LIVING_STATUS_SHOW_INFO) ||
	    !CanShowName())
	{
		return false;
	}
	wchar_t* text = CHAR2WCHAR(GetVillagerName());
	LHPoint  point = Game3dObject != NULL ? Game3dObject->matrix.GetPos() : Pos.GetLHPoint();
	point.y += SPECIAL_VILLAGER_NAME_HEIGHT;
	LH3DColor color(SPECIAL_VILLAGER_NAME_COLOUR_OPAQUE, SPECIAL_VILLAGER_NAME_COLOUR_OPAQUE,
	                SPECIAL_VILLAGER_NAME_COLOUR_OPAQUE, SPECIAL_VILLAGER_NAME_COLOUR_OPAQUE);
	if (GetTown() != NULL && GetTown()->GetPlayer() != NULL)
	{
		color = GetTown()->GetPlayer()->GetPlayer3DColor();
	}
	VillagerName::Add(name_fade, point, text, color);
	return true;
}
