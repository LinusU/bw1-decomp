#include "PSysModifiers.h" /* For the rule base classes */
#include "PSysRules.h"     /* For class UR_GesturingRecognised */

#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "AnimatedGesture.h"
#include <math.h>
#include <vector>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <Lionhead/LH3DLib/development/LH3DIcon.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DZSorter.h>
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>
#include "CitadelHeart.h"
#include "DisplayGesture.h"
#include "Game.h"
#include "Audio.h"
#include "Camera.h"
#include "ControlHand.h"
#include "GJUtils.h"
#include "GJVnoise.h"
#include "GestureSystem.h"
#include "GestureSystemResult.h"
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include "Utils.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include "Global.h"
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Player.h"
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

#define GESTURING_SPARKLE_PATH_PERIOD 1.0
#define FAKE_GESTURE_SAMPLES          0x50
#define GESTURE_FIT_MAX_PASSES        15
#define GESTURE_FIT_SCALE_STEP        0.75f
#define GESTURE_FIT_MAX_ASPECT        2.0f
#define GESTURE_FIT_MIN_FACING        0.0001f
#define GESTURE_UNIT_CENTRE           0.5f
#define GESTURE_FAR_PLANE_DISTANCE    400.0f

#if defined(VERSION_BW1W130)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 12)
#elif defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + 7)
#endif

// How long a chain gesture atom stays after the gesture stops, in seconds.
#define ZR_CHAIN_GESTURE_FADE_SECONDS   5.0f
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
#define DISPLAY_GESTURE_SIZE             0.035f
#define DISPLAY_GESTURE_GAP              0.005f
#define DISPLAY_GESTURE_MARGIN           0.015f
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
#define DISPLAY_GESTURE_SPRITE_SHEET     ".\\data\\textures\\S_SpriteSheet2.raw"
#define DISPLAY_GESTURE_BIBBLE_MESH      ".\\data\\spells\\meshes\\O_Bibble_up.l3d"
#define DISPLAY_GESTURE_BIBBLE_SCALE     0.1f
#define DISPLAY_GESTURE_ALTERNATE_SEED   22
#define DISPLAY_GESTURE_LEASH_SCALE      0.15f
#define DISPLAY_GESTURE_SEED_SCALE       0.12f
#define DISPLAY_GESTURE_BAND_SCALE       0.5f
#define DISPLAY_GESTURE_BAND_ALPHA       120
#define DISPLAY_GESTURE_LEASH_UV_STEP    0.125f
#define DISPLAY_GESTURE_FIRST_LEASH_UV   0.375f
#define DISPLAY_GESTURE_SPIN_RATE        1.0f
#define DISPLAY_GESTURE_SPIN_X_RATE      0.65823f
#define DISPLAY_GESTURE_SPIN_Z_RATE      0.79543f
#define DISPLAY_GESTURE_SPIN_FALLOFF     0.05f
#define DISPLAY_GESTURE_SPIN_Z_FALLOFF   0.06f

struct GesturePathPoint
{
	LHPoint Point;
	float   Distance;
};

// A path of points that knows how far along it each point lies, so that a point can be found from a fraction.
// BW1W120 00687cb0 BW1M119 inlined
struct GesturePath
{
	long                       Cursor; /* 0x0 */
	GJVector<GesturePathPoint> Entries;
	bool                       Dirty; /* 0x18 */

	GesturePath() : Cursor(0), Dirty(false) {}

	// BW1W120 00687cb0 BW1M119 inlined
	void CalculateDistances();
	// BW1W120 00687c80 BW1M119 inlined
	float GetTotalDistance();
	// BW1W120 00687e60 BW1M119 inlined
	void GetPointAtDistance(float distance, LHPoint* point);
	// BW1W120 00687e30 BW1M119 inlined
	void GetPointAtFraction(float fraction, LHPoint* point);
};
static_assert(sizeof(GesturePath) == 0x1c, "Data type is of wrong size");

void GesturePath::CalculateDistances()
{
	if (Entries.Size != 0)
	{
		Entries.Data[0].Distance = 0.0f;
		for (long i = 1; i < Entries.Size; i++)
		{
			float x = Entries.Data[i].Point.x - Entries.Data[i - 1].Point.x;
			float y = Entries.Data[i].Point.y - Entries.Data[i - 1].Point.y;
			float z = Entries.Data[i].Point.z - Entries.Data[i - 1].Point.z;
			Entries.Data[i].Distance = (float)sqrt((z * z + y * y) + x * x) + Entries.Data[i - 1].Distance;
		}
		Cursor = 0;
		Dirty = false;
	}
}

float GesturePath::GetTotalDistance()
{
	if (Dirty)
	{
		CalculateDistances();
	}
	if (Entries.Size == 0)
	{
		return 0.0f;
	}
	return Entries.Data[Entries.Size - 1].Distance;
}

