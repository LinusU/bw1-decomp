#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For class UR_GesturingRecognised */
#include <vector>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include "AnimatedGesture.h"
#include <Lionhead/LH3DLib/development/LH3DIcon.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include "CitadelHeart.h"
#include "DisplayGesture.h"
#include "Game.h"
#include "GJUtils.h"
#include "HelpSystem.h"
#include "SpellSeedGraphic.h"
#include "SpellSeedInfo.h"
#include "PSysAtomCore.h"
#include "PSysGlobal.h"
#include "PSysManager.h"
#include "ParticleCreator.h"
#include "SpriteBank.h"
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLog/ver4.0/LHSPrintf.h>

// BW1W120 00d4e760
AnimatedGesture* AnimatedGestures::Gestures[GESTURE_TYPE_LAST];

LHRegionF UR_GesturingRecognised::TransformedRegion;

// How long a chain gesture atom stays after the gesture stops, in seconds.
#define ZR_CHAIN_GESTURE_FADE_SECONDS 5.0f

#define ANIMATED_GESTURE_PATH_PREFIX    ".\\data\\symbols\\PathSymbol"
#define ANIMATED_GESTURE_PATH_SUFFIX    "%d.cam"
#define ANIMATED_GESTURE_FALLBACK_TYPE  GESTURE_TYPE_CIRCLE
#define ANIMATED_GESTURE_PATH_CENTRE    100.0f
#define ANIMATED_GESTURE_PATH_SCALE     0.005f
#define ANIMATED_GESTURE_BOUNDS_LIMIT   10000000.0f
#define ANIMATED_GESTURE_MIN_HEIGHT     0.0001f
#define ANIMATED_GESTURE_PATH_NAME_SIZE 0x100

// A path of points that knows how far along it each point lies, so that a point can be found from a distance.
// BW1M119 01412cb0
class DistanceIndexedPointArray
{
public:
	struct PntAndDist
	{
		LHPoint Point;
		float   Distance;
	};

	std::vector<PntAndDist> Entries;

	void Add(const LHPoint& point)
	{
		PntAndDist entry;
		entry.Point = point;
		entry.Distance = 0.0f;
		Entries.push_back(entry);
	}

	void CalculateDistances()
	{
		if (Entries.empty())
		{
			return;
		}
		Entries[0].Distance = 0.0f;
		for (size_t i = 1; i < Entries.size(); i++)
		{
			float x = Entries[i].Point.x - Entries[i - 1].Point.x;
			float y = Entries[i].Point.y - Entries[i - 1].Point.y;
			float z = Entries[i].Point.z - Entries[i - 1].Point.z;
			Entries[i].Distance = Entries[i - 1].Distance + sqrtf(x * x + y * y + z * z);
		}
	}

	float GetTotalDistance() const { return Entries.empty() ? 0.0f : Entries.back().Distance; }

	void GetPointAtDistance(float distance, LHPoint* point) const
	{
		if (distance >= Entries.back().Distance)
		{
			*point = Entries.back().Point;
			return;
		}
		size_t index = 0;
		while (index + 2 < Entries.size() && distance > Entries[index + 1].Distance)
		{
			index++;
		}
		const PntAndDist& from = Entries[index];
		const PntAndDist& to = Entries[index + 1];
		float             length = to.Distance - from.Distance;
		if (length == 0.0f)
		{
			*point = from.Point;
			return;
		}
		float fraction = (distance - from.Distance) / length;
		point->x = from.Point.x + (to.Point.x - from.Point.x) * fraction;
		point->y = from.Point.y + (to.Point.y - from.Point.y) * fraction;
		point->z = from.Point.z + (to.Point.z - from.Point.z) * fraction;
	}
};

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
#define DISPLAY_GESTURE_SPIN_FALLOFF   0.05f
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

	DisplayGestureLeash() : Object(NULL) { Spin.SetIdentity(); }
	~DisplayGestureLeash()
	{
		if (Object != NULL)
		{
			Object->Release();
			Object = NULL;
		}
	}
};

