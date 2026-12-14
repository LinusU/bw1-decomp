// Native implementations of the particle rules that upstream has not decompiled yet.
#include <math.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LHMatrix.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Lionhead/LH3DLib/development/LH3DIcon.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DVertex.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LH3DLib/development/LightSheet.h>

#include <Black/AnimatedGesture.h>
#include <Black/CitadelHeart.h>
#include <Black/DisplayGesture.h>
#include <Black/Game.h>
#include <Black/GJBaseUtils.h>
#include <Black/GJUtils.h>
#include <Black/HelpSystem.h>
#include <Black/MapCoords.h>
#include <Black/Player.h>
#include <Black/SpellSeedGraphic.h>
#include <Black/SpellSeedInfo.h>
#include <Black/PSysGlobal.h>
#include <Black/PSysModifiers.h>
#include <Black/SpriteBank.h>
#include <Black/PSysRules.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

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
#define DISPLAY_GESTURE_LEASH_COUNT 4
#define DISPLAY_GESTURE_THING_COUNT 42

// The picture is a square on the bottom right of the screen: its side is a fraction of the screen width, and the
// pictures are lined up leftwards, one slot each.
#define DISPLAY_GESTURE_SIZE   0.035f
#define DISPLAY_GESTURE_GAP    0.005f
#define DISPLAY_GESTURE_MARGIN 0.015f

#define DISPLAY_GESTURE_DEPTH            10.0f
#define DISPLAY_GESTURE_CAMERA_HEIGHT    0.2f
#define DISPLAY_GESTURE_SPRITE_SIZE      0.2f
#define DISPLAY_GESTURE_DOT_SIZE         0.1f
#define DISPLAY_GESTURE_DOT_FRAME        0x28
#define DISPLAY_GESTURE_DOT_OVERLAP      0.1f
#define DISPLAY_GESTURE_DURATION_SCALE   2.0f
#define DISPLAY_GESTURE_ALPHA            0xff
#define DISPLAY_GESTURE_DOT_ALPHA        0x96
#define DISPLAY_GESTURE_WHITE            0xffffff
#define DISPLAY_GESTURE_FRAMES_PER_ROW   4
#define DISPLAY_GESTURE_ALPHA_SHIFT      24
#define DISPLAY_GESTURE_ALPHA_SCALE      255.0f
#define DISPLAY_GESTURE_BACKGROUND_DEPTH 0.999f
#define DISPLAY_GESTURE_HALF             0.5f

#define DISPLAY_GESTURE_SPRITE_SHEET   ".\\data\\textures\\S_SpriteSheet2.raw"
#define DISPLAY_GESTURE_BIBBLE_MESH    ".\\data\\spells\\meshes\\O_Bibble_up.l3d"
#define DISPLAY_GESTURE_BIBBLE_SCALE   0.1f
#define DISPLAY_GESTURE_ALTERNATE_SEED 22
#define DISPLAY_GESTURE_LEASH_SCALE    0.15f
#define DISPLAY_GESTURE_SEED_SCALE     0.12f
#define DISPLAY_GESTURE_BAND_SCALE     0.5f
#define DISPLAY_GESTURE_BAND_ALPHA     120
#define DISPLAY_GESTURE_LEASH_UV_STEP  0.125f
#define DISPLAY_GESTURE_FIRST_LEASH_UV 0.375f
#define DISPLAY_GESTURE_SPIN_RATE      1.0f
#define DISPLAY_GESTURE_SPIN_X_RATE    0.65823f
#define DISPLAY_GESTURE_SPIN_Z_RATE    0.79543f
#define DISPLAY_GESTURE_SPIN_Y_FALLOFF 0.05f
#define DISPLAY_GESTURE_SPIN_Z_FALLOFF 0.06f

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

// The collar of one kind of leash, spinning beside a gesture that asks for it.
struct DisplayGestureLeash
{
	LH3DObject* Object;
	LHMatrix    Spin;
};

typedef LookingForEntry DisplayGestureSlot;

// BW1W120 00d4eb28
static GJDoubleLinkList<UR_GesturingRecognised::AtomData> GesturingRecognisedList;
// BW1W120 00d4eb10
static GJVector<RecognisedGesture*> RecognisedGestures;
// BW1W120 00d4e7c8
static DisplayGestureLeash DisplayGestureLeashes[DISPLAY_GESTURE_LEASH_COUNT];
// BW1W120 00d4e898
static SpellSeedGraphic* DisplayGestureSeeds[DISPLAY_GESTURE_THING_COUNT];
// BW1W120 00c02720
static bool DisplayGestureBackgroundEnabled = true;
// BW1W120 00d4eb64
static uint32_t DisplayGestureBackgroundColour;
// BW1W120 00d4eb68
static LH3DMaterial* DisplayGestureBackgroundMaterial;
// BW1W120 00d4eb6c
static LH3DMaterial* DisplayGestureSpriteSheetMaterial;
// BW1W120 00d4eb70
static LH3DMaterial* DisplayGesturePlainMaterial;
// BW1W120 00d4eb74
static LH3DObject* DisplayGestureBibble;
// BW1W120 00d4eaf0
static LHPoint DisplayGestureSavedPosition;
// BW1W120 00d4eae0
static LHPoint DisplayGestureSavedFocus;
// BW1W120 00c02680
static Vertex3D DisplayGestureBackgroundVertices[4];
// BW1W120 00c02700
static const uint16_t DisplayGestureBackgroundIndices[6] = {0, 1, 3, 1, 2, 3};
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
	if (DotSprite != NULL)
	{
		SpriteBank::ReleaseSprite(DotSprite);
		DotSprite = NULL;
	}
	if (GestureSprite != NULL)
	{
		SpriteBank::ReleaseSprite(GestureSprite);
		GestureSprite = NULL;
	}
}

