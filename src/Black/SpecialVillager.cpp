#include "GameTimeConstants.h"

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LHLib/ver5.0/LHString.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <string.h>
#include <wchar.h>
#include "SpecialVillager.h"

#include "Game.h"
#include "GameThing.h"
#include "SpecialVillagerInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "VillagerInfo.h"
#include "Rand.h"
#include "Bubble.h"
#include "Living.h"
#include "Player.h"
#include "Town.h"
#include "villagernames.h"
#include "Game3DObject.h"

#define SPECIAL_VILLAGER_INFO_CAPACITY 0x94

static uint32_t SpecialVillagerInfoCount = 0;

static uint32_t GetSpecialVillagerInfoCount()
{
	return GGame::g_game->IsMultiplayerGame() ? SPECIAL_VILLAGER_INFO_LAST : SpecialVillagerInfoCount;
}

// BW1W120 00d9b154
GSpecialVillagerInfo* GSpecialVillagerInfo::InfoList;

#define SPECIAL_VILLAGER_SPEECH_LENGTH 0x400

#define SPECIAL_VILLAGER_SPEECH_BUBBLE_WIDTH 250.0f

#define SPECIAL_VILLAGER_SPEECH_BUBBLE_HEIGHT 175.0f

#define SPECIAL_VILLAGER_SPEECH_TEXT_SIZE 19.0f

#define SPECIAL_VILLAGER_SPEECH_SCROLL_POS 1000.0f

#define SPECIAL_VILLAGER_SPEECH_DISPLAY_TIME 6.0f

#define SPECIAL_VILLAGER_SPEECH_ABOVE_HEAD 1.5f

#define SPECIAL_VILLAGER_SPEECH_COLOUR 0xffffffff

// BW1W120 00d9c368
static Bubble* SpeechBubble;

// BW1W120 00d9c36c
static SpecialVillager* Speaker;

// BW1W120 00d9a954
static wchar_t SpeechText[SPECIAL_VILLAGER_SPEECH_LENGTH];

#define SPECIAL_VILLAGER_NAME_HEIGHT 1.75f

#define SPECIAL_VILLAGER_NAME_FADE_MINIMUM 0.01f

#define SPECIAL_VILLAGER_NAME_COLOUR_OPAQUE 0xff

GSpecialVillagerInfo GSpecialVillagerInfo::Infos[SPECIAL_VILLAGER_INFO_LAST];

// BW1W120 0071eee0 BW1M119 inlined
static bool32_t SpeechBubbleCallback(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font)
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
static bool32_t __stdcall SpeechBubbleCallbackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                                   float* scale, GatheringText** font)
{
	if (user != 0)
	{
		return SpeechBubbleCallback(index, colour, text, scale, font);
	}
	return false;
}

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

// BW1W120 0071f0c0 BW1M119 0114f770
// TODO: 79.5% (body correct; ~90% once wchar_t enabled) — blocked on the native-wchar_t
// build issue. The callee's true symbol is
// ?MakeHimSpeak@SpecialVillager@@QAEXPA_W@Z (PA_W == native wchar_t*), but this MSVC6.5
// build has no native wchar_t (no /Zc:wchar_t support, no built-in keyword; the CRT
// headers typedef wchar_t == unsigned short), so our MakeHimSpeak mangles PAG
// (unsigned short*) and the call operand can't match. Also a scheduler tie-break: target
// emits `push eax; mov ecx,esi` (this loaded after the arg push), ours `mov ecx,esi;
// push eax`. Both resolve once native wchar_t is enabled project-wide (dispatcher/config).
void SpecialVillager::ToBeDeleted(int param_1)
{
	MakeHimSpeak(NULL);
	Villager::ToBeDeleted(param_1);
}

// BW1W120 0071f0e0 BW1M119 inlined
SpecialVillager::SpecialVillager(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                 bool32_t skeleton, GSpecialVillagerInfo* info)
	: Villager(coords, villager_info, age, skeleton)
{
	InfoIndex = (uint32_t)(info - GSpecialVillagerInfo::InfoList);
	GetSpecialInfo()->UseCount++;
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
		info->UseCount--;
	}
}

