// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the unit's functions that upstream has not recovered: the intro cinematic.
#include <Black/DeadTree.h>
#include <Black/Creature.h>
#include <Black/Intro.h>
#include <Black/JCMisc.h>
#include <Black/Map.h>
#include <Black/MapCoords.h>
#include <Black/Object.h>
#include <Black/Tree.h>
#include <Black/PlayerSymbol.h>
#include <Lionhead/LH3DLib/development/CheveauxDeFeu.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DColor.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/ExtraBone.h>
#include <Lionhead/LH3DLib/development/LH3DDynamicShadow.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <Lionhead/LH3DLib/development/SmokyStuff.h>

#include <chlasm/AllMeshes.h>
#include <chlasm/ScriptEnumstwo.h>
#include <chlasm/ScriptSfxEnum.h>

#include <Lionhead/LHLib/ver5.0/LHWin.h>
#include <Lionhead/LH3DLib/development/TShadowInfo.h>
#include <chlasm/LHSample.h>
#include <Black/Audio.h>
#include <Black/Global.h>

// BW1W120 00d19c34 BW1M119 null
bool32_t IntroActive;

// BW1W120 00d19cb4 BW1M119 null
PetitNavire* PetitNavire::Current;

// BW1W120 00d19c38
LH3DTexture* PlayerSymbol::TattooTexture;
// BW1W120 00d19c3c
LH3DTexture* PlayerSymbol::SymbolsTexture;

#define INTRO_FIRE_BALL_LINE         1023
#define INTRO_HAND_ANGLE             (-QUARTER_PI_F - 15.0f * DEGREES_TO_RADIANS)
#define INTRO_HAND_SCALE             0.008f
#define INTRO_HAND_ARRIVAL_ANGLE     PI_F
#define INTRO_HAND_GRABBED_TIME      2379
#define INTRO_KIDDOS_RELEASE_TIME    1817
#define INTRO_KIDDOS_HEIGHT_OFFSET   0.65f
#define INTRO_FIRE_BALL_RENDER_MODE  LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ
#define INTRO_FIRE_BALL_DIRECTION_Y  (-0.24f)
#define PETIT_NAVIRE_SAILING_LINE    1099
#define PETIT_NAVIRE_TITANIC_LINE    1199
#define PETIT_NAVIRE_ARRIVAL_DELAY   3000
#define PETIT_NAVIRE_SCENE_OVERLAP   400
#define PETIT_NAVIRE_TITANIC_TIME    60000
#define PETIT_NAVIRE_SAILORS_SETTLE  850
#define PETIT_NAVIRE_SAILORS         5
#define PETIT_NAVIRE_SAILOR_SPACING  3.0f
#define PETIT_NAVIRE_SAILOR_DEPTH    10.0f
#define PETIT_NAVIRE_WAKE_PERIOD     6000
#define PETIT_NAVIRE_WAKE_FRAME      0x31
#define PETIT_NAVIRE_WAKE_ANGLE      (5.0f * QUARTER_PI_F)
#define PETIT_NAVIRE_WAKE_LENGTH     100.0f
#define PETIT_NAVIRE_WAKE_START      (-15.0f)
#define PETIT_NAVIRE_WAKE_HEIGHT     0.2f
#define PETIT_NAVIRE_WAKE_MIN_SIZE   10.0f
#define PETIT_NAVIRE_WAKE_GROWTH     30.0f
#define PETIT_NAVIRE_WAKE_ASPECT     0.5f
#define PETIT_NAVIRE_WAKE_FADE_START 0.0f
#define PETIT_NAVIRE_WAKE_MIN_FADE   0.2f
#define PETIT_NAVIRE_WAKE_SPEED      0.005f
#define PETIT_NAVIRE_SMOKE_PERIOD    200
#define PETIT_NAVIRE_SMOKE_PUFFS     2
#define PETIT_NAVIRE_WATER_COLOR     0xff303070
#define PETIT_NAVIRE_COW_ANIM_OFFSET 1255
#define PETIT_NAVIRE_PASSENGERS_LAG  500
#define PETIT_NAVIRE_SWING_LAG       2345