// Each channel of the colour is scaled by alpha / 256.
static uint32_t ModulateDisplayGestureColour(uint32_t colour, uint32_t alpha)
{
	uint32_t modulated = 0;
	for (int shift = 0; shift < 32; shift += 8)
	{
		modulated |= ((((colour >> shift) & 0xff) * alpha) >> 8) << shift;
	}
	return modulated;
}

// BW1W120 0068af90 BW1M119 0140fa70
DisplayGesture::DisplayGesture()
{
	field_0x0 = 0;
	field_0x4 = 0;
	Leash = LEASH_TYPE_NONE;
	DotSprite = SpriteBank::CreateSprite(false);
	if (DisplayGestureSpriteSheetMaterial == NULL)
	{
		DisplayGestureSpriteSheetMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
			                           GJUtils::CreateSharedTexture(DISPLAY_GESTURE_SPRITE_SHEET));
		DisplayGesturePlainMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_SMOOTH_ALPHA, NULL);
	}
	DotSprite->Frame = DISPLAY_GESTURE_DOT_FRAME;
	uint32_t colour = GGame::g_game->MyPlayer()->GetPlayerColour() & DISPLAY_GESTURE_WHITE;
	Colour = (DISPLAY_GESTURE_ALPHA << DISPLAY_GESTURE_ALPHA_SHIFT) | colour;
	DotColour = (DISPLAY_GESTURE_DOT_ALPHA << DISPLAY_GESTURE_ALPHA_SHIFT) | DISPLAY_GESTURE_WHITE;
	Order = 0;
}

// BW1W120 0068b380 BW1M119 0140f700
void DisplayGesture::Init(long index, GESTURE_TYPE type, GESTURE_DISPLAY_ORDER order, SPELL_SEED_TYPE spell_seed,
                          POWER_UP_TYPE power_up, LEASH_TYPE leash)
{
	Leash = leash;
	SpellSeed = spell_seed;
	Type = type;
	PowerUp = power_up;
	Order = order;
	SetIndex(index);
	Gesture = AnimatedGestures::GetGesture(type);
	GestureSprite = SpriteBank::CreateSprite(false);
	long offset;
	GestureMaterial = GlobalTextures::GetGestureMaterialAndOffset(type, &offset);
	GestureSprite->SetOffset(offset);
	GestureSprite->FramesPerRow = DISPLAY_GESTURE_FRAMES_PER_ROW;
	Duration = AnimatedGestures::RelativeTotalDistance(type) * DISPLAY_GESTURE_DURATION_SCALE;
	Phase = 0.0f;
	Time = 0.0f;
}

// BW1W120 0068b0a0 BW1M119 inlined
void DisplayGesture::SetIndex(long index)
{
	Index = index;
	GetRectangle(index, &TopLeft, &BottomRight);
}

// BW1W120 0068aed0 BW1M119 inlined
void DisplayGesture::GetRectangle(long index, LHPoint* top_left, LHPoint* bottom_right)
{
	float width = LHSys::TheSystem.screen.width;
	float height = LHSys::TheSystem.screen.height;
	float slot = (DISPLAY_GESTURE_GAP + DISPLAY_GESTURE_SIZE) * index;
	top_left->x = (1.0f - (slot + DISPLAY_GESTURE_SIZE + DISPLAY_GESTURE_MARGIN)) * width;
	bottom_right->x = (1.0f - (slot + DISPLAY_GESTURE_MARGIN)) * width;
	top_left->y = height - width * DISPLAY_GESTURE_SIZE;
	bottom_right->y = height;
	top_left->z = 0.0f;
	bottom_right->z = 0.0f;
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
	for (long type = 0; type < LOOKING_FOR_COUNT; type++)
	{
		const LookingForEntry& entry = looking_for.Entries[type];
		if (entry.Order != GESTURE_DISPLAY_ORDER_NONE)
		{
			long position = 0;
			while (position < Gestures.Size && Gestures.Data[position]->Order > entry.Order)
			{
				position++;
			}
			DisplayGesture* gesture = NEW(0x510) DisplayGesture();
			gesture->Init(position, (GESTURE_TYPE)type, (GESTURE_DISPLAY_ORDER)entry.Order,
			              (SPELL_SEED_TYPE)entry.SpellSeed, (POWER_UP_TYPE)entry.PowerUp, (LEASH_TYPE)entry.Leash);
			Gestures.PushBack(gesture);
			for (long i = Gestures.Size - 1; i > position; i--)
			{
				DisplayGesture* previous = Gestures.Data[i - 1];
				Gestures.Data[i - 1] = Gestures.Data[i];
				Gestures.Data[i] = previous;
			}
		}
	}
	for (long i = 0; i < Gestures.Size; i++)
	{
		Gestures.Data[i]->SetIndex(i);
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
	for (long i = 0; i < DISPLAY_GESTURE_LEASH_COUNT; i++)
	{
		if (DisplayGestureLeashes[i].Object != NULL)
		{
			DisplayGestureLeashes[i].Object->Release();
			DisplayGestureLeashes[i].Object = NULL;
		}
	}
	for (long i = 0; i < DISPLAY_GESTURE_THING_COUNT; i++)
	{
		if (DisplayGestureSeeds[i] != NULL)
		{
			DisplayGestureSeeds[i]->ToBeDeleted(false);
			DisplayGestureSeeds[i] = NULL;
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
