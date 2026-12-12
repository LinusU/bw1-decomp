// Native implementations of the particle rules that upstream has not decompiled yet.
#include <string.h>

#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LightSheet.h>

#include <Black/DisplayGesture.h>
#include <Black/Game.h>
#include <Black/GJBaseUtils.h>
#include <Black/GJUtils.h>
#include <Black/HelpSystem.h>
#include <Black/PSysGlobal.h>
#include <Black/PSysModifiers.h>
#include <Black/SpriteBank.h>
#include <Black/PSysRules.h>

// BW1W120 00689ff0 BW1M119 014109f0
ZR_ChainGesture::ZR_ChainGesture(PersistentOwner* owner) : AtomCreateRule(owner)
{
	Flags &= ~ATOM_COLLECTION_MODIFIER_CREATES_ATOMS;
	AdjustInitialScale = NULL;
	MinEmitDist = 0.0f;
	InTestMode = false;
	PredictNextPosition = true;
	DieAge = 1.0f;
	DrawOnFirstUpdate = true;
}

// BW1W120 006883e0 BW1M119 014127e0
UR_GesturingRecognised::UR_GesturingRecognised(PersistentOwner* owner) : AtomCreateRule(owner)
{
	LightSheetHeightScale = 1.0f;
	WiggleFreq = 1.0f;
	WiggleMag = 0.1f;
	WiggleSpeed = 0.1f;
	WigglePhaseSpeed = 1.0f;
	WiggleMagY = 0.1f;
	HeightOffset = 0.0f;
	DoTransition = false;
	SpriteCreator = NULL;
	field_0x80 = 0;
	SparkleGroup = -1;
	TimeToIdeal = 8.0f;
	GoToIdeal = true;
	InterpGain = 0.5f;
	DieAge = 3.0f;
	LightSheetDieAge = 2.0f;
	NumAtoms = 20;
	MaxAlpha = 100.0f;
	DispersalTime = 3.0f;
	ExplodePause = 0.2f;
	ExplodeFactor = 10.0f;
	CollectionAlphaPulse = 255;
	CollectionAlphaInit = 50;
	ShrinkTimeAfterDispersal = 2.0f;
	HandPulseDuration = 0.5f;
	field_0x84 = 50;
	field_0x88 = 255;
}

// BW1W120 inlined BW1M119 01413180
UR_GesturingRecognised::~UR_GesturingRecognised() {}

#define DISPLAY_GESTURE_TIME_SCALE  0.001f
#define DISPLAY_GESTURE_SLOT_COUNT  24
#define DISPLAY_GESTURE_PSYS_COUNT  4
#define DISPLAY_GESTURE_THING_COUNT 42

struct GestureKeyPoint
{
	uint8_t field_0x0[0x10];
};

struct RecognisedGesture
{
	uint32_t                  field_0x0;
	GJVector<GestureKeyPoint> Points;
	uint8_t                   field_0x14[0xc];
	GJVector<GestureKeyPoint> Strokes;
};

struct DisplayGesturePSys
{
	PSysBase* PSys;
	uint8_t   field_0x4[0x30];
};

typedef LookingForEntry DisplayGestureSlot;

// BW1W120 00d4eb28
static GJDoubleLinkList<UR_GesturingRecognised::AtomData> GesturingRecognisedList;
// BW1W120 00d4eb10
static GJVector<RecognisedGesture*> RecognisedGestures;
// BW1W120 00d4e7c8
static DisplayGesturePSys DisplayGesturePSyses[DISPLAY_GESTURE_PSYS_COUNT];
// BW1W120 00d4e898
static GameThing* DisplayGestureThings[DISPLAY_GESTURE_THING_COUNT];
// BW1W120 00d4e940
static DisplayGestureSlot DisplayGestureSlots[DISPLAY_GESTURE_SLOT_COUNT] = {};

// BW1W120 00c02710
float DisplayGestures::Fade = 1.0f;
// BW1W120 00c02714
float DisplayGestures::FadeInSpeed = 2.0f;
// BW1W120 00c02718
float DisplayGestures::FadeOutSpeed = 2.0f;
// BW1W120 00d4eac8
GJVector<DisplayGesture*> DisplayGestures::Gestures;

// BW1W120 0068b060 BW1M119 inlined
DisplayGesture::~DisplayGesture()
{
	if (GestureSprite != NULL)
	{
		SpriteBank::ReleaseSprite(GestureSprite);
		GestureSprite = NULL;
	}
	if (BackgroundSprite != NULL)
	{
		SpriteBank::ReleaseSprite(BackgroundSprite);
		BackgroundSprite = NULL;
	}
}