namespace
{
enum
{
	INTRO_STATE_NONE = -1,
	INTRO_STATE_FIRE_BALL = 0,
	INTRO_STATE_HAND_WITH_KID = 4,
	INTRO_STATE_HAND_ARRIVES = 12,
};

// What the smoke of the boat looks like before and after it has gone past the sandbank.
enum PETIT_NAVIRE_SMOKE_TIME
{
	PETIT_NAVIRE_SMOKE_BLUE_FROM = 1130,
	PETIT_NAVIRE_SMOKE_WHITE_FROM = 3900,
	PETIT_NAVIRE_SMOKE_WHITE_TO = 6500,
};

// The time of the sailing scene at which each of the boat sounds starts.
enum PETIT_NAVIRE_SOUND_TIME
{
	PETIT_NAVIRE_SOUND_CREAK_TIME = 100,
	PETIT_NAVIRE_SOUND_SLIDE_TIME = 1500,
	PETIT_NAVIRE_SOUND_SPLASH_TIME = 3900,
};

char HandMeshFile[] = "Data\\MISC\\hand_intro.l3d";
char HandWithKidAnimFile[] = "Data\\MISC\\hand_intro.anm";
char HandArrivalAnimFile[] = "Data\\MISC\\hand_intro2.anm";
char SailingAnimFile[] = "Data\\MISC\\Boat1.anm";
char TitanicAnimFile[] = "Data\\MISC\\Boat2.anm";

// BW1W120 00d19a28
const LHPoint IntroFirePos(1416.337f, 0.0f, 2053.503f);
// BW1W120 00d19a38
const LHPoint IntroHandWithKidPos(1494.379f, -2.5f, 2091.474f);
// BW1W120 00d19a18
const LHPoint IntroHandArrivalPos(1416.337f, -1.5f, 2053.503f);
// BW1W120 00d19a08
const LHPoint PetitNavireSailingPos(1881.083f, 8.1316f, 3154.109f);
// BW1W120 00d199f8
const LHPoint PetitNavireTitanicPos(1456.54f, 0.0f, 3263.06f);

// The first half of the sailing scene lines the sailors up along the boat, each with its own offset.
const float PetitNavireSailorX[PETIT_NAVIRE_SAILORS] = {5.2f, 5.3f, 5.5f, 5.0f, 5.0f};
const float PetitNavireSailorZ[PETIT_NAVIRE_SAILORS] = {1.0f, -0.7f, 0.0f, 0.4f, -0.2f};
const long  PetitNavireSailorTime[PETIT_NAVIRE_SAILORS] = {5, 500, 1500, 455, 2000};

// BW1W120 00d19c88
CheveauxDeFeu* IntroFireBall;
// BW1W120 00d19c8c
LH3DMaterial* IntroFireBallMaterial;
// BW1W120 00d19c90
bool32_t IntroCameraFollowsFireBall;
// BW1W120 00d19c98
LH3DObject* IntroHandObject;
// BW1W120 00d19c9c
LH3DMesh* IntroHandMesh;
// BW1W120 00d19ca0
LH3DAnim* IntroHandAnim;
// BW1W120 00d19ca4
bool32_t IntroHandHoldsKid;
// BW1W120 00d19cb0
bool32_t IntroFireBallGone;
// BW1W120 00bf2afc
long IntroState = INTRO_STATE_NONE;

// The time an animation reaches one frame later: it wraps if it is cyclic and stops at its last frame otherwise.
long AdvanceAnimTime(LH3DAnim* anim, long time)
{
	long next = time + LH3DTech::g_game_time_inc;
	if (anim->Flags & LH3D_ANIM_FLAG_CYCLIC)
	{
		return next % anim->Duration;
	}
	if (next > anim->Duration - 1)
	{
		next = anim->Duration - 1;
	}
	return next;
}

void PlayBoatSound(LH_SCRIPT_SAMPLE sample)
{
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_SCRIPT_SFX];
	options.Positional = false;
	options.AttachedObject = NULL;
	options.SampleNumber = sample;
	options.PlayType = LH_SAMPLE_PLAY_TYPE_ONCE;
	GGlobal::Global.audio->PlaySoundEffect(&options);
}
} // namespace

// BW1W120 005dfc40 BW1M119 013796a0
void Intro::ReleaseAll()
{
	if (IntroFireBall != NULL)
	{
		delete IntroFireBall;
		IntroFireBall = NULL;
	}
	if (IntroHandObject != NULL)
	{
		IntroHandObject->Release();
		IntroHandObject = NULL;
	}
	if (IntroHandMesh != NULL)
	{
		IntroHandMesh->Release();
		IntroHandMesh = NULL;
	}
	if (IntroHandAnim != NULL)
	{
		IntroHandAnim->Release();
		IntroHandAnim = NULL;
	}
	if (IntroFireBallMaterial != NULL)
	{
		delete IntroFireBallMaterial;
		IntroFireBallMaterial = NULL;
	}
	IntroHandHoldsKid = false;
	g_b_grosse_merde = GROSSE_MERDE_OFF;
	IntroState = INTRO_STATE_NONE;
}

// BW1W120 005dfce0 BW1M119 01091e20
void Intro::SetPosKiddos(LHPoint* pos)
{
	if (IntroHandObject == NULL || !IntroHandHoldsKid)
	{
		return;
	}
	if (IntroHandObject->GetCurrentCycleTime() > INTRO_KIDDOS_RELEASE_TIME)
	{
		return;
	}
	LH3DMesh*  mesh = IntroHandObject->GetMesh();
	ExtraBone* bone = (ExtraBone*)mesh->GetEBoneData();
	if (bone == NULL)
	{
		return;
	}
	IntroHandObject->GetCurrentAnim()->SetTransform(LH3DMesh::g_current_list_matrix, mesh,
	                                                IntroHandObject->GetCurrentCycleTime(), IntroHandObject->matrix);
	LHMatrix kiddos = LH3DMesh::g_current_list_matrix[bone->BoneIndex[0]];
	kiddos.PreMultiply(bone->Matrix[0]);
	pos->x = kiddos._41;
	pos->y = kiddos._42 - INTRO_KIDDOS_HEIGHT_OFFSET;
	pos->z = kiddos._43;
}