typedef LookingForEntry DisplayGestureSlot;

// BW1W120 00d4eac8
GJVector<DisplayGesture*> DisplayGestures::Gestures;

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
static DisplayGestureSlot DisplayGestureSlots[DISPLAY_GESTURE_SLOT_COUNT];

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

// The pictures are drawn over the scene, whatever is in front of them.
static void SetDisplayGestureRenderStates()
{
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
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

// BW1W120 inlined BW1M119 01413180
UR_GesturingRecognised::~UR_GesturingRecognised() {}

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

// BW1W120 0068a260 BW1M119 inlined
ZR_ChainGesture::ParentCollectionData::ParentCollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Active(false)
{
}

// BW1W120 0068a2d0 BW1M119 inlined
ZR_ChainGesture::ParentCollectionData::~ParentCollectionData() {}

// BW1W120 0068a290 BW1M119 inlined
ZR_ChainGesture::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), field_0x38(0), field_0x3c(0), Mode(1), field_0x45(1)
{
}

// BW1W120 0068a300 BW1M119 inlined
ZR_ChainGesture::AtomData::~AtomData() {}

// An atom lives for as long as the gesture is being drawn and for DieAge seconds after it stops.
// BW1W120 0068a080 BW1M119 01075350
bool ZR_ChainGesture::ModifyAtomCollection(AtomCollection* collection) const
{
	if (PCreator == NULL)
	{
		return false;
	}
	ParentCollectionData* parent;
	collection->GetModifierData(this, parent);
	bool wasActive = parent->Active;
	unsigned long enabled = PSYS_MANAGER_STATE_ENABLED;
	parent->Active = InTestMode || collection->Manager->IsInState(enabled);
	if (wasActive != parent->Active && !wasActive)
	{
		while (collection->Atoms.First != NULL)
		{
			collection->DeleteFromAtomList(collection->Atoms.First);
		}
		AtomCore* atom = AtomCore::Create();
		atom->Particle = PCreator->CreateParticle(atom);
		collection->InitNewAtom(atom, NextGroups);
	}
	AtomCore* next;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = next)
	{
		next = atom->Next;
		AtomData* data;
		atom->GetModifierData(this, data);
		if (!data->Mode)
		{
			if (atom->GetAtomAge() - data->InactiveSince > ZR_CHAIN_GESTURE_FADE_SECONDS)
			{
				collection->DeleteFromAtomList(atom);
				continue;
			}
		}
		if (data->Mode == 1)
		{
			if (!parent->Active)
			{
				data->Mode = 0;
				data->InactiveSince = atom->GetAtomAge();
			}
			if (data->Mode == 1)
			{
				if (atom->SubCollections.First == NULL)
				{
					return false;
				}
				ModifySubCollection(data, atom->SubCollections.First, atom->LocalPos);
			}
		}
	}
	return true;
}