void GesturePath::GetPointAtDistance(float distance, LHPoint* point)
{
	if (Dirty)
	{
		CalculateDistances();
	}
	if (distance > Entries.Data[Entries.Size - 1].Distance)
	{
		*point = Entries.Data[Entries.Size - 1].Point;
		return;
	}
	if (Entries.Data[Cursor].Distance > distance)
	{
		Cursor = 0;
	}
	if (Entries.Size <= 2)
	{
		*point = Entries.Data[0].Point;
		return;
	}
	while (distance > Entries.Data[Cursor + 1].Distance)
	{
		Cursor++;
	}
	const GesturePathPoint& from = Entries.Data[Cursor];
	const GesturePathPoint& to = Entries.Data[Cursor + 1];
	float                   length = to.Distance - from.Distance;
	if (length == 0.0f)
	{
		*point = from.Point;
		return;
	}
	float fraction = (distance - from.Distance) / length;
	*point = from.Point + (to.Point - from.Point) * fraction;
}

void GesturePath::GetPointAtFraction(float fraction, LHPoint* point)
{
	GetPointAtDistance(fraction * Entries.Data[Entries.Size - 1].Distance, point);
}

struct RecognisedGesture
{
	GesturePath       Points;   /* 0x0 */
	GesturePath       Strokes;  /* 0x1c */
	GInterfaceStatus* Status;   /* 0x38 */
	LHPoint           Position; /* 0x3c */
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

// BW1W120 00d4eac8
GJVector<DisplayGesture*> DisplayGestures::Gestures;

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
static LookingFor DisplayGestureSlots[DISPLAY_GESTURE_SLOT_COUNT];

#define GESTURING_SOUND_SAMPLE            0x24
#define GESTURING_SOUND_PLAY_TYPE         3
#define GESTURING_SHEET_POINT_COUNT       50
#define GESTURING_SHEET_SAMPLE_INTERVAL   0.03f
#define GESTURING_SHEET_POINT_STEP        0.020408163f
#define GESTURING_SPARKLE_LAP_SECONDS     2.0f
#define GESTURING_SPARKLE_FADE_SECONDS    2.0f
#define GESTURING_SPARKLE_ALPHA_SCALE     127.5f
#define GESTURING_SCALE_PER_DISTANCE      0.01f
#define GESTURING_PULSE_START_AGE         2.4f
#define GESTURING_PULSE_DURATION          2.1f
#define GESTURING_SPARKLE_PHASE_OFFSET    0.3f
#define GESTURING_WIGGLE_Y_PHASE_OFFSET   0.7f
#define GESTURING_COLOUR_BYTE_SCALE_SHIFT 8

AnimatedGesture* AnimatedGestures::Gestures[GESTURE_TYPE_LAST];

LHRegionF UR_GesturingRecognised::TransformedRegion;

// BW1W120 00d4eb28 BW1M119 01b428b0
static GJDoubleLinkList<UR_GesturingRecognised::AtomData> GesturingRecognisedList;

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
void UR_GesturingRecognised::OnClearMap()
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
void UR_GesturingRecognised::AtomData::Draw()
{
	float time = GGame::g_game->Paused ? 0.0f : LH3DTech::g_game_time_inc * DISPLAY_GESTURE_TIME_SCALE;
	Sheet.Update(time);
	Sheet.Material = GlobalTextures::GetLightSheetMaterial();
	if (LH3DRender::g_started_frame)
	{
		LH3DRender::g_zsorter->NewZObject(&Sheet, (LH3DZSorter::DrawCallback)&LightSheet::Draw,
		                                  LH3DTech::GetValueForZSorter(Sheet.Centre), 0);
	}
}

void UR_GesturingRecognised::AtomData::DrawLightSheets()
{
	for (AtomData* data = GesturingRecognisedList.First; data != NULL; data = data->Next)
		data->Draw();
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

ZR_ChainGesture::ParentCollectionData::ParentCollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier), Active(false)
{
}

// Whether this data belongs to the gesture the local player is drawing, which the original tells by whether the
// gesture's status object is the local interface's.
// BW1W120 006882f0 BW1M119 inlined
static GInterfaceStatus* GetLocalGestureStatus(const UR_GesturingRecognised::AtomData* data)
{
	if (data->Gesture == NULL)
	{
		return NULL;
	}
	GInterface* gameInterface = GGame::g_game->MyInterface();
	if (data->Gesture->Status != gameInterface->status)
	{
		return NULL;
	}
	return data->Gesture->Status;
}

// BW1W120 00688140 BW1M119 inlined
UR_GesturingRecognised::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Previous(NULL), Next(NULL), SheetInitialised(false), Gesture(NULL), Order(NULL),
	  OrderCount(0), Scale(1.0f), Initialised(false)
{
	Next = GesturingRecognisedList.First;
	Previous = NULL;
	if (GesturingRecognisedList.First != NULL)
	{
		GesturingRecognisedList.First->Previous = this;
	}
	GesturingRecognisedList.First = this;
	GesturingRecognisedList.Count++;
}

// BW1W120 00688200 BW1M119 014129f0
UR_GesturingRecognised::AtomData::~AtomData()
{
	GInterfaceStatus* status = GetLocalGestureStatus(this);
	if (status != NULL)
	{
		LH3DComplexObject* shadow = status->GetInterface()->GetRenderHand()->DynamicShadow;
		if (shadow != NULL)
		{
			shadow->SetColorSpecular(0, *(unsigned long*)&shadow->specular);
		}
	}
	if (SheetInitialised)
	{
		Sheet.Close();
	}
	if (Gesture != NULL)
	{
		delete Gesture;
		Gesture = NULL;
	}
	if (Previous != NULL)
	{
		Previous->Next = Next;
	}
	else
	{
		GesturingRecognisedList.First = Next;
	}
	if (Next != NULL)
	{
		Next->Previous = Previous;
	}
	GesturingRecognisedList.Count--;
	Next = NULL;
	Previous = NULL;
	delete[] (char*)Order;
}

// The gesture's atoms are moved from the points the player drew to the points of the symbol the game recognised.
// BW1W120 00688910 BW1M119 014116b0
void UR_GesturingRecognised::ModifySubCollection(AtomCollection* collection, AtomData* data) const
{
	RecognisedGesture* gesture = data->Gesture;
	if (!data->Initialised)
	{
		data->StartAge = collection->GetAge();
		gesture->Strokes.CalculateDistances();
		data->Initialised = true;
		collection->Alpha = (uint8_t)CollectionAlphaInit;
		data->Scale = gesture->Strokes.GetTotalDistance() * GESTURING_SCALE_PER_DISTANCE;

		// Lift the points towards the camera, so the symbol is not hidden by the ground.
		gesture->Strokes.Dirty = true;
		for (long i0 = 0; i0 < gesture->Strokes.Entries.Size; i0++)
		{
			LHPoint& point = gesture->Strokes.Entries.Data[i0].Point;
			float    dx = LH3DTech::g_camera.pos.x - point.x;
			float    dy = LH3DTech::g_camera.pos.y - point.y;
			float    dz = LH3DTech::g_camera.pos.z - point.z;
			float    length;
			if (dx == 0.0f && dy == 0.0f && dz == 0.0f)
			{
				length = 0.0f;
			}
			else
			{
				length = (float)sqrt(dx * dx + dy * dy + dz * dz);
				float inverse = 1.0f / length;
				dx *= inverse;
				dy *= inverse;
				dz *= inverse;
			}
			if (dy > 0.0f)
			{
				float lift = data->Scale / dy;
				float limit = length * 0.5f;
				if (!(lift <= limit))
				{
					lift = limit;
				}
				point.x += dx * lift;
				point.y += dy * lift;
				point.z += dz * lift;
			}
		}
		gesture->Points.CalculateDistances();
		gesture->Strokes.CalculateDistances();

		ParticleBaseChainCreator* chainCreator = NULL;
		if (SpriteCreator->IsParticleBaseChainCreator())
		{
			chainCreator = SpriteCreator->IsParticleBaseChainCreator();
			collection->ParticleChain = chainCreator->CreateChain(NumAtoms);
		}
		data->Colour = gesture->Status->GetPlayer()->GetPlayerColour();
		uint32_t colourRgb = data->Colour & 0xffffff;
		for (long i1 = 0; i1 < NumAtoms; i1++)
		{
			AtomCore* atom = AtomCore::Create();
			collection->InitNewAtom(atom, -1);
			if (chainCreator != NULL)
			{
				atom->Particle = chainCreator->CreateChainParticle(atom, collection->ParticleChain, i1);
			}
			else
			{
				atom->Particle = SpriteCreator->CreateParticle(atom);
			}
			uint32_t* colour = (uint32_t*)&atom->Colour;
			*colour = (*colour & 0xff000000) | colourRgb;
			atom->BaseScale *= data->Scale;
		}
		if (collection->ParentAtom != NULL)
		{
			collection->ParentAtom->Scale *= data->Scale;
		}

		// The bounding box of the symbol.
		const GesturePathPoint* strokes = gesture->Strokes.Entries.Data;
		data->Min = strokes[0].Point;
		data->Max = strokes[0].Point;
		for (long i2 = 0; i2 < gesture->Strokes.Entries.Size; i2++)
		{
			const LHPoint& p = strokes[i2].Point;
			data->Min.x = p.x <= data->Min.x ? p.x : data->Min.x;
			data->Max.x = p.x <= data->Max.x ? data->Max.x : p.x;
			data->Min.y = p.y <= data->Min.y ? p.y : data->Min.y;
			data->Max.y = p.y <= data->Max.y ? data->Max.y : p.y;
			data->Min.z = p.z <= data->Min.z ? p.z : data->Min.z;
			data->Max.z = p.z <= data->Max.z ? data->Max.z : p.z;
		}

		// The atoms take their turn along the symbol in a shuffled order.
		if (data->OrderCount != 0)
		{
			delete[] (char*)data->Order;
			data->Order = NULL;
			data->OrderCount = 0;
		}
		data->OrderCount = NumAtoms;
		if (NumAtoms != 0)
		{
			data->Order = (long*)new char[NumAtoms * sizeof(long)];
		}
		if (data->Order == NULL)
		{
			data->OrderCount = 0;
		}
		for (long i3 = 0; i3 < NumAtoms; i3++)
		{
			data->Order[i3] = i3;
		}
		for (long i4 = 0; i4 < NumAtoms * 2; i4++)
		{
			long a = PSysManager::PSysRand(NumAtoms);
			long b = PSysManager::PSysRand(NumAtoms);
			long swap = data->Order[a];
			data->Order[a] = data->Order[b];
			data->Order[b] = swap;
		}
	}

	float age = collection->GetAge() - data->StartAge;
	if (!(age <= TimeToIdeal))
	{
		age = TimeToIdeal;
	}
	float progress = age / TimeToIdeal;
	float eased = (progress + progress);
	eased = (3.0f - eased) * progress * progress;
	eased = (eased - progress) * InterpGain + progress;
	float extentX = data->Max.x - data->Min.x;
	float extentZ = data->Max.z - data->Min.z;
	float pulse = ((float)cos(collection->GetAge() * WigglePhaseSpeed) + 1.0f) * 0.5f;
	float fade = progress * MaxAlpha;

	float sinceDispersal = collection->GetAge() - DispersalTime;
	if (!(sinceDispersal < 0.0f))
	{
		float shrink = 1.0f - sinceDispersal / ShrinkTimeAfterDispersal;
		if (shrink <= 0.0f)
		{
			shrink = 0.0f;
		}
		else if (!(shrink < 1.0f))
		{
			shrink = 1.0f;
		}
		pulse *= shrink;
	}

	float pulseAge = collection->GetAge() - GESTURING_PULSE_START_AGE;
	if (pulseAge > 0.0f)
	{
		float ratio = 1.0f - pulseAge / GESTURING_PULSE_DURATION;
		if (ratio <= 0.0f)
		{
			ratio = 0.0f;
		}
		else if (!(ratio < 1.0f))
		{
			ratio = 1.0f;
		}
		collection->Alpha = (uint8_t)(long)(CollectionAlphaPulse * ratio);
		GInterfaceStatus* status = GetLocalGestureStatus(data);
		if (status != NULL)
		{
			LH3DComplexObject* shadow = status->GetInterface()->GetRenderHand()->DynamicShadow;
			if (shadow != NULL)
			{
				float handFade = 1.0f - pulseAge / HandPulseDuration;
				if (handFade <= 0.0f)
				{
					handFade = 0.0f;
				}
				else if (!(handFade < 1.0f))
				{
					handFade = 1.0f;
				}
				long     scale = (long)(handFade * 255.0f);
				uint32_t colour = 0;
				for (int shift = 0; shift < 32; shift += 8)
				{
					colour |= ((((data->Colour >> shift) & 0xff) * scale) >> GESTURING_COLOUR_BYTE_SCALE_SHIFT)
					          << shift;
				}
				shadow->SetColorSpecular(colour, *(unsigned long*)&shadow->specular);
			}
		}
	}

	float step = 1.0f / ((float)collection->Atoms.Count - 1.0f);
	long  index = 0;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next, index++)
	{
		float fraction = (float)index * step;

		// Atoms near either end of the symbol are the most visible.
		float ramp = 0.0f;
		if (fraction < progress)
		{
			ramp = fade - fade * (fraction / progress);
		}
		float remaining = 1.0f - fraction;
		float tail = 0.0f;
		if (remaining < progress)
		{
			tail = fade - fade * (remaining / progress);
		}
		float alpha = tail + ramp;
		if (alpha <= 0.0f)
		{
			alpha = 0.0f;
		}
		else if (!(alpha < 255.0f))
		{
			alpha = 255.0f;
		}
		*(uint32_t*)&atom->Colour = (*(uint32_t*)&atom->Colour & 0xffffff) | ((uint32_t)(long)alpha << 24);

		LHPoint position;
		if (DoTransition)
		{
			LHPoint drawn;
			LHPoint symbol;
			gesture->Points.GetPointAtFraction(fraction, &drawn);
			gesture->Strokes.GetPointAtFraction(fraction, &symbol);
			position.x = drawn.x + (symbol.x - drawn.x) * eased;
			position.y = drawn.y + (symbol.y - drawn.y) * eased;
			position.z = drawn.z + (symbol.z - drawn.z) * eased;
		}
		else if (GoToIdeal)
		{
			gesture->Strokes.GetPointAtFraction(fraction, &position);
		}
		else
		{
			gesture->Points.GetPointAtFraction(fraction, &position);
		}

		float turn = (float)data->Order[index] * step;
		float time = collection->GetAge() * WiggleSpeed;
		float wiggleX = Noise::VSNoise1To1(time + turn * WiggleFreq) * extentX * WiggleMag;
		float wiggleZ =
			Noise::VSNoise1To1(time + (turn + GESTURING_SPARKLE_PHASE_OFFSET) * WiggleFreq) * extentZ * WiggleMag;
		float wiggleY = (Noise::VSNoise1To1(time + (turn + GESTURING_WIGGLE_Y_PHASE_OFFSET) * WiggleFreq) + 1.0f) *
		                0.5f * WiggleMagY * extentZ;
		position.x += wiggleX * pulse;
		position.y += wiggleY * pulse;
		position.z += wiggleZ * pulse;

		atom->Velocity.x = (position.x - atom->LocalPos.x) * PSysManager::OneOverTimeStep;
		atom->Velocity.y = (position.y - atom->LocalPos.y) * PSysManager::OneOverTimeStep;
		atom->Velocity.z = (position.z - atom->LocalPos.z) * PSysManager::OneOverTimeStep;
		atom->LocalPos = position;
	}
}