// BW1W120 005df640 BW1M119 01018e00
void Intro::Process()
{
	switch (IntroState)
	{
	case INTRO_STATE_NONE:
		break;
	case INTRO_STATE_FIRE_BALL:
		if (IntroFireBall != NULL)
		{
			if (IntroFireBall->State == CHEVEAUX_DE_FEU_STATE_GONE)
			{
				delete IntroFireBall;
				IntroFireBall = NULL;
				return;
			}
			IntroFireBall->AddDrawing();
			if (IntroFireBall->State == CHEVEAUX_DE_FEU_STATE_STOPPED)
			{
				IntroState = INTRO_STATE_HAND_ARRIVES;
			}
			if (IntroCameraFollowsFireBall)
			{
				grosse_merde_foc = IntroFirePos;
			}
		}
		break;
	case INTRO_STATE_HAND_WITH_KID:
		IntroHandObject->SetNeedClipping(true);
		IntroHandObject->Draw();
		if (IntroHandHoldsKid)
		{
			long time = IntroHandObject->GetCurrentCycleTime();
			long next = AdvanceAnimTime(IntroHandAnim, time);
			if (next < time)
			{
				IntroHandObject->Release();
				IntroHandObject = NULL;
				IntroHandAnim->Release();
				IntroHandAnim = NULL;
				IntroHandMesh->Release();
				IntroHandMesh = NULL;
				IntroHandHoldsKid = false;
				IntroState = INTRO_STATE_NONE;
			}
			else
			{
				IntroHandObject->SetCurrentCycleTime(next);
			}
		}
		break;
	case INTRO_STATE_HAND_ARRIVES:
		if (IntroHandObject == NULL)
		{
			IntroFireBallGone = false;
			IntroHandObject = LH3DObject::Create(LH3DObject::ANIMATED);
			IntroHandObject->SetDynamicLighting(true);
			IntroHandMesh = LH3DMesh::CreateFromHD(HandMeshFile, false);
			IntroHandObject->SetMesh(IntroHandMesh, NULL, NULL);
			IntroHandAnim = LH3DAnim::Load(HandArrivalAnimFile);
			IntroHandObject->SetCurrentAnim(IntroHandAnim);
			IntroHandObject->SetPosition(IntroFirePos, 0.0f, INTRO_HAND_SCALE);
		}
		if (IntroFireBall != NULL)
		{
			if (IntroFireBall->State == CHEVEAUX_DE_FEU_STATE_GONE)
			{
				delete IntroFireBall;
				IntroFireBall = NULL;
				IntroFireBallGone = true;
			}
			else
			{
				IntroFireBall->AddDrawing();
			}
		}
		if (IntroFireBallGone)
		{
			long time = IntroHandObject->GetCurrentCycleTime();
			long next = AdvanceAnimTime(IntroHandObject->GetCurrentAnim(), time);
			if (next < time)
			{
				Intro::HandAnimFinished = true;
			}
			else
			{
				IntroHandObject->SetCurrentCycleTime(next);
			}
		}
		IntroHandObject->SetPosition(IntroHandArrivalPos, INTRO_HAND_ARRIVAL_ANGLE, INTRO_HAND_SCALE);
		IntroHandObject->SetNeedClipping(true);
		IntroHandObject->Draw();
		break;
	}
}

// BW1W120 005df9c0 BW1M119 013797c0
void Intro::Create(long type)
{
	switch (type)
	{
	case SJC_CREATE_FIRE_BALL: {
		IntroState = INTRO_STATE_FIRE_BALL;
		if (IntroFireBallMaterial == NULL)
		{
			IntroFireBallMaterial = LH3DRender::CreateMaterial(INTRO_FIRE_BALL_RENDER_MODE, g_tex_misc0);
		}
		LHPoint direction(-1.0f, INTRO_FIRE_BALL_DIRECTION_Y, -1.0f);
		LHPoint firePos = IntroFirePos;
		IntroFireBall = NEW(INTRO_FIRE_BALL_LINE) CheveauxDeFeu(&firePos, &direction, IntroFireBallMaterial);
		IntroActive = false;
		break;
	}
	case SJC_CAMERA_FOLLOW_FIRE_BALL:
		if (IntroState == INTRO_STATE_FIRE_BALL)
		{
			grosse_merde_foc = IntroFirePos;
			IntroCameraFollowsFireBall = true;
			g_b_grosse_merde = GROSSE_MERDE_POSITION_AND_FOCUS;
			if (IntroFireBall != NULL)
			{
				IntroFireBall->GetSittingPos(&grosse_merde_pos);
			}
		}
		break;
	case SJC_CANCEL_CAMERA_FOLLOW_FIRE_BALL:
		if (IntroState == INTRO_STATE_FIRE_BALL)
		{
			IntroCameraFollowsFireBall = false;
			g_b_grosse_merde = GROSSE_MERDE_OFF;
		}
		break;
	case SJC_CREATE_HAND_WITH_KID:
		if (IntroHandObject == NULL)
		{
			IntroHandObject = LH3DObject::Create(LH3DObject::ANIMATED);
			IntroHandObject->SetDynamicLighting(true);
			IntroHandMesh = LH3DMesh::CreateFromHD(HandMeshFile, false);
			IntroHandObject->SetMesh(IntroHandMesh, NULL, NULL);
		}
		else
		{
			IntroHandAnim->Release();
			IntroHandAnim = NULL;
		}
		IntroHandAnim = LH3DAnim::Load(HandWithKidAnimFile);
		IntroHandObject->SetCurrentAnim(IntroHandAnim);
		IntroHandObject->SetCurrentCycleTime(0);
		IntroHandObject->SetPosition(IntroHandWithKidPos, INTRO_HAND_ANGLE, INTRO_HAND_SCALE);
		IntroState = INTRO_STATE_HAND_WITH_KID;
		break;
	case SJC_ACTIVATED_HAND:
		if (IntroState == INTRO_STATE_HAND_WITH_KID)
		{
			if (IntroHandHoldsKid)
			{
				IntroHandObject->SetCurrentCycleTime(INTRO_HAND_GRABBED_TIME);
				IntroActive = false;
			}
			else
			{
				IntroHandHoldsKid = true;
				IntroActive = true;
			}
		}
		break;
	case SJC_IL_ETAIT_UN_PETIT_NAVIRE:
		NEW(PETIT_NAVIRE_SAILING_LINE) PetitNavire(PETIT_NAVIRE_TYPE_SAILING);
		break;
	}
}

