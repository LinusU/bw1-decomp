#include <Black/Bubble.h>
#include <Black/CreditsRoom.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/HelpText.h>
#include <Black/HelpSystem.h>
#include <Black/HelpTextDataBase.h>
#include <Black/Object.h>
#include <Black/Script.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DText.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#define HELP_SYSTEM_BUBBLE_WIDTH        400.0f
#define HELP_SYSTEM_BUBBLE_HEIGHT       250.0f
#define HELP_SYSTEM_BUBBLE_TEXT_SIZE    19.0f
#define HELP_SYSTEM_BUBBLE_DISPLAY_TIME 3.0f
#define HELP_SYSTEM_BUBBLE_HEIGHT_SCALE 0.75f
#define HELP_SYSTEM_BUBBLE_START_SCROLL 1000.0f

static GatheringText* BubbleFont;

void HelpSystem::ProcessBubble()
{
	if (BubbleObject != NULL && BubbleObject->IsAvailable() && IsObjectOnScreen(BubbleObject->Game3dObject))
	{
		SpeechBubble->DisplayTime = HELP_SYSTEM_BUBBLE_DISPLAY_TIME;
	}
	else
	{
		BubbleObject = NULL;
	}
}

void HelpSystem::SetBubbleProperties(Object* object, unsigned long script_id, DYK_CATEGORY category)
{
	if (SpeechBubble == NULL)
	{
		return;
	}
	if (BubbleObject == object)
	{
		BubbleObject = NULL;
		return;
	}
	BubbleText = script_id;
	uint32_t seen = 0;
	for (int i = 0; i < DYK_LAST; i++)
	{
		seen += CreditsRoom::DidYouKnowCount[i];
	}
	if (seen == 0)
	{
		GGame::g_game->script->StartScriptStoppingHelpScriptsInControl("FirstDYKExplained");
	}
	CreditsRoom::AddDidYouKnow(BubbleText, category);
	BubbleObject = object;
	SpeechBubble->ScrollPos = HELP_SYSTEM_BUBBLE_START_SCROLL;
	SpeechBubble->TextHeight = 0.0f;
}

void HelpSystem::DrawBubble()
{
	if (BubbleObject == NULL)
	{
		return;
	}
	if (SpeechBubble == NULL)
	{
		BubbleObject = NULL;
		return;
	}
	if (ClickToContinue && NoSkip)
	{
		return;
	}
	LHPoint pos = BubbleObject->Pos.GetLHPoint();
	pos.y += BubbleObject->GetHeight() * HELP_SYSTEM_BUBBLE_HEIGHT_SCALE;
	SpeechBubble->UpdateAndDraw(BubbleCallBackStub, (unsigned long)GGame::g_game->help_system, pos, NULL, 0);
}

void HelpSystem::InitBubble()
{
	BubbleFont = GatheringText::gamefont[GAME_FONT_DEFAULT];
	if (SpeechBubble == NULL)
	{
		SpeechBubble = NEW(79) Bubble();
	}
	if (SpeechBubble != NULL)
	{
		SpeechBubble->Font = BubbleFont;
		SpeechBubble->SetDefaultSizes(HELP_SYSTEM_BUBBLE_WIDTH, HELP_SYSTEM_BUBBLE_HEIGHT,
		                              HELP_SYSTEM_BUBBLE_TEXT_SIZE);
	}
}

bool32_t HelpSystem::BubbleCallBack(int index, LH3DColor* colour, wchar_t** text, float* scale, GatheringText** font)
{
	*colour = LH3DColor(0xffffffff);
	*font = GGame::g_game->help_system->SpeechBubble->Font;
	*scale = 1.0f;
	if (index == 0)
	{
		*text = HelpTextDataBase::HelpTextDatabase.GetHelpText(BubbleText);
		return true;
	}
	if (index == 1)
	{
		*text = L" ";
		return true;
	}
	if (index == 2)
	{
		*text = HelpTextDataBase::HelpTextDatabase.GetHelpText(HELP_TEXT_DYK_TITLE);
		return true;
	}
	return false;
}

int __stdcall HelpSystem::BubbleCallBackStub(int index, unsigned long user, LH3DColor* colour, wchar_t** text,
                                             float* scale, GatheringText** font)
{
	if (user != 0)
	{
		return ((HelpSystem*)user)->BubbleCallBack(index, colour, text, scale, font);
	}
	return false;
}