static void SetGesturePathSize(GesturePath& path, long size)
{
	path.Entries.Data = (GesturePathPoint*)new char[size * sizeof(GesturePathPoint)];
	path.Entries.Capacity = size;
	path.Entries.Size = size;
}

void UR_GesturingRecognised::FakeGestureOnLandscape(GESTURE_TYPE gesture, const LHPoint& pos, float scale,
                                                    GInterfaceStatus* status)
{
	if (gesture == GESTURE_TYPE_NONE)
	{
		return;
	}
	AnimatedGesture* animated = AnimatedGestures::GetGesture(gesture);
	long             count = animated->Points.Size;
	GJArray<LHPoint> landscape;
	landscape.SetSize(count);
	for (long p = 0; p < count; p++)
	{
		LHPoint point = animated->Points.Data[p];
		point.x = point.x * scale + pos.x;
		point.y = point.y * scale + pos.y;
		point.z = point.z * scale + pos.z;
		point.y = LH3DIsland::GetAltitude(LH3DMapCoords(point.x, point.z));
		landscape.Data[p] = point;
	}
	RecognisedGesture* recognised = NEW(624) RecognisedGesture;
	if (recognised != NULL)
	{
		if (status == NULL)
		{
			status = GGame::g_game->MyInterface()->GetStatus();
		}
		recognised->Status = status;
		recognised->Position = pos;
	}
	recognised->Points.Dirty = true;
	recognised->Strokes.Dirty = true;
	SetGesturePathSize(recognised->Strokes, FAKE_GESTURE_SAMPLES);
	SetGesturePathSize(recognised->Points, FAKE_GESTURE_SAMPLES);
	float step = 1.0f / (float)(recognised->Strokes.Entries.Size - 1);
	for (long i = 0; i < recognised->Strokes.Entries.Size; i++)
	{
		LHPoint& stroke = recognised->Strokes.Entries.Data[i].Point;
		float    fraction = (float)i * step;
		if (fraction == 1.0f)
		{
			stroke = landscape.Data[count - 1];
		}
		else
		{
			float position = fraction * (float)(count - 1);
			long  index = (long)position;
			float along = position - (float)index;
			stroke = landscape.Data[index] + (landscape.Data[index + 1] - landscape.Data[index]) * along;
		}
		recognised->Points.Entries.Data[i].Point = stroke;
	}
	RecognisedGestures.PushBack(recognised);
}