// BW1W120 005e1020 BW1M119 01377830
PetitNavire::PetitNavire(long type)
{
	if (Current != NULL)
	{
		delete Current;
	}
	Type = type;
	BoatAnims[0] = LH3DAnim::Load(SailingAnimFile);
	BoatAnims[1] = LH3DAnim::Load(TitanicAnimFile);
	PushAnim = LH3DAnim::GetPackedAnim(ANM_P_PUSH_OBJECT);
	SailorAnims[0] = LH3DAnim::GetPackedAnim(ANM_P_OVERWORKED1);
	SailorAnims[1] = LH3DAnim::GetPackedAnim(ANM_P_CROWD_WON_2);
	SailorAnims[2] = LH3DAnim::GetPackedAnim(ANM_P_OVERWORKED2);
	PassengerAnim = LH3DAnim::GetPackedAnim(ANM_P_TITANIC);
	SwingingAnim = LH3DAnim::GetPackedAnim(ANM_P_SITTING_SWINGING_LEGS);
	ScrubbingAnim = LH3DAnim::GetPackedAnim(ANM_P_SCRUBBS);
	AnimTime = 0;
	Boat = LH3DObject::Create(LH3DObject::STATIC);
	LHPoint boatPos = PetitNavireSailingPos;
	Boat->SetPosition(boatPos, 0.0f, 1.0f);
	Boat->SetMesh(LH3DMesh::GetPackedMesh(MSH_O_ARK), NULL, NULL);
	Boat->SetDynamicLighting(true);
	Boat->SetDisappear(false);
	Wakes = NULL;
	Shadow = NULL;
	if (Type == PETIT_NAVIRE_TYPE_SAILING)
	{
		Shadow = LH3DDynamicShadow::Create();
		Shadow->UseDefaultSun = true;
		Shadow->ShadowInfo->DynamicShadow = false;
	}
	SmokeTime = 0;
	Time = 0;
	Person = LH3DObject::Create(LH3DObject::ANIMATED);
	Person->SetMesh(LH3DMesh::GetPackedMesh(MSH_P_NORS_SAILOR), NULL, NULL);
	Person->SetNeedSorting(false);
	Person->SetCurrentAnim(PushAnim);
	Person->SetDynamicLighting(true);
	Person->SetDisappear(false);
	Person->SetHuman();
	Person->SetCastDynamicShadow(true);
	Arriving = true;
	Current = this;
	if (Type == PETIT_NAVIRE_TYPE_TITANIC)
	{
		Cow = LH3DObject::Create(LH3DObject::ANIMATED);
		Cow->SetMesh(LH3DMesh::GetPackedMesh(MSH_A_COW_1), NULL, NULL);
		Cow->SetNeedSorting(false);
		Cow->SetCurrentAnim(LH3DAnim::GetPackedAnim(ANM_A_COW_EAT_2));
		Cow->SetDynamicLighting(true);
		Cow->SetDisappear(false);
		Cargo = LH3DObject::Create(LH3DObject::STATIC);
		Cargo->SetMesh(LH3DMesh::GetPackedMesh(MSH_S_GRAIN_PILE), NULL, NULL);
		Cargo->SetNeedSorting(false);
		Cargo->SetDynamicLighting(true);
		Cargo->SetDisappear(false);
		Wakes = LH3DSprite::Create(PETIT_NAVIRE_WAKE_COUNT, true);
		for (long wake = 0; wake < PETIT_NAVIRE_WAKE_COUNT; wake++)
		{
			Wakes[wake].SetMaterial(g_smoke_mat);
			Wakes[wake].SetRotation(PETIT_NAVIRE_WAKE_ANGLE);
			Wakes[wake].SetHorizontal();
			Wakes[wake].SetFrame(PETIT_NAVIRE_WAKE_FRAME);
			WakeTimes[wake] = wake * (PETIT_NAVIRE_WAKE_PERIOD / PETIT_NAVIRE_WAKE_COUNT);
		}
	}
	else
	{
		Cow = NULL;
		Cargo = NULL;
		Person->SetHumanShadowed(true);
	}
	PreviousAnimTime = 0;
}

// BW1W120 005e13c0 BW1M119 013776a0
PetitNavire::~PetitNavire()
{
	if (Current == NULL)
	{
		return;
	}
	BoatAnims[0]->Release();
	BoatAnims[1]->Release();
	BoatAnims[0] = NULL;
	BoatAnims[1] = NULL;
	PushAnim = NULL;
	for (long sailor = 0; sailor < PETIT_NAVIRE_SAILOR_ANIM_COUNT; sailor++)
	{
		SailorAnims[sailor] = NULL;
	}
	PassengerAnim = NULL;
	SwingingAnim = NULL;
	ScrubbingAnim = NULL;
	if (Shadow != NULL)
	{
		Shadow->Release();
	}
	Shadow = NULL;
	if (Person != NULL)
	{
		Person->Release();
		Person = NULL;
	}
	if (Cow != NULL)
	{
		Cow->Release();
		Cow = NULL;
	}
	if (Cargo != NULL)
	{
		Cargo->Release();
		Cargo = NULL;
	}
	if (Wakes != NULL)
	{
		Wakes->Release();
		Wakes = NULL;
	}
	Current = NULL;
}