// BW1W120 0068b480 BW1M119 0140efa0
void DisplayGesture::Draw()
{
	BW1_UNIMPLEMENTED("DisplayGesture::Draw");
}

// BW1W120 0068aa60 BW1M119 01017f70
void DisplayGestures::AddDrawingAll()
{
	HelpSystem* help = GGame::g_game->help_system;
	if (help != NULL)
	{
		if (Fade > 0.0f && help->IsHelpTextBeingDrawn())
		{
			Fade -= LH3DTech::g_game_time_inc * FadeOutSpeed * DISPLAY_GESTURE_TIME_SCALE;
			if (Fade <= 0.0f)
			{
				Fade = 0.0f;
				return;
			}
		}
		else if (Fade < 1.0f && !help->IsHelpTextBeingDrawn())
		{
			Fade += LH3DTech::g_game_time_inc * FadeInSpeed * DISPLAY_GESTURE_TIME_SCALE;
			if (Fade >= 1.0f)
				Fade = 1.0f;
		}
	}
	if (Fade == 0.0f)
		return;
	for (long i = 0; i < Gestures.Size; i++)
	{
		LH3DRender::g_zsorter->NewZObject(Gestures.Data[i], (LH3DZSorter::DrawCallback)&DisplayGesture::Draw, 0.0f, 0);
	}
}

// BW1W120 0068add0 BW1M119 inlined
void DisplayGestures::ClearGestures()
{
	for (long i = 0; i < Gestures.Size; i++)
	{
		delete Gestures.Data[i];
	}
	Gestures.SetSize(0);
}

// BW1W120 0068aba0 BW1M119 010887e0
void DisplayGestures::SetLookingFor(const LookingForArray& looking_for)
{
	if (memcmp(DisplayGestureSlots, looking_for.Entries, sizeof(DisplayGestureSlots)) == 0)
	{
		return;
	}
	ClearGestures();
	memcpy(DisplayGestureSlots, looking_for.Entries, sizeof(DisplayGestureSlots));
	for (long i = 0; i < LOOKING_FOR_COUNT; i++)
	{
		if (looking_for.Entries[i].Order != 0)
		{
			BW1_UNIMPLEMENTED("DisplayGestures::SetLookingFor creating a gesture picture");
		}
	}
}

// BW1W120 0068aa10 BW1M119 0140ffd0
void DisplayGestures::OnClearMap()
{
	ClearGestures();
	for (long i = 0; i < DISPLAY_GESTURE_SLOT_COUNT; i++)
	{
		DisplayGestureSlots[i].Order = 0;
		DisplayGestureSlots[i].SpellSeed = -1;
		DisplayGestureSlots[i].Leash = -1;
		DisplayGestureSlots[i].PowerUp = -1;
	}
	for (long i = 0; i < DISPLAY_GESTURE_PSYS_COUNT; i++)
	{
		if (DisplayGesturePSyses[i].PSys != NULL)
		{
			delete DisplayGesturePSyses[i].PSys;
			DisplayGesturePSyses[i].PSys = NULL;
		}
	}
	for (long i = 0; i < DISPLAY_GESTURE_THING_COUNT; i++)
	{
		if (DisplayGestureThings[i] != NULL)
		{
			DisplayGestureThings[i]->ToBeDeleted(false);
			DisplayGestureThings[i] = NULL;
		}
	}
}

// BW1W120 00688320 BW1M119 inlined
void UR_GesturingRecognised::AtomData::DrawLightSheets()
{
	float time = GGame::g_game->Paused ? 0.0f : LH3DTech::g_game_time_inc * DISPLAY_GESTURE_TIME_SCALE;
	Sheet->Update(time);
	Sheet->Material = GlobalTextures::GetLightSheetMaterial();
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(Sheet, (LH3DZSorter::DrawCallback)&LightSheet::Draw,
		                                  LH3DTech::GetValueForZSorter(Sheet->Centre), 0);
	}
}

// BW1W120 006883c0 BW1M119 inlined
void UR_GesturingRecognised::AtomData::DrawAllLightSheets()
{
	for (AtomData* data = GesturingRecognisedList.First; data != NULL; data = data->Next)
		data->DrawLightSheets();
}

// BW1W120 006880b0 BW1M119 inlined
void PSysGlobal::ClearGestures()
{
	for (long i = 0; i < RecognisedGestures.Size; i++)
	{
		if (RecognisedGestures.Data[i] != NULL)
		{
			delete RecognisedGestures.Data[i];
			RecognisedGestures.Data[i] = NULL;
		}
	}
	RecognisedGestures.SetSize(0);
}