// The point of the gesture's unit square, laid over the region the player drew in, that lies on the landscape under
// the screen position it falls on.
static void GetLandscapePointFromRegion(const LHRegionF* region, const LHPoint* point, LHPoint* landscape_point)
{
	LHCoord screen;
	screen.x = (long)((region->end.x - region->start.x + 1.0f) * point->x + region->start.x);
	screen.y = (long)((region->end.y - region->start.y + 1.0f) * point->z + region->start.y);
	if (LH3DIsland::RayCastFrom2DPoint(screen, &landscape_point->x, &landscape_point->z, false, 0.0f))
	{
		landscape_point->y = LH3DIsland::GetAltitude(LH3DMapCoords(landscape_point->x, landscape_point->z));
	}
	else
	{
		GUtils::SetPointFromScreenPointAndDistance(&screen, GESTURE_FAR_PLANE_DISTANCE, landscape_point);
	}
}

void UR_GesturingRecognised::CopyRecSystemDataToPSys()
{
	GestureSystem* system = GGame::g_game->gesture_system;
	if (system->PointCount < 2)
	{
		return;
	}
	long i;
	long start;
	long end;
	system->CalculateGestureOffsets(GGame::g_game->gesture_system_result, &start, &end);
	GESTURE_TYPE type = (GESTURE_TYPE)GGame::g_game->gesture_system_result->Gesture;
	if (type == GESTURE_TYPE_NONE)
	{
		return;
	}

	GJVector<LHPoint> drawn;
	drawn.Grow(GESTURE_SYSTEM_MAX_SAMPLES);
	drawn.SetSize(0);
	GJVector<LHPoint> landscape;
	landscape.Grow(GESTURE_SYSTEM_MAX_SAMPLES);
	landscape.SetSize(0);

	system->CalculateTransformedRegion(&TransformedRegion, start, end);
	for (i = 0; i < system->PointCount; i++)
	{
		LHPoint* point = system->GetWorldPoint(i);
		if (point != NULL && (fabs(point->x) > GESTURE_POSITION_EPSILON || fabs(point->y) > GESTURE_POSITION_EPSILON ||
		                      fabs(point->z) > GESTURE_POSITION_EPSILON))
		{
			drawn.PushBack(*point);
		}
	}
	if (drawn.Size < 2)
	{
		return;
	}

	AnimatedGesture* animated = AnimatedGestures::GetGesture(type);
	animated->GetUnitSquareRegion(&TransformedRegion);

	LHPoint focus;
	GGame::g_game->GetCamera()->GetFocusVector(focus);
	focus.y = 0.0f;
	if (focus.x * focus.x + focus.z * focus.z < GESTURE_FIT_MIN_FACING)
	{
		focus = LHPoint(1.0f, 0.0f, 0.0f);
	}
	float   inverseLength = InverseSquareRoot(focus.x * focus.x + focus.y * focus.y + focus.z * focus.z);
	LHPoint forward(focus.x * inverseLength, focus.y * inverseLength, focus.z * inverseLength);
	LHPoint right(forward.z, 0.0f, -forward.x);

	float scale = 1.0f;
	long  pass = 0;
	float aspect;
	do
	{
		pass++;
		landscape.SetSize(0);
		aspect = 1.0f;
		long count = animated->Points.Size;
		for (i = 0; i < count; i++)
		{
			LHPoint point = animated->Points.Data[i];
			point.z = (point.z - GESTURE_UNIT_CENTRE) * scale + GESTURE_UNIT_CENTRE;
			LHPoint onLandscape;
			GetLandscapePointFromRegion(&TransformedRegion, &point, &onLandscape);
			landscape.PushBack(onLandscape);
		}

		float minRight = ANIMATED_GESTURE_BOUNDS_LIMIT;
		float maxRight = -ANIMATED_GESTURE_BOUNDS_LIMIT;
		float minForward = ANIMATED_GESTURE_BOUNDS_LIMIT;
		float maxForward = -ANIMATED_GESTURE_BOUNDS_LIMIT;
		for (i = 0; i < landscape.Size; i++)
		{
			const LHPoint& point = landscape.Data[i];
			float          across = right.x * point.x + right.z * point.z;
			float          along = forward.z * point.z + forward.x * point.x + forward.y * point.y;
			if (across < minRight)
			{
				minRight = across;
			}
			if (across > maxRight)
			{
				maxRight = across;
			}
			if (along < minForward)
			{
				minForward = along;
			}
			if (along > maxForward)
			{
				maxForward = along;
			}
		}
		float width = (float)fabs(maxRight - minRight);
		if (width > 0.0f)
		{
			aspect = (float)fabs(maxForward - minForward) / width;
		}
		scale *= GESTURE_FIT_SCALE_STEP;
	} while (pass < GESTURE_FIT_MAX_PASSES && aspect > GESTURE_FIT_MAX_ASPECT);

	RecognisedGesture* recognised = NEW(802) RecognisedGesture;
	if (recognised != NULL)
	{
		GInterfaceStatus* status = GGame::g_game->MyInterface()->status;
		recognised->Status = status;
		recognised->Position = status->ReportedHandPos;
	}
	recognised->Points.Dirty = true;
	recognised->Strokes.Dirty = true;
	recognised->Points.Entries.SetSize(drawn.Size);
	for (i = 0; i < drawn.Size; i++)
	{
		recognised->Points.Entries.Data[i].Point = drawn.Data[i];
	}
	recognised->Strokes.Entries.SetSize(recognised->Points.Entries.Size);
	float step = 1.0f / ((float)recognised->Strokes.Entries.Size - 1.0f);
	for (i = 0; i < recognised->Strokes.Entries.Size; i++)
	{
		LHPoint& stroke = recognised->Strokes.Entries.Data[i].Point;
		float    fraction = (float)i * step;
		if (fraction == 1.0f)
		{
			stroke = landscape.Data[landscape.Size - 1];
		}
		else
		{
			float position = fraction * ((float)landscape.Size - 1.0f);
			long  index = (long)position;
			float remainder = position - (float)index;
			stroke = landscape.Data[index] + (landscape.Data[index + 1] - landscape.Data[index]) * remainder;
		}
	}
	RecognisedGestures.PushBack(recognised);
}