// BW1W120 005dff20 BW1M119 01379010
void PetitNavire::PreDraw()
{
	if (Type == PETIT_NAVIRE_TYPE_SAILING)
	{
		Time += LH3DTech::g_game_time_inc;
		PreviousAnimTime = AnimTime;
		if (!Arriving || Time > PETIT_NAVIRE_ARRIVAL_DELAY)
		{
			AnimTime += LH3DTech::g_game_time_inc;
		}
		if (AnimTime > BoatAnims[0]->Duration - PETIT_NAVIRE_SCENE_OVERLAP)
		{
			delete this;
			NEW(PETIT_NAVIRE_TITANIC_LINE) PetitNavire(PETIT_NAVIRE_TYPE_TITANIC);
			return;
		}
		LHMatrix transform;
		transform.SetIdentity();
		transform.GetPos() = PetitNavireSailingPos;
		SetTransformSpecial(BoatAnims[0], &Boat->matrix, AnimTime, transform);
		Boat->matrix.RotateY(HALF_PI_F);
		LHMatrix mirror;
		mirror.SetIdentity();
		mirror._11 = -1.0f;
		Boat->matrix.PreMultiply(mirror);
		float boatAltitude = LH3DIsland::GetAltitude(Boat->matrix.GetPos());
		float startAltitude = LH3DIsland::GetAltitude(PetitNavireSailingPos);
		Boat->matrix._42 += boatAltitude - startAltitude;
		if (Shadow != NULL)
		{
			Shadow->Prepare(Boat);
		}
		Boat->color = PETIT_NAVIRE_WATER_COLOR;
		Boat->DrawUnderWater();
		LH3DIsland::GetColorAndSpecular(&Boat->matrix.GetPos(), &Boat->color, &Boat->specular);
	}
	if (Type == PETIT_NAVIRE_TYPE_TITANIC)
	{
		AnimTime = AdvanceAnimTime(BoatAnims[1], AnimTime);
		Time += LH3DTech::g_game_time_inc;
		if (Time > PETIT_NAVIRE_TITANIC_TIME)
		{
			delete this;
			return;
		}
		float    distance = -InverseSquareRoot(2.0f) * Time * PETIT_NAVIRE_WAKE_SPEED;
		LHMatrix transform;
		transform.SetRotationY(QUARTER_PI_F);
		transform._41 = PetitNavireTitanicPos.x + distance;
		transform._42 = PetitNavireTitanicPos.y;
		transform._43 = PetitNavireTitanicPos.z + distance;
		SetTransformSpecial(BoatAnims[1], &Boat->matrix, AnimTime, transform);
		Boat->matrix.RotateY(HALF_PI_F);
		LHMatrix mirror;
		mirror.SetIdentity();
		mirror._11 = -1.0f;
		Boat->matrix.PreMultiply(mirror);
		Boat->color = PETIT_NAVIRE_WATER_COLOR;
		Boat->DrawUnderWater();
		LH3DIsland::GetColorAndSpecular(&Boat->matrix.GetPos(), &Boat->color, &Boat->specular);
	}
}