// A quad over the picture that only writes depth, so that what is behind it does not show through the spell seed
// or leash.
// BW1W120 0068a6c0 BW1M119 01410230
void DisplayGesture::DrawBackground()
{
	float top = TopLeft.y;
	float bottom = top * 2.0f - BottomRight.y;
	DisplayGestureBackgroundVertices[0].x = TopLeft.x;
	DisplayGestureBackgroundVertices[0].y = top;
	DisplayGestureBackgroundVertices[1].x = BottomRight.x;
	DisplayGestureBackgroundVertices[1].y = top;
	DisplayGestureBackgroundVertices[2].x = BottomRight.x;
	DisplayGestureBackgroundVertices[2].y = bottom;
	DisplayGestureBackgroundVertices[3].x = TopLeft.x;
	DisplayGestureBackgroundVertices[3].y = bottom;
	for (int i = 0; i < 4; i++)
	{
		DisplayGestureBackgroundVertices[i].z = DISPLAY_GESTURE_BACKGROUND_DEPTH;
		DisplayGestureBackgroundVertices[i].rhw = 1.0f - DISPLAY_GESTURE_BACKGROUND_DEPTH;
		DisplayGestureBackgroundVertices[i].color = DisplayGestureBackgroundColour;
	}
	if (DisplayGestureBackgroundMaterial == NULL)
	{
		DisplayGestureBackgroundMaterial =
			LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_CHROMA_JUST_Z, NULL);
		DisplayGestureBackgroundMaterial->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	LH3DRender::SetMaterial(DisplayGestureBackgroundMaterial, 0);
	unsigned long zFunc;
	LH3DRender::GetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	DrawAndClip2D(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, DisplayGestureBackgroundVertices,
	              ARRAY_SIZE(DisplayGestureBackgroundVertices), (unsigned short*)DisplayGestureBackgroundIndices,
	              ARRAY_SIZE(DisplayGestureBackgroundIndices));
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, zFunc);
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
	for (i = 0; i < DISPLAY_GESTURE_LEASH_COUNT; i++)
	{
		if (DisplayGestureLeashes[i].Object != NULL)
		{
			DisplayGestureLeashes[i].Object->Release();
			DisplayGestureLeashes[i].Object = NULL;
		}
	}
	for (i = 0; i < DISPLAY_GESTURE_THING_COUNT; i++)
	{
		if (DisplayGestureSeeds[i] != NULL)
		{
			DisplayGestureSeeds[i]->ToBeDeleted(false);
			DisplayGestureSeeds[i] = NULL;
		}
	}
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