// BW1W120 006884f0 BW1M119 0107ef00
bool UR_GesturingRecognised::ModifyAtomCollection(AtomCollection* collection) const
{
	if (RecognisedGestures.Size > 0)
	{
		if (PCreator == NULL)
		{
			return false;
		}
		AtomCore* created = AtomCore::Create();
		collection->InitNewAtom(created, NextGroups);
		AtomData* data;
		created->GetModifierData(this, data);
		data->Gesture = RecognisedGestures.Data[RecognisedGestures.Size - 1];
		RecognisedGestures.Size--;
		created->Particle = PCreator->CreateParticle(created);
		if (GetLocalGestureStatus(data) != NULL)
		{
			GAudio* audio = GGlobal::Global.audio;
			audio->PlaySoundEffect(NULL, GESTURING_SOUND_SAMPLE, GESTURING_SOUND_PLAY_TYPE, 0, false, false,
			                       AUDIO_SFX_BANK_TYPE_IN_GAME);
		}
		else
		{
			GAudio*              audio = GGlobal::Global.audio;
			LH_SamplePlayOptions options;
			options.Bank = audio->GetBank(AUDIO_SFX_BANK_TYPE_IN_GAME);
			options.Positional = true;
			options.Follow = false;
			options.AttachedObject = (Base*)data;
			options.SampleNumber = GESTURING_SOUND_SAMPLE;
			options.XPos = data->Gesture->Position.x;
			options.YPos = data->Gesture->Position.y;
			options.ZPos = data->Gesture->Position.z;
			audio->PlaySoundEffect(&options);
		}
	}

	AtomCore* next;
	AtomCore* old;
	for (old = collection->Atoms.First; old != NULL; old = next)
	{
		next = old->Next;
		if (!(old->GetAtomAge() <= DieAge))
		{
			collection->DeleteFromAtomList(old);
		}
	}

	AtomCore* atom;
	for (atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		AtomData* data;
		atom->GetModifierData(this, data);
		for (AtomCollection* sub = atom->SubCollections.First; sub != NULL; sub = sub->Next)
		{
			if (sub->Group == SparkleGroup && data->Initialised)
			{
				float along = (float)fmod(atom->GetAtomAge() / GESTURING_SPARKLE_LAP_SECONDS, 1.0);
				data->Gesture->Strokes.GetPointAtFraction(along, &atom->LocalPos);
				float remaining = DieAge - atom->GetAtomAge();
				if (remaining < GESTURING_SPARKLE_FADE_SECONDS)
				{
					float scaled = remaining * GESTURING_SPARKLE_ALPHA_SCALE;
					if (scaled <= 0.0f)
					{
						scaled = 0.0f;
					}
					else if (!(scaled < 255.0f))
					{
						scaled = 255.0f;
					}
					uint8_t alpha = (uint8_t)(long)scaled;
					*(uint32_t*)&atom->Colour = (*(uint32_t*)&atom->Colour & 0xffffff) | ((uint32_t)alpha << 24);
					sub->Alpha = alpha;
				}
			}
			else
			{
				ModifySubCollection(sub, data);
			}
		}

		if (!data->SheetInitialised)
		{
			data->SheetInitialised = true;
			data->Sheet.Init(GESTURING_SHEET_POINT_COUNT);
			for (long p = 0; p < GESTURING_SHEET_POINT_COUNT; p++)
			{
				LHPoint point;
				data->Gesture->Strokes.GetPointAtFraction((float)p * GESTURING_SHEET_POINT_STEP, &point);
				data->Sheet.Points[p] = point;
			}
			data->Sheet.Colour = data->Colour & 0xffffff;
			data->Sheet.WaveHeight = data->Scale * LightSheetHeightScale;
			data->Sheet.SampleInterval = GESTURING_SHEET_SAMPLE_INTERVAL;
		}
		float dying = atom->GetAtomAge() / LightSheetDieAge;
		if (dying <= 0.0f)
		{
			dying = 0.0f;
		}
		else if (!(dying < 1.0f))
		{
			dying = 1.0f;
		}
		float swing = dying + dying - 1.0f;
		data->Sheet.PulseLevel = 1.0f - swing * swing;
	}
	return true;
}