// BW1W120 005e03f0 BW1M119 01377e30
void PetitNavire::PostDraw()
{
	if (Type == PETIT_NAVIRE_TYPE_SAILING)
	{
		if (PreviousAnimTime < PETIT_NAVIRE_SOUND_CREAK_TIME && AnimTime > PETIT_NAVIRE_SOUND_CREAK_TIME)
		{
			PlayBoatSound(LH_SCRIPT_SAMPLE_MISSIONARYBOATCREAK_01);
		}
		if (PreviousAnimTime < PETIT_NAVIRE_SOUND_SLIDE_TIME && AnimTime > PETIT_NAVIRE_SOUND_SLIDE_TIME)
		{
			PlayBoatSound(LH_SCRIPT_SAMPLE_MISSIONARYBOATSLIDE_01);
		}
		if (PreviousAnimTime < PETIT_NAVIRE_SOUND_SPLASH_TIME && AnimTime > PETIT_NAVIRE_SOUND_SPLASH_TIME)
		{
			PlayBoatSound(LH_SCRIPT_SAMPLE_MISSIONARYBOATSPLASH_01);
		}
		SmokeTime += LH3DTech::g_game_time_inc;
		if (SmokeTime > PETIT_NAVIRE_SMOKE_PERIOD)
		{
			if (AnimTime > PETIT_NAVIRE_SMOKE_WHITE_FROM)
			{
				if (AnimTime < PETIT_NAVIRE_SMOKE_WHITE_TO)
				{
					for (long puff = 0; puff < PETIT_NAVIRE_SMOKE_PUFFS; puff++)
					{
						LHPoint pos = Boat->matrix.GetPos();
						float   offsetZ = Random(-20.0f, 20.0f);
						pos.x = pos.x + Random(-2.0f, 2.0f) - 10.0f;
						pos.z += offsetZ;
						pos.y += 7.0f;
						SmokyStuff::Create(&pos, 0, 7.0f, LH3DColor(0xff, 0xff, 0xff, 0xfe));
					}
				}
			}
			else if (AnimTime > PETIT_NAVIRE_SMOKE_BLUE_FROM)
			{
				for (long puff = 0; puff < PETIT_NAVIRE_SMOKE_PUFFS; puff++)
				{
					LHPoint pos = Boat->matrix.GetPos();
					float   offsetZ = Random(-20.0f, 20.0f);
					pos.x += Random(-2.0f, 2.0f);
					pos.z += offsetZ;
					SmokyStuff::Create(&pos, 0, 5.0f, LH3DColor(0xb8, 0x8c, 0x38, 0xff));
				}
			}
			SmokeTime = 0;
		}
		Boat->AddDrawing();
		for (long sailor = 0; sailor < PETIT_NAVIRE_SAILORS; sailor++)
		{
			if (AnimTime > PETIT_NAVIRE_SAILORS_SETTLE)
			{
				if (Arriving)
				{
					Time = 0;
				}
				Person->SetCurrentAnim(SailorAnims[sailor % PETIT_NAVIRE_SAILOR_ANIM_COUNT]);
				Arriving = false;
			}
			LHPoint pos;
			pos.x = PetitNavireSailingPos.x + PetitNavireSailorX[sailor];
			pos.z = ((sailor - 2.5f) * PETIT_NAVIRE_SAILOR_SPACING + PetitNavireSailorZ[sailor]) +
			        PetitNavireSailingPos.z + PETIT_NAVIRE_SAILOR_DEPTH;
			pos.y = LH3DIsland::GetAltitude(pos);
			Person->SetPosition(pos, -HALF_PI_F, 1.0f);
			Person->SetCurrentCycleTime((PetitNavireSailorTime[sailor] + Time) % Person->GetCurrentAnim()->Duration);
			LH3DColorWord unusedSpecular;
			LH3DIsland::GetColorAndSpecular(&Person->matrix.GetPos(), &Person->color, &unusedSpecular);
			Person->AddDrawing();
		}
	}
	if (Type != PETIT_NAVIRE_TYPE_TITANIC)
	{
		return;
	}
	Boat->AddDrawing();
	for (long wake = 0; wake < PETIT_NAVIRE_WAKE_COUNT; wake++)
	{
		WakeTimes[wake] = (WakeTimes[wake] + LH3DTech::g_game_time_inc) % PETIT_NAVIRE_WAKE_PERIOD;
		float    phase = (float)WakeTimes[wake] / PETIT_NAVIRE_WAKE_PERIOD;
		LHMatrix local;
		local.SetIdentity();
		local._43 = phase * PETIT_NAVIRE_WAKE_LENGTH + PETIT_NAVIRE_WAKE_START;
		local.PostMultiply(Boat->matrix);
		Wakes[wake].pos = local.GetPos();
		Wakes[wake].pos.y = PETIT_NAVIRE_WAKE_HEIGHT;
		Wakes[wake].Size = phase * PETIT_NAVIRE_WAKE_GROWTH + PETIT_NAVIRE_WAKE_MIN_SIZE;
		Wakes[wake].Aspect = PETIT_NAVIRE_WAKE_ASPECT;
		float progress;
		if (phase < PETIT_NAVIRE_WAKE_FADE_START)
		{
			progress = PETIT_NAVIRE_WAKE_FADE_START;
		}
		else
		{
			progress = (phase - PETIT_NAVIRE_WAKE_FADE_START) / (1.0f - PETIT_NAVIRE_WAKE_FADE_START);
		}
		Wakes[wake].colour = LH3DColor((uint32_t)((long)((1.0f - progress) * 255.0f) << 24) | LH3D_COLOR_RGB_MASK);
		if (progress > PETIT_NAVIRE_WAKE_MIN_FADE)
		{
			Wakes[wake].AddDrawing();
		}
	}

	// The cow, the cargo and the passengers each stand where the boat's own transform puts them.
	LHMatrix local;
	local.SetRotationY(-1.0f);
	local._41 = -1.778f;
	local._42 = 10.78f;
	local._43 = 1.83f;
	local.PostMultiply(Boat->matrix);
	Cow->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Cow->matrix = local;
	Cow->SetCurrentCycleTime(Time % Cow->GetCurrentAnim()->Duration);
	Cow->color = Boat->color;
	Cow->AddDrawing();

	local.SetRotationY(-0.7f);
	local._41 = -1.778f;
	local._42 = 10.78f;
	local._43 = 3.83f;
	local.PostMultiply(Boat->matrix);
	Cow->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Cow->matrix = local;
	Cow->SetCurrentCycleTime((Time + PETIT_NAVIRE_COW_ANIM_OFFSET) % Cow->GetCurrentAnim()->Duration);
	Cow->color = Boat->color;
	Cow->AddDrawing();

	local.SetScale(0.26f);
	local._41 = -5.708f;
	local._42 = 10.854f;
	local._43 = 3.199f;
	local.PostMultiply(Boat->matrix);
	Cargo->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Cargo->matrix = local;
	Cargo->color = Boat->color;
	Cargo->AddDrawing();

	local.SetIdentity();
	local._41 = -0.14f;
	local._42 = 13.213f;
	local._43 = -19.657f;
	local.PostMultiply(Boat->matrix);
	Person->SetMesh(LH3DMesh::GetPackedMesh(MSH_P_NORS_F_A_1), NULL, NULL);
	Person->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Person->matrix = local;
	Person->SetCurrentAnim(PassengerAnim);
	Person->SetCurrentCycleTime(Time % PassengerAnim->Duration);
	Person->color = Boat->color;
	Person->AddDrawing();

	Person->SetMesh(LH3DMesh::GetPackedMesh(MSH_P_NORS_SAILOR), NULL, NULL);
	Person->SetNeedSorting(false);
	local.SetIdentity();
	local._41 = -0.14f;
	local._42 = 13.213f;
	local._43 = -18.9f;
	local.PostMultiply(Boat->matrix);
	Person->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Person->matrix = local;
	Person->SetCurrentCycleTime((Time + PETIT_NAVIRE_PASSENGERS_LAG) % PassengerAnim->Duration);
	Person->AddDrawing();

	local.SetRotationY(PI_F);
	local._41 = -6.25f;
	local._42 = 11.424f;
	local._43 = -7.227f;
	local.PostMultiply(Boat->matrix);
	Person->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Person->matrix = local;
	Person->SetCurrentAnim(SwingingAnim);
	Person->SetCurrentCycleTime(Time % SwingingAnim->Duration);
	Person->AddDrawing();

	local.SetRotationY(PI_F);
	local._41 = -5.25f;
	local._42 = 11.424f;
	local._43 = -7.227f;
	local.PostMultiply(Boat->matrix);
	Person->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Person->matrix = local;
	Person->SetCurrentAnim(SwingingAnim);
	Person->SetCurrentCycleTime((Time + PETIT_NAVIRE_SWING_LAG) % SwingingAnim->Duration);
	Person->AddDrawing();

	local.SetRotationY(PI_F);
	local._41 = 5.881f;
	local._42 = 10.741f;
	local._43 = 0.174f;
	local.PostMultiply(Boat->matrix);
	Person->SetPosition(local.GetPos(), 0.0f, 1.0f);
	Person->matrix = local;
	Person->SetCurrentAnim(ScrubbingAnim);
	Person->SetCurrentCycleTime(Time % ScrubbingAnim->Duration);
	Person->AddDrawing();
}