// BW1W120 0068add0 BW1M119 inlined
void DisplayGestures::ClearGestures()
{
	for (long i = 0; i < Gestures.Size; i++)
	{
		delete Gestures.Data[i];
	}
	Gestures.SetSize(0);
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

// BW1W120 0068b0a0 BW1M119 inlined
void DisplayGesture::SetIndex(long index)
{
	Index = index;
	GetRectangle(index, &TopLeft, &BottomRight);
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

// BW1W120 0068b420 BW1M119 inlined
void DisplayGesture::GetScreenPoint(const LHPoint& fraction, LHPoint* point)
{
	float x = (BottomRight.x - TopLeft.x) * fraction.x + TopLeft.x;
	float y = (BottomRight.y - TopLeft.y) * fraction.z + TopLeft.y;
	LH3DTech::Get3DPointFromScreen(LHCoord((long)x, (long)y), *point, DISPLAY_GESTURE_DEPTH);
}

// BW1W120 0068b480 BW1M119 0140efa0
void DisplayGesture::Draw()
{
	if (Gesture->Points.Size == 0)
	{
		return;
	}
	DrawSpellSeedOrLeash(SpellSeed, Leash);
	LHPoint centre(DISPLAY_GESTURE_HALF, DISPLAY_GESTURE_HALF, DISPLAY_GESTURE_HALF);
	GetScreenPoint(centre, &GestureSprite->pos);
	GestureSprite->Size = DISPLAY_GESTURE_SPRITE_SIZE;
	uint32_t alpha = (uint8_t)(long)(DisplayGestures::Fade * DISPLAY_GESTURE_ALPHA_SCALE);
	GestureSprite->colour = LH3DColor((unsigned long)ModulateDisplayGestureColour(Colour, alpha));
	LH3DRender::SetMaterial(GestureMaterial, 0);
	SetDisplayGestureRenderStates();
	GestureSprite->Draw();
	LH3DRender::SetMaterial(DisplayGestureSpriteSheetMaterial, 0);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);

	float seconds = LH3DTech::g_game_time_inc * DISPLAY_GESTURE_TIME_SCALE;
	Time += seconds;
	Phase += seconds / Duration;
	if (Phase > 1.0f)
	{
		Phase -= 1.0f - DISPLAY_GESTURE_DOT_OVERLAP;
	}
	Phase = fmodf(Phase, 1.0f);
	DrawDot(Phase);
	if (1.0f - DISPLAY_GESTURE_DOT_OVERLAP < Phase)
	{
		DrawDot(Phase - (1.0f - DISPLAY_GESTURE_DOT_OVERLAP));
	}
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

// Draws the spell seed or the leash collar the gesture is for above the picture, with the scene seen through a
// camera of its own.
// BW1W120 0068b7e0 BW1M119 0140e350
void DisplayGesture::DrawSpellSeedOrLeash(SPELL_SEED_TYPE spell_seed, LEASH_TYPE leash)
{
	if (Order == GESTURE_DISPLAY_ORDER_ALTERNATE_SPELL)
	{
		spell_seed = (SPELL_SEED_TYPE)DISPLAY_GESTURE_ALTERNATE_SEED;
	}
	if (DisplayGestureBackgroundEnabled)
	{
		DrawBackground();
	}
	LHPoint sun = LH3DTech::g_sun_light;
	LH3DTech::SetSun(sun);
	LH3DIcon::g_offset_x =
		(BottomRight.x + TopLeft.x) * DISPLAY_GESTURE_HALF - (float)(LH3DTech::g_info_transform.resolution.x / 2);
	LH3DIcon::g_b_activated = true;
	LH3DIcon::g_offset_y = (TopLeft.y - BottomRight.y) * DISPLAY_GESTURE_HALF + TopLeft.y -
	                       (float)(LH3DTech::g_info_transform.resolution.y / 2);

	DisplayGestureSavedPosition = LH3DTech::g_camera.pos;
	DisplayGestureSavedFocus = LH3DTech::g_camera.foc;
	LHPoint cameraPosition(0.0f, DISPLAY_GESTURE_DEPTH * DISPLAY_GESTURE_CAMERA_HEIGHT, 0.0f);
	LHPoint cameraFocus(0.0f, 0.0f, DISPLAY_GESTURE_DEPTH);
	LH3DTech::UpdateCamera(cameraPosition, cameraFocus);

	LHMatrix matrix;
	matrix.SetIdentity();
	matrix.GetPos() = LHPoint(0.0f, 0.0f, DISPLAY_GESTURE_DEPTH);
	uint32_t alpha = (uint8_t)(long)(DisplayGestures::Fade * DISPLAY_GESTURE_ALPHA_SCALE);
	if (leash != LEASH_TYPE_NONE)
	{
		DisplayGestureLeash& slot = DisplayGestureLeashes[leash];
		if (slot.Object == NULL)
		{
			slot.Object = LH3DObject::Create(LH3DObject::STATIC);
			slot.Object->SetMesh(TempleLeash::GetCollarMesh(leash), NULL, NULL);
			slot.Object->SetAnimatedUV(0.0f, leash == LEASH_TYPE_EVIL
												 ? DISPLAY_GESTURE_FIRST_LEASH_UV
												 : (leash - LEASH_TYPE_EVIL) * DISPLAY_GESTURE_LEASH_UV_STEP);
			slot.Spin.SetIdentity();
		}
		float spin = leash * DISPLAY_GESTURE_SPIN_FALLOFF;
		float seconds = LH3DTech::g_game_time_inc * DISPLAY_GESTURE_TIME_SCALE;
		float rate = (spin + 1.0f) * DISPLAY_GESTURE_SPIN_RATE;
		slot.Spin.RotateX((1.0f - spin) * DISPLAY_GESTURE_SPIN_RATE * DISPLAY_GESTURE_SPIN_X_RATE * seconds);
		slot.Spin.RotateY(seconds * rate);
		slot.Spin.RotateZ((1.0f - leash * DISPLAY_GESTURE_SPIN_Z_FALLOFF) * rate * DISPLAY_GESTURE_SPIN_Z_RATE *
		                  seconds);
		matrix.ScaleMatrixOnly(DISPLAY_GESTURE_LEASH_SCALE);
		slot.Object->matrix = matrix;
		slot.Object->scale = DISPLAY_GESTURE_LEASH_SCALE;
		slot.Object->matrix.PreMultiply(slot.Spin);
		slot.Object->color = (alpha << DISPLAY_GESTURE_ALPHA_SHIFT) | DISPLAY_GESTURE_WHITE;
		slot.Object->Draw();
	}
	else if (spell_seed != SPELL_SEED_TYPE_NONE)
	{
		MAGIC_TYPE magic = GSpellSeedInfo::Infos[spell_seed].GetMagicTypeFromPULevel(PowerUp);
		if (DisplayGestureSeeds[magic] == NULL)
		{
			MapCoords coords(LHPoint(0.0f, 0.0f, 0.0f));
			DisplayGestureSeeds[magic] =
				SpellSeedGraphic::Create(coords, spell_seed, GGame::g_game->MyPlayer(), 1.0f, PowerUp);
			DisplayGestureSeeds[magic]->SetAutoUpdate(false);
			DisplayGestureSeeds[magic]->BandScale = DISPLAY_GESTURE_BAND_SCALE;
			DisplayGestureSeeds[magic]->BandAlpha = DISPLAY_GESTURE_BAND_ALPHA;
		}
		SpellSeedGraphic* graphic = DisplayGestureSeeds[magic];
		matrix.ScaleMatrixOnly(DISPLAY_GESTURE_SEED_SCALE);
		graphic->DrawUpdateAtPos(matrix, DISPLAY_GESTURE_SEED_SCALE);
		graphic->DrawSpellGraphic(NULL, true, false, alpha);
	}
	else if (Order == GESTURE_DISPLAY_ORDER_SPELL)
	{
		if (DisplayGestureBibble == NULL)
		{
			DisplayGestureBibble = LH3DObject::Create(LH3DObject::STATIC);
			MaterialProperties properties = {true, true, false, true, true};
			DisplayGestureBibble->SetMesh(GJUtils::GetSharedMesh(DISPLAY_GESTURE_BIBBLE_MESH, properties), NULL, NULL);
			DisplayGestureBibble->SetNeedSorting(true);
			DisplayGestureBibble->SetCastDynamicShadow(false);
			DisplayGestureBibble->SetShadowOnTexture(false);
		}
		matrix.ScaleMatrixOnly(DISPLAY_GESTURE_BIBBLE_SCALE);
		matrix.RotateX(HALF_PI_F);
		DisplayGestureBibble->scale = DISPLAY_GESTURE_BIBBLE_SCALE;
		DisplayGestureBibble->matrix = matrix;
		DisplayGestureBibble->color = (alpha << DISPLAY_GESTURE_ALPHA_SHIFT) | DISPLAY_GESTURE_WHITE;
		DisplayGestureBibble->DrawWithClipping();
	}
	LH3DIcon::g_b_activated = false;
	LH3DTech::SetSun(sun);
	LH3DTech::UpdateCamera(DisplayGestureSavedPosition, DisplayGestureSavedFocus);
}

// The dot fades in and out as it runs along the gesture.
// BW1W120 0068bfc0 BW1M119 inlined
void DisplayGesture::DrawDot(float phase)
{
	float centred = phase * 2.0f - 1.0f;
	float visibility = 1.0f - centred * centred;
	if (visibility > 1.0f)
	{
		visibility = 1.0f;
	}
	uint32_t alpha = FloatToInt(visibility * DisplayGestures::Fade * DISPLAY_GESTURE_ALPHA_SCALE);
	uint32_t fade = ModulateDisplayGestureColour(DotColour & DISPLAY_GESTURE_WHITE, alpha);
	DotSprite->colour = LH3DColor((unsigned long)(fade | (DotColour & ~DISPLAY_GESTURE_WHITE)));
	LHPoint point;
	Gesture->GetPointAtFrac(phase, &point);
	GetScreenPoint(point, &DotSprite->pos);
	DotSprite->Size = DISPLAY_GESTURE_DOT_SIZE;
	DotSprite->Draw();
}

// BW1W120 0068c0e0 BW1M119 inlined
AnimatedGesture::AnimatedGesture()
{
	TotalDistance = 0.0f;
	AspectRatio = 1.0f;
	MaxX = 1.0f;
	MinX = 0.0f;
	MaxZ = 1.0f;
	MinZ = 0.0f;
}

// BW1W120 0068c110 BW1M119 0140e1e0
float AnimatedGestures::RelativeTotalDistance(GESTURE_TYPE type)
{
	return GetGesture(type)->TotalDistance / GetGesture(GESTURE_TYPE_CIRCLE)->TotalDistance;
}

// BW1W120 0068c1d0 BW1M119 0140e130
void AnimatedGesture::GetPointAtFrac(float frac, LHPoint* point)
{
	if (frac >= 1.0f)
	{
		*point = Points.Data[Points.Size - 1];
		return;
	}
	if (frac < 0.0f)
	{
		frac = 0.0f;
	}
	float          position = (float)(Points.Size - 1) * frac;
	long           index = (long)position;
	float          along = position - (float)index;
	const LHPoint& from = Points.Data[index];
	const LHPoint& to = Points.Data[index + 1];
	point->x = (to.x - from.x) * along + from.x;
	point->y = (to.y - from.y) * along + from.y;
	point->z = (to.z - from.z) * along + from.z;
}

// BW1W120 0068c340 BW1M119 0140da40
void AnimatedGesture::LoadFromFile(GESTURE_TYPE type)
{
	if (type == GESTURE_TYPE_NONE)
	{
		return;
	}
	char     path[ANIMATED_GESTURE_PATH_NAME_SIZE];
	uint32_t length = 0;
	for (;;)
	{
		strcpy(path, ANIMATED_GESTURE_PATH_PREFIX);
		strcat(path, LHSPrintf(ANIMATED_GESTURE_PATH_SUFFIX, (int)type));
		LHFileLength(path, &length);
		if (length != 0)
		{
			break;
		}
		if (type == ANIMATED_GESTURE_FALLBACK_TYPE)
		{
			return;
		}
		type = ANIMATED_GESTURE_FALLBACK_TYPE;
	}

	void* data = LH3DMem::Alloc(length);
	LHLoadData(path, data, length, NULL);
	LH3DCamera* camera = LH3DCamera::Create(data, false);
	LH3DMem::Free(data);

	MaxX = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinX = ANIMATED_GESTURE_BOUNDS_LIMIT;
	MaxZ = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinZ = ANIMATED_GESTURE_BOUNDS_LIMIT;
	DistanceIndexedPointArray path_points;
	for (unsigned long i = 0; i < camera->NumKeys; i++)
	{
		const LHPoint& position = camera->Keys[i].Position;
		LHPoint        point((position.x + ANIMATED_GESTURE_PATH_CENTRE) * ANIMATED_GESTURE_PATH_SCALE, position.y,
		                     (ANIMATED_GESTURE_PATH_CENTRE - position.z) * ANIMATED_GESTURE_PATH_SCALE);
		path_points.Add(point);
		MaxX = point.x > MaxX ? point.x : MaxX;
		MinX = point.x < MinX ? point.x : MinX;
		MaxZ = point.z > MaxZ ? point.z : MaxZ;
		MinZ = point.z < MinZ ? point.z : MinZ;
	}
	path_points.CalculateDistances();
	AspectRatio = 1.0f;
	if (MaxZ - MinZ > ANIMATED_GESTURE_MIN_HEIGHT)
	{
		AspectRatio = (MaxX - MinX) / (MaxZ - MinZ);
	}

	unsigned long count = camera->NumKeys;
	float         step = 1.0f / (float)count;
	Points.SetSize(count);
	for (i = 0; i < count; i++)
	{
		path_points.GetPointAtDistance(step * i * path_points.GetTotalDistance(), &Points.Data[i]);
	}
	TotalDistance = path_points.GetTotalDistance();
	camera->Release();
}

// BW1W120 0068c650 BW1M119 0140d950
AnimatedGesture* AnimatedGestures::GetGesture(GESTURE_TYPE type)
{
	if (Gestures[type] == NULL)
	{
		Gestures[type] = NEW(0x7f7) AnimatedGesture();
		Gestures[type]->LoadFromFile(type);
	}
	return Gestures[type];
}