// BW1W120 0068a290 BW1M119 inlined
ZR_ChainGesture::AtomData::AtomData(const AtomCollectionModifier* modifier)
	: BaseAtomModifierData(modifier), Progress(0.0f), LinksEmitted(0.0f), Mode(1), FirstUpdate(true)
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
	bool          wasActive = parent->Active;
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

void ZR_ChainGesture::ModifySubCollection(AtomData* data, AtomCollection* collection, const LHPoint& pos) const
{
	if (collection->Atoms.Count == 0)
	{
		return;
	}
	if (data->FirstUpdate)
	{
		data->LinkPosition = pos;
		data->LastPosition = pos;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			atom->LocalPos = pos;
			atom->Scale = 0.0f;
		}
	}
	float initialScale = AdjustInitialScale != NULL ? AdjustInitialScale->GetValue() : 1.0f;

	float previousProgress = data->Progress;
	float maxMoved = (float)collection->Atoms.Count / DieAge * PSysManager::TimeStep;
	float moved;
	if (data->LinksEmitted == 0.0f)
	{
		moved = 1.0f;
	}
	else
	{
		float x = data->LinkPosition.x - pos.x;
		float y = data->LinkPosition.y - pos.y;
		float z = data->LinkPosition.z - pos.z;
		moved = (float)sqrt(z * z + y * y + x * x) / MinEmitDist;
	}
	if (maxMoved <= moved)
	{
		moved = maxMoved;
	}
	if (!data->Mode)
	{
		moved = 0.0f;
	}
	data->Progress = moved + data->Progress;
	float progress = data->Progress;

	while (progress - 1.0f > data->LinksEmitted)
	{
		data->LinksEmitted += 1.0f;

		LHPoint previousPos;
		float   previousAge;
		float   previousScale;
		long    index = 0;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			LHPoint atomPos = atom->LocalPos;
			float   atomAge = atom->GetAtomAge();
			float   atomScale = atom->BaseScale;
			if (index != 0)
			{
				atom->LocalPos = previousPos;
				atom->SetAtomAge(previousAge);
				atom->BaseScale = previousScale;
			}
			previousPos = atomPos;
			previousAge = atomAge;
			previousScale = atomScale;
			index++;
		}

		AtomCore* first = collection->Atoms.First;
		if (first == NULL)
		{
			return;
		}
		LHPoint newPos;
		if (progress == previousProgress)
		{
			newPos = pos;
		}
		else
		{
			float fraction = (data->LinksEmitted - previousProgress) / (progress - previousProgress);
			newPos = data->LastPosition + (pos - data->LastPosition) * fraction;
			first->SetAtomAge(PSysManager::TimeStep * fraction);
		}
		first->LocalPos = newPos;
		data->LinkPosition = newPos;
		first->BaseScale = initialScale;
		first->Scale = 1.0f;
	}
	data->FirstUpdate = false;
	data->LastPosition = pos;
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
#if defined(BW1_NATIVE)
	long i;
	for (i = 0; i < DISPLAY_GESTURE_SLOT_COUNT; i++)