SpecialVillager* SpecialVillager::Create(const MapCoords& coords, const GVillagerInfo* villager_info, uint32_t age,
                                         bool32_t skeleton, GSpecialVillagerInfo* info)
{
	if (GGame::g_game->IsMultiplayerGame())
	{
		return NULL;
	}
	if (info == NULL)
	{
		info = GSpecialVillagerInfo::GetRandomName(villager_info->sex, VILLAGER_JOB_NONE, true);
		if (info == NULL)
		{
			return NULL;
		}
	}
	SpecialVillager* villager = NEW(137) SpecialVillager(coords, villager_info, age, skeleton, info);
	if (villager != NULL)
	{
		villager->CallVirtualFunctionsForCreation(coords);
		info->UseCount++;
	}
	return villager;
}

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

// BW1W120 0071f490 BW1M119 0114f210
const char* SpecialVillager::GetVillagerName()
{
	return GetSpecialInfo()->name;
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

// BW1W120 0071f470 BW1M119 0114f270
// TODO: 86% — 3 residual diffs are MSVC6.5 codegen limits, not source-shape. Target does
// the bit test entirely byte-wide (`not al; shr al,6; and al,1`) and pops esi last; our
// build widens the shift/mask to eax (`not al; shr eax,6; and eax,1`) and pops esi early.
// Verified unreachable across 12+ source forms (bitfield, compound-assign on uint8_t,
// explicit (uint8_t) casts) — this cl.exe always promotes byte >>/& to 32-bit. Likely a
// MSVC6.0-SP5 (original) vs MSVC6.5 (decomp) codegen delta.
bool SpecialVillager::CanShowName()
{
	if (IsInScript())
		return false;
	return (GameThing::Flags & GAME_THING_FLAG_NAME_HIDDEN) == 0;
}

// BW1W120 0071f4b0 BW1M119 0114f0c0
GSpecialVillagerInfo* GSpecialVillagerInfo::GetRandomName(SEX_TYPE sex, VILLAGER_JOB job, bool32_t)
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
		bool                  sex_matches = (int)sex == -1 || (int)sex == (int)candidate->field_0x44;
		bool job_matches = (int)job == 0 || (int)job == (int)candidate->field_0x48 || candidate->field_0x48 == 0;
		if (sex_matches && job_matches && candidate->UseCount == 0 && candidate->name[0] != '\0')
		{
			return candidate;
		}
		index = (index + 1) % count;
	}
	return NULL;
}

bool32_t SpecialVillager::Load(GameOSFile& file)
{
	if (Villager::Load(file))
	{
		file.ReadIt(InfoIndex);
		return true;
	}
	return false;
}

bool32_t SpecialVillager::Save(GameOSFile& file)
{
	if (Villager::Save(file))
	{
		file.WriteIt(InfoIndex);
		return true;
	}
	return false;
}

GBaseInfo* GSpecialVillagerInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = SPECIAL_VILLAGER_INFO_LAST;
	return Infos;
}

// BW1W120 0071f8f0 BW1M119 0114e8e0
void SpecialVillager::InitOnStartup()
{
	SpecialVillagerInfoCount = SPECIAL_VILLAGER_INFO_LAST;
	GSpecialVillagerInfo::InfoList = NEW(388) GSpecialVillagerInfo[SPECIAL_VILLAGER_INFO_CAPACITY];
	for (uint32_t i = 0; i < SPECIAL_VILLAGER_INFO_LAST; i++)
		GSpecialVillagerInfo::InfoList[i] = GSpecialVillagerInfo::Infos[i];
}

GSpecialVillagerInfo::~GSpecialVillagerInfo() {}

// BW1W120 0071f930 BW1M119 0114e750
void GSpecialVillagerInfo::OnClearMap()
{
	for (uint32_t i = 0; i < GetSpecialVillagerInfoCount(); i++)
		InfoList[i].UseCount = 0;
}