// The slots handed out in turn to things that do not ask for a particular one.
static const long FLYING_OBJECTS_FIRST_FREE_INDEX = 3;
// Metres to map cells.
static const float FLYING_OBJECTS_CELLS_PER_METRE = 0.1f;

// Notes where something flies and tells the trees around it which slot to look it up in when they are drawn.
// BW1W120 005df1b0 BW1M119 0102d0b0
void FlyingObjects::Add(LHPoint* pos, long index, float radius)
{
	static long next_free_index = FLYING_OBJECTS_FIRST_FREE_INDEX;
	if (index == -1)
	{
		index = next_free_index++;
		if (next_free_index >= FLYING_OBJECTS_LIST_SIZE)
		{
			next_free_index = FLYING_OBJECTS_FIRST_FREE_INDEX;
		}
	}
	g_list[index].Pos = *pos;
	g_list[index].Radius = radius;
	int centre_x = (int)(pos->x * FLYING_OBJECTS_CELLS_PER_METRE);
	int centre_z = (int)(pos->z * FLYING_OBJECTS_CELLS_PER_METRE);
	for (int cell_x = centre_x - 1; cell_x <= centre_x + 1; cell_x++)
	{
		for (int cell_z = centre_z - 1; cell_z <= centre_z + 1; cell_z++)
		{
			JustMapXZ coords((unsigned short)cell_x, (unsigned short)cell_z);
			if (!coords.InBounds())
			{
				continue;
			}
			MapCell* cell = coords.ToMap();
			for (Object* object = cell->FirstObjectFixed; object != NULL; object = object->GetMapChild(*cell))
			{
				SCRIPT_OBJECT_TYPE type = object->GetScriptObjectType();
				if (type == SCRIPT_OBJECT_TYPE_TREE)
				{
					static_cast<Tree*>(object)->DrawIndex = index;
				}
				else if (type == SCRIPT_OBJECT_TYPE_DEAD_TREE)
				{
					static_cast<DeadTree*>(object)->AngleIndex = index;
				}
			}
		}
	}
}

extern long g_flip_tattoo;
extern long g_rotate_tattoo;

// A tattoo is kept as 64 by 64 levels of alpha, followed by the half size levels down to 4 by 4.
static const long TATTOO_SIZE = 64;
static const long TATTOO_LOW_RES_SIZE = 32;
static const long TATTOO_SMALLEST_LEVEL_SIZE = 4;
static const long TATTOO_ALLOCATION_BYTES = 0x1550;
static const long TATTOO_ALPHA_MASK = 0xf;
static const long TATTOO_NIBBLE_SHIFT = 4;
static const long TATTOO_SYMBOLS_PER_ROW = 4;

// BW1W120 00d19b28 BW1M119 null
unsigned char* GTattoo::Data[GTATTOO_PLAYER_COUNT][GTATTOO_SLOT_COUNT];

static unsigned char* GetTattooData(long player, long index)
{
	unsigned char*& data = GTattoo::Data[player][index];
	if (data == NULL)
	{
		data = (unsigned char*)LH3DMem::Alloc(TATTOO_ALLOCATION_BYTES);
	}
	return data;
}

// Fills in the smaller levels below the full size one, each the average of four pixels of the one before.
static void BuildTattooLevels(unsigned char* data)
{
	long           size = TATTOO_SIZE;
	long           half = size / 2;
	unsigned char* source = data;
	do
	{
		unsigned char* destination = source + size * size;
		for (long y = 0; y < half; y++)
		{
			for (long x = 0; x < half; x++)
			{
				const unsigned char* top = source + y * 2 * size + x * 2;
				const unsigned char* bottom = top + size;
				destination[y * half + x] = (top[0] + top[1] + bottom[0] + bottom[1]) / 4;
			}
		}
		source = destination;
		size = half;
		half = size / 2;
	} while (half >= TATTOO_SMALLEST_LEVEL_SIZE);
}