#else
	for (long i = 0; i < DISPLAY_GESTURE_SLOT_COUNT; i++)
#endif
	{
		DisplayGestureSlots[i].Order = GESTURE_DISPLAY_ORDER_NONE;
		DisplayGestureSlots[i].SpellSeedType = SPELL_SEED_TYPE_NONE;
		DisplayGestureSlots[i].LeashType = LEASH_TYPE_NONE;
		DisplayGestureSlots[i].PowerUpType = POWER_UP_TYPE_NONE;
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
	if (memcmp(DisplayGestureSlots, looking_for.Gestures, sizeof(DisplayGestureSlots)) == 0)
	{
		return;
	}
	ClearGestures();
	memcpy(DisplayGestureSlots, looking_for.Gestures, sizeof(DisplayGestureSlots));
	for (long type = 0; type < GESTURE_TYPE_LAST; type++)
	{
		const LookingFor& entry = looking_for.Gestures[type];
		if (entry.Order != GESTURE_DISPLAY_ORDER_NONE)
		{
			long position = 0;
			while (position < Gestures.Size && Gestures.Data[position]->Order > entry.Order)
			{
				position++;
			}
			DisplayGesture* gesture = NEW(0x510) DisplayGesture();
			gesture->Init(position, (GESTURE_TYPE)type, entry.Order, entry.SpellSeedType, entry.PowerUpType,
			              entry.LeashType);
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
	float width = LHSys.screen.width;
	float height = LHSys.screen.height;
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
	if (Order == GESTURE_DISPLAY_ORDER_SECOND_SPELL_SELECTION)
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

AnimatedGesture::AnimatedGesture()
{
	TotalDistance = 0.0f;
	AspectRatio = 1.0f;
	MaxZ = 1.0f;
	MaxX = 1.0f;
	MinZ = 0.0f;
	MinX = 0.0f;
}

float AnimatedGesture::GetTotalDistance() const
{
	return TotalDistance;
}

float AnimatedGestures::RelativeTotalDistance(GESTURE_TYPE type)
{
	return GetGesture(type)->GetTotalDistance() / GetGesture(GESTURE_TYPE_CIRCLE)->GetTotalDistance();
}

void AnimatedGesture::GetUnitSquareRegion(LHRegionF* region)
{
	float centreX = (region->start.x + region->end.x) * 0.5f;
	float halfWidth = (region->end.x - region->start.x) * 0.5f;
	float centreZ = (region->end.y + region->start.y) * 0.5f;
	float scaleZ = (region->end.y - region->start.y) * 0.5f / (MaxZ - MinZ);
	float scaleX = halfWidth / (MaxX - MinX);
	region->start.x = centreX - scaleX;
	region->start.y = centreZ - scaleZ;
	region->end.x = centreX + scaleX;
	region->end.y = centreZ + scaleZ;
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
	LH3DCamera* camera = LH3DCamera::Create(data);
	LH3DMem::Free(data);

	MaxX = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinX = ANIMATED_GESTURE_BOUNDS_LIMIT;
	MaxZ = -ANIMATED_GESTURE_BOUNDS_LIMIT;
	MinZ = ANIMATED_GESTURE_BOUNDS_LIMIT;
	DistanceIndexedPointArray path_points;
#if defined(BW1_NATIVE)
	unsigned long i;
	for (i = 0; i < camera->NumKeys; i++)
#else
	for (unsigned long i = 0; i < camera->NumKeys; i++)
#endif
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

AnimatedGesture* AnimatedGestures::GetGesture(GESTURE_TYPE type)
{
	if (Gestures[type] == NULL)
	{
		Gestures[type] = NEW(2039) AnimatedGesture();
		Gestures[type]->LoadFromFile(type);
	}
	return Gestures[type];
}