// Takes the alpha levels the creature carries, two to a byte.
// BW1W120 005df570 BW1M119 01379b20
void GTattoo::AddCompressTattoo(long player, long index, unsigned char* data)
{
	unsigned char* destination = GetTattooData(player, index);
	for (long y = 0; y < TATTOO_SIZE; y++)
	{
		for (long x = 0; x < TATTOO_SIZE; x++)
		{
			if (x & 1)
			{
				*destination++ = *data++ >> TATTOO_NIBBLE_SHIFT;
			}
			else
			{
				*destination++ = *data & TATTOO_ALPHA_MASK;
			}
		}
	}
	BuildTattooLevels(GTattoo::Data[player][index]);
}

// Takes the alpha levels of one of the symbols of the choose symbol texture.
// BW1W120 005df4a0 BW1M119 01379ca0
void GTattoo::AddDefaultTattoo(long player, long symbol, long index, LH3DSurfDesc* surface)
{
	unsigned char* destination = GetTattooData(player, index);
	long           size = LH3DTexture::g_b_use_low_res ? TATTOO_LOW_RES_SIZE : TATTOO_SIZE;
	long origin = (size / TATTOO_SYMBOLS_PER_ROW * (symbol & ~(TATTOO_SYMBOLS_PER_ROW - 1)) * surface->Pitch) / 2 +
	              (symbol & (TATTOO_SYMBOLS_PER_ROW - 1)) * size;
	long divisor = LH3DTexture::g_b_use_low_res ? 2 : 1;
	for (long y = 0; y < TATTOO_SIZE; y++)
	{
		for (long x = 0; x < TATTOO_SIZE; x++)
		{
			long offset = ((surface->Pitch * y) / 2 + x) / divisor + origin;
			*destination++ = ((unsigned char*)surface->Surface)[offset * 2] & TATTOO_ALPHA_MASK;
		}
	}
	BuildTattooLevels(GTattoo::Data[player][index]);
}

// Draws the tattoo of a player's creature onto its skin.
// BW1W120 005df310 BW1M119 0137a190
void GTattoo::Draw(long flip, long rotate, LH3DTexture* skin, float x, float y, float scale, long player,
                   TattooInfo* info, int index, unsigned char* data)
{
	if (info == NULL || index < 0 || index >= GTATTOO_SLOT_COUNT || player < 0 || player >= GTATTOO_PLAYER_COUNT)
	{
		return;
	}
	if (data == NULL)
	{
		data = Data[player][index];
	}
	g_flip_tattoo = flip;
	g_rotate_tattoo = rotate;
	LH3DColor colour;
	colour.b = info->Blue;
	colour.g = info->Green;
	colour.r = info->Red;
	colour.a = LH3D_COLOR_OPAQUE;
	skin->DrawPlayerSymbol(data, &colour, x, y, scale);
}

// The data a creature's tattoos are sent as: its size, how many different symbols it carries, which of the tattoos
// carry one, where in the data each of those is, then the symbols, each as 4 bits of alpha per pixel.
static const long TATTOO_DATA_HEADER_BYTES = 0x28;
static const long TATTOO_DATA_OFFSETS_START = 8;
static const long TATTOO_DATA_COUNT_OFFSET = 4;
static const long TATTOO_DATA_USED_OFFSET = 5;
static const long TATTOO_DATA_SYMBOL_BYTES = 0x800;
static const long TATTOO_SYMBOL_COUNT = 16;

// BW1W120 005de010 BW1M119 0137c530
uint32_t* CompressTattoo::Create(Creature* creature)
{
	unsigned long used_symbols = 0;
	long          symbol_count = 0;
	for (long i = 0; i < GTATTOO_SLOT_COUNT; i++)
	{
		const TattooInfo& info = creature->Tattoos[i];
		if (info.Slot < GTATTOO_SLOT_COUNT && PlayerSymbol::SymbolPixels[info.Type] != NULL)
		{
			if (!(used_symbols & (1UL << info.Type)))
			{
				symbol_count++;
			}
			used_symbols |= 1UL << info.Type;
		}
	}
	long           size = symbol_count * TATTOO_DATA_SYMBOL_BYTES + TATTOO_DATA_HEADER_BYTES;
	unsigned char* data = (unsigned char*)LH3DMem::Alloc(size);
	*(uint32_t*)data = (uint32_t)size;
	data[TATTOO_DATA_COUNT_OFFSET] = (unsigned char)symbol_count;
	data[TATTOO_DATA_USED_OFFSET] = 0;
	uint32_t*      offsets = (uint32_t*)(data + TATTOO_DATA_OFFSETS_START);
	uint32_t       symbol_offsets[TATTOO_SYMBOL_COUNT] = {};
	unsigned long  stored_symbols = 0;
	unsigned char* next_symbol = data + TATTOO_DATA_HEADER_BYTES;
	for (long i = 0; i < GTATTOO_SLOT_COUNT; i++)
	{
		const TattooInfo& info = creature->Tattoos[i];
		if (info.Slot < GTATTOO_SLOT_COUNT && PlayerSymbol::SymbolPixels[info.Type] != NULL)
		{
			data[TATTOO_DATA_USED_OFFSET] |= (unsigned char)(1 << i);
			if (!(stored_symbols & (1UL << info.Type)))
			{
				offsets[i] = (uint32_t)(next_symbol - data);
				symbol_offsets[info.Type] = offsets[i];
				PlayerSymbol::CompressSymbol(next_symbol, info.Type);
				next_symbol += TATTOO_DATA_SYMBOL_BYTES;
			}
			else
			{
				offsets[i] = symbol_offsets[info.Type];
			}
			stored_symbols |= 1UL << info.Type;
		}
	}
	return (uint32_t*)data;
}
