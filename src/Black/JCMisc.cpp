#include "JCMisc.h"

#include "ColourConstants.h" /* For White */
#include "Intro.h"
#include "DeadTree.h"
#include "Creature.h"
#include "Map.h"
#include "MapCoords.h"
#include "Object.h"
#include "Tree.h"
#include "PlayerSymbol.h"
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
#include "Audio.h"
#include "Global.h"
#include <stdio.h>
#include <string.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include "Game.h"
#include "Interface.h"
#include "Network.h"
#include "InterfaceStatus.h"
#include "Player.h"
#include "PlayerProfile.h"
#include <Lionhead/LH3DLib/development/LH3DVRAMTex.h>

FlyingObjects FlyingObjects::g_list[FLYING_OBJECTS_LIST_SIZE];
bool32_t      Intro::HandAnimFinished;
#ifdef VERSION_BW1WCI
PetitNavire* PetitNavire::Current;
AndyEye*     AndyEye::Current;
#endif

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
#if 0 // EQUIVALENT: the original keeps this point and the arrival angle as statics local to Intro::Process
// BW1W120 00d19a18
const LHPoint IntroHandArrivalPos(1416.337f, -1.5f, 2053.503f);
#endif
// BW1W120 00d19a08
const LHPoint PetitNavireSailingPos(1881.0833f, 8.1316f, 3154.1094f);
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

#if 0 // EQUIVALENT: IntroHandArrivalPos and the arrival angle are statics local to this function in the original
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
#endif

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

// The alpha levels of one tattoo of one player, which are given back when the game ends.
class TattooBuffer
{
public:
	TattooBuffer() : Data(NULL) {}
	~TattooBuffer()
	{
		if (Data != NULL)
		{
			LH3DMem::Free(Data);
			Data = NULL;
		}
	}

	unsigned char* Data;
};

// BW1W120 00d19b28 BW1M119 null
static TattooBuffer Tattoos[GTATTOO_PLAYER_COUNT][GTATTOO_SLOT_COUNT];

static unsigned char* GetTattooData(long player, long index)
{
	unsigned char*& data = Tattoos[player][index].Data;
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
	BuildTattooLevels(Tattoos[player][index].Data);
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
	BuildTattooLevels(Tattoos[player][index].Data);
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
		data = Tattoos[player][index].Data;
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
	uint32_t       symbol_offsets[TATTOO_SYMBOL_COUNT];
	memset(symbol_offsets, 0, sizeof(symbol_offsets));
	unsigned long  stored_symbols = 0;
	unsigned char* next_symbol = data + TATTOO_DATA_HEADER_BYTES;
	for (i = 0; i < GTATTOO_SLOT_COUNT; i++)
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

#define PLAYER_SYMBOL_USER_DATA_FLAG          2
#define PLAYER_SYMBOL_HALF_SIZE               (PLAYER_SYMBOL_SIZE / 2)
#define PLAYER_SYMBOL_ALPHA_BITS_MASK         0xf0
#define PLAYER_SYMBOL_NIBBLE_REPEAT           0x1111
#define PLAYER_SYMBOLS_PER_ROW                4
#define PLAYER_SYMBOL_SIZE                    64
#define PLAYER_SYMBOL_PIXELS                  (PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE)
#define PLAYER_SYMBOL_ATLAS_SIZE              256
#define PLAYER_SYMBOL_ATLAS_PIXELS            (PLAYER_SYMBOL_ATLAS_SIZE * PLAYER_SYMBOL_ATLAS_SIZE)
#define PLAYER_SYMBOL_MIN_FILE_SIZE           0x1000
#define PLAYER_SYMBOL_TEXTURE_FLAGS           0x41
#define PLAYER_SYMBOL_FILE_FORMAT             "\\Symbol%d.bmp"
#define PLAYER_SYMBOLS_PATH                   "Data\\Textures\\PlayersSymbols.raw"
#define PLAYER_SYMBOLS_ALPHA_PATH             "Data\\Textures\\PlayersSymbolsa.raw"
#define PLAYER_SYMBOLS_CHOOSE_PATH            "Data\\Textures\\ChooseSymbol.raw"
#define PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH      "Data\\Textures\\ChooseSymbola.raw"
#define PLAYER_SYMBOLS_ORIGINAL_PATH          "Data\\Textures\\OriginalChooseSymbol.raw"
#define PLAYER_SYMBOLS_ORIGINAL_ALPHA_PATH    "Data\\Textures\\OriginalChooseSymbola.raw"
#define PLAYER_SYMBOL_ALPHA_SHIFT             12
#define PLAYER_SYMBOL_BYTE_NIBBLE_REPEAT      0x11
#define PLAYER_SYMBOL_COMPUTER_FILE_COUNT     3
#define PLAYER_SYMBOL_COMPUTER_HALF_SIZE      (PLAYER_SYMBOL_SIZE / 2)
#define PLAYER_SYMBOL_TEMP_PATH_LENGTH        0xef
#define PLAYER_SYMBOL_USER_LOGO_FILE          "userlogo.raw"
#define PLAYER_SYMBOL_PROFILE_SYMBOL_BYTES    0x800
#define PLAYER_SYMBOL_PROFILE_ALLOCATION_LINE 158
#define PLAYER_SYMBOL_PLAYER_COUNT            8
#define PLAYER_SYMBOL_LAND_TWO_NUMBER         3
#define PLAYER_SYMBOL_LAND_FOUR_NUMBER        5
#define PLAYER_SYMBOL_SECOND_PLAYER           1
#define PLAYER_SYMBOL_EMPTY_BYTE              0xff
#define PLAYER_SYMBOL_TATTOO_DATA_OFFSETS_START 8
#define PLAYER_SYMBOL_TATTOO_DATA_USED_OFFSET   5

static const char* const ComputerSymbolFiles[PLAYER_SYMBOL_COMPUTER_FILE_COUNT] = {
	"Data\\Textures\\Lethis.cps",
	"Data\\Textures\\Kazarr.cps",
	"Data\\Textures\\nemesis.cps",
};
static const char* const ComputerSymbolLowResFiles[PLAYER_SYMBOL_COMPUTER_FILE_COUNT] = {
	"Data\\Textures\\LethisL.cps",
	"Data\\Textures\\KazarrL.cps",
	"Data\\Textures\\nemesisL.cps",
};

void LoadBMPSymbol(HBITMAP__* bitmap, unsigned char* pixels);

static LH3DTexture* OriginalSymbolTexture = NULL;
static int          OpenSymbolCount = 0;

static void* AllocZeroed(long size)
{
	void* data = LH3DMem::Alloc(size);
	if (data != NULL)
		memset(data, 0, size);
	return data;
}

static void SaveZeroedFile(char* path, long size)
{
	void* data = AllocZeroed(size);
	LHSaveData(path, data, size, NULL);
	LH3DMem::Free(data);
}

unsigned char* PlayerSymbol::SymbolPixels[PLAYER_SYMBOL_COUNT];

// BW1W120 005de8c0
void PlayerSymbol::CompressSymbol(unsigned char* data, int symbol)
{
	unsigned char* source = SymbolPixels[symbol];
	if (source == NULL)
		return;
	for (int i = 0; i < PLAYER_SYMBOL_COMPRESSED_SIZE; i++)
	{
		*data++ = (source[1] & 0xf0) | (source[0] >> 4);
		source += 2;
	}
}

// BW1W120 005de2f0 BW1M119 0137c120
void PlayerSymbol::OpenOnce()
{
	if (SymbolsTexture != NULL)
		return;
	SaveZeroedFile(PLAYER_SYMBOLS_PATH, PLAYER_SYMBOL_ATLAS_PIXELS * 3);
	SaveZeroedFile(PLAYER_SYMBOLS_ALPHA_PATH, PLAYER_SYMBOL_ATLAS_PIXELS);

	void* colour = AllocZeroed(PLAYER_SYMBOL_ATLAS_PIXELS * 3);
	LHLoadData(PLAYER_SYMBOLS_ORIGINAL_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
	LHSaveData(PLAYER_SYMBOLS_CHOOSE_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
	LH3DMem::Free(colour);

	void* alpha = AllocZeroed(PLAYER_SYMBOL_ATLAS_PIXELS);
	LHLoadData(PLAYER_SYMBOLS_ORIGINAL_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
	LHSaveData(PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
	LH3DMem::Free(alpha);

	OpenSymbolCount = 0;
	SymbolsTexture = LH3DTexture::Create((void*)PLAYER_SYMBOLS_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
	TattooTexture = LH3DTexture::Create((void*)PLAYER_SYMBOLS_CHOOSE_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
	OriginalSymbolTexture =
		LH3DTexture::Create((void*)PLAYER_SYMBOLS_ORIGINAL_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
	Open();
}

// BW1W120 005de5e0 BW1M119 0137b600
void PlayerSymbol::Open()
{
	Close();
	OpenSymbolCount = 0;
	for (int symbol = 0; symbol < PLAYER_SYMBOL_COUNT; symbol++)
	{
		char path[MAX_PATH];
		char file[MAX_PATH];
		GGame::g_game->path_creator.GetCurrentUserPath(path);
		sprintf(file, PLAYER_SYMBOL_FILE_FORMAT, symbol + 1);
		strcat(path, file);

		uint32_t length;
		if (LHFileLength(path, &length) != LH_FILE_RESULT_OK || length < PLAYER_SYMBOL_MIN_FILE_SIZE)
			continue;
		HBITMAP bitmap = (HBITMAP)LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
		if (bitmap == NULL)
			continue;
		if (SymbolPixels[symbol] == NULL)
			SymbolPixels[symbol] = (unsigned char*)AllocZeroed(length);
		LoadBMPSymbol(bitmap, SymbolPixels[symbol]);
		DeleteObject(bitmap);

		int left = (symbol % PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;
		int top = (symbol / PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;

		unsigned char* alpha = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS);
		LHLoadData(PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
		unsigned char* source = SymbolPixels[symbol];
		for (int row = 0; row < PLAYER_SYMBOL_SIZE; row++)
		{
			for (int column = 0; column < PLAYER_SYMBOL_SIZE; column++)
				alpha[(top + row) * PLAYER_SYMBOL_ATLAS_SIZE + left + column] = *source++;
		}
		LHSaveData(PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
		LH3DMem::Free(alpha);

		unsigned char* colour = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS * 3);
		LHLoadData(PLAYER_SYMBOLS_CHOOSE_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
		source = SymbolPixels[symbol];
		for (row = 0; row < PLAYER_SYMBOL_SIZE; row++)
		{
			unsigned char* destination = colour + ((top + row) * PLAYER_SYMBOL_ATLAS_SIZE + left) * 3;
			for (int column = 0; column < PLAYER_SYMBOL_SIZE; column++)
			{
				destination[0] = *source;
				destination[1] = *source;
				destination[2] = *source;
				destination += 3;
				source++;
			}
		}
		LHSaveData(PLAYER_SYMBOLS_CHOOSE_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
		LH3DMem::Free(colour);
		OpenSymbolCount++;
	}
}

// BW1W120 005de8b0 BW1M119 0137b500
void PlayerSymbol::Close() {}

// BW1W120 005de860 BW1M119 0137b530
void PlayerSymbol::CloseOnce()
{
	if (SymbolsTexture != NULL)
	{
		SymbolsTexture->Release();
		SymbolsTexture = NULL;
	}
	if (TattooTexture != NULL)
	{
		TattooTexture->Release();
		TattooTexture = NULL;
	}
	if (OriginalSymbolTexture != NULL)
	{
		OriginalSymbolTexture->Release();
		OriginalSymbolTexture = NULL;
	}
}

// BW1W120 005de900 BW1M119 0137b2a0
void PlayerSymbol::UncompressBlock(LH3DSurfDesc* surface, long block, unsigned char* data)
{
	uint16_t* pixels = (uint16_t*)surface->Surface;
	int       row = (block / PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;
	int       column = (block % PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;
	for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
	{
		uint16_t* dest = pixels + (row + y) * PLAYER_SYMBOL_ATLAS_SIZE + column;
		for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
		{
			unsigned int level;
			if (x & 1)
			{
				level = *data++ >> 4;
			}
			else
			{
				level = *data & 0xf;
			}
			dest[x] = (uint16_t)(level * PLAYER_SYMBOL_NIBBLE_REPEAT);
		}
	}
}

// BW1W120 005de980
void PlayerSymbol::CopySymbol(LH3DSurfDesc* destination, LH3DSurfDesc* source, int symbol, int player)
{
	int       size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_HALF_SIZE : PLAYER_SYMBOL_SIZE;
	int       sourceStride = source->Pitch / 2;
	int       destinationStride = destination->Pitch / 2;
	uint16_t* from = (uint16_t*)source->Surface + (symbol / PLAYER_SYMBOLS_PER_ROW) * size * sourceStride +
	                 (symbol % PLAYER_SYMBOLS_PER_ROW) * size;
	uint16_t* to = (uint16_t*)destination->Surface + (player / PLAYER_SYMBOLS_PER_ROW) * size * destinationStride +
	               (player % PLAYER_SYMBOLS_PER_ROW) * size;
	for (int y = 0; y < size; y++)
	{
		for (int x = 0; x < size; x++)
			to[x] = from[x];
		from += sourceStride;
		to += destinationStride;
	}
}

// BW1W120 005de1e0
void PlayerSymbol::SaveSymbols(LH3DSurfDesc* surface, char* alpha_file_name, char* colour_file_name)
{
	if (colour_file_name == NULL)
		return;
	int            shift = LH3DTexture::g_b_use_low_res != 0;
	int            stride = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_ATLAS_SIZE / 2 : PLAYER_SYMBOL_ATLAS_SIZE;
	unsigned char* alpha = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS);
	unsigned char* colour = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS * 3);
	unsigned char* out = colour;
	for (int y = 0; y < PLAYER_SYMBOL_ATLAS_SIZE; y++)
	{
		for (int x = 0; x < PLAYER_SYMBOL_ATLAS_SIZE; x++)
		{
			uint16_t pixel = ((uint16_t*)surface->Surface)[(y >> shift) * stride + (x >> shift)];
			*alpha++ = (pixel >> 8) & PLAYER_SYMBOL_ALPHA_BITS_MASK;
			out[0] = (pixel >> 4) & PLAYER_SYMBOL_ALPHA_BITS_MASK;
			out[1] = pixel & PLAYER_SYMBOL_ALPHA_BITS_MASK;
			out[2] = (pixel << 4) & 0xff;
			out += 3;
		}
	}
	alpha -= PLAYER_SYMBOL_ATLAS_PIXELS;
	LHSaveData(alpha_file_name, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
	LHSaveData(colour_file_name, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
	LH3DMem::Free(alpha);
	LH3DMem::Free(colour);
}

// Writes the player's symbol, always as 64 by 64 levels of alpha, followed by the name of the profile it belongs to.
// BW1W120 005dea60 BW1M119 0137a7f0
static void WriteTattooFile(char* file_name, PlayerProfile* profile, LH3DSurfDesc* symbols, int player_number)
{
	FILE* file = fopen(file_name, "wb");
	if (file == NULL)
	{
		return;
	}
	int       size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_HALF_SIZE : PLAYER_SYMBOL_SIZE;
	int       stride = symbols->Pitch / 2;
	uint16_t* slot = (uint16_t*)symbols->Surface + (player_number / PLAYER_SYMBOLS_PER_ROW) * size * stride +
	                 (player_number % PLAYER_SYMBOLS_PER_ROW) * size;
	for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
	{
		for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
		{
			uint16_t pixel = slot[(y * size / PLAYER_SYMBOL_SIZE) * stride + x * size / PLAYER_SYMBOL_SIZE];
			uint8_t  alpha = (pixel >> PLAYER_SYMBOL_ALPHA_SHIFT) * PLAYER_SYMBOL_BYTE_NIBBLE_REPEAT;
			fwrite(&alpha, 1, 1, file);
		}
	}
	fwrite(profile->CurrentProfile, 1, sizeof(profile->CurrentProfile), file);
	fclose(file);
}

// BW1W120 005dea60 BW1M119 0137a7f0
void PlayerSymbol::RebuildLocalTattoo(PlayerProfile* profile, Creature* creature, int player_number,
                                      bool32_t use_tattoo_texture, char* tattoo_file_name)
{
	LH3DTexture* tattoo = use_tattoo_texture ? TattooTexture : OriginalSymbolTexture;
	LH3DSurfDesc tattooSurface;
	LH3DSurfDesc symbolsSurface;
	tattoo->Lock(&tattooSurface);
	if (profile != NULL && tattooSurface.Surface != NULL)
	{
		if (SymbolsTexture->Lock(&symbolsSurface) && symbolsSurface.Surface != NULL)
		{
			if (profile->UserDataFlags & PLAYER_SYMBOL_USER_DATA_FLAG)
			{
				UncompressBlock(&symbolsSurface, player_number, (unsigned char*)profile + sizeof(PlayerProfile));
			}
			else
			{
				CopySymbol(&symbolsSurface, &tattooSurface, profile->PlayerSymbol, player_number);
			}
			if (tattoo_file_name != NULL)
			{
				WriteTattooFile(tattoo_file_name, profile, &symbolsSurface, player_number);
			}
			SaveSymbols(&symbolsSurface, PLAYER_SYMBOLS_ALPHA_PATH, PLAYER_SYMBOLS_PATH);
			if (SymbolsTexture->VRAMTex != NULL)
			{
				LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
				SymbolsTexture->YouLostYourVRAM();
				vram->Texture = NULL;
			}
		}
		SymbolsTexture->Unlock();
	}
	if (creature != NULL && tattooSurface.Surface != NULL && creature->TattooData != NULL)
	{
		unsigned char* tattoo_data = (unsigned char*)creature->TattooData;
		uint32_t*      offsets = (uint32_t*)(tattoo_data + PLAYER_SYMBOL_TATTOO_DATA_OFFSETS_START);
		for (int slot = 0; slot < GTATTOO_SLOT_COUNT; slot++)
		{
			const TattooInfo& info = creature->Tattoos[slot];
			if (info.Slot >= GTATTOO_SLOT_COUNT)
			{
				continue;
			}
			if (tattoo_data[PLAYER_SYMBOL_TATTOO_DATA_USED_OFFSET] & (1 << slot))
			{
				GTattoo::AddCompressTattoo(player_number, slot, tattoo_data + offsets[slot]);
			}
			else
			{
				GTattoo::AddDefaultTattoo(player_number, info.Type, slot, &tattooSurface);
			}
		}
	}
	tattoo->Unlock();
}

// Draws one of the computer tribes' symbols, saved as a square of 4-bit alpha levels, into the player's slot.
// BW1W120 005e1440 BW1M119 01377440
static void CopyBlockComputerSymbol(LH3DSurfDesc* surface, int symbol, int player)
{
	if (symbol < 0)
	{
		symbol = 0;
	}
	else if (symbol > PLAYER_SYMBOL_COMPUTER_FILE_COUNT - 1)
	{
		symbol = PLAYER_SYMBOL_COMPUTER_FILE_COUNT - 1;
	}
	const char*  path = LH3DTexture::g_b_use_low_res ? ComputerSymbolLowResFiles[symbol] : ComputerSymbolFiles[symbol];
	unsigned int length;
	if (LHFileLength(path, &length) != LH_OK)
	{
		return;
	}
	unsigned char* data = (unsigned char*)AllocZeroed(length);
	LHLoadData((char*)path, data, length, NULL);
	int            size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_COMPUTER_HALF_SIZE : PLAYER_SYMBOL_SIZE;
	int            stride = surface->Pitch / 2;
	uint16_t*      slot = (uint16_t*)surface->Surface + (player / PLAYER_SYMBOLS_PER_ROW) * size * stride +
	                      (player % PLAYER_SYMBOLS_PER_ROW) * size;
	unsigned char* source = data;
	for (int y = 0; y < size; y++)
	{
		for (int x = 0; x < size; x++)
		{
			slot[x] = (uint16_t)((*source++ >> 4) * PLAYER_SYMBOL_NIBBLE_REPEAT);
		}
		slot += stride;
	}
	if (data != NULL)
	{
		LH3DMem::Free(data);
	}
}

// BW1W120 005e15b0 BW1M119 inlined
void PlayerSymbol::UpdateComputerSymbol(int player_number, int symbol)
{
	LH3DSurfDesc surface;
	if (SymbolsTexture->Lock(&surface) && surface.Surface != NULL)
	{
		CopyBlockComputerSymbol(&surface, symbol, player_number);
		SaveSymbols(&surface, PLAYER_SYMBOLS_ALPHA_PATH, PLAYER_SYMBOLS_PATH);
		if (SymbolsTexture->VRAMTex != NULL)
		{
			LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
			SymbolsTexture->YouLostYourVRAM();
			vram->Texture = NULL;
		}
	}
	SymbolsTexture->Unlock();
}

// Rebuilds the symbol atlas from every player's tattoo, once all the players are known.
// BW1W120 005def00 BW1M119 0137a500
void PlayerSymbol::CreateFinalTextureSymbols()
{
	char tattoo_path[MAX_PATH];
	GetTempPathA(PLAYER_SYMBOL_TEMP_PATH_LENGTH, tattoo_path);
	strcat(tattoo_path, PLAYER_SYMBOL_USER_LOGO_FILE);

	for (unsigned int player_number = 0; player_number < PLAYER_SYMBOL_PLAYER_COUNT; player_number++)
	{
		GPlayer* player = GGame::g_game->GetPlayer(player_number);
		if (player != NULL && player->type == PLAYER_TYPE_COMPUTER)
		{
			int symbol = (int)player_number - 1;
			if (GGame::g_game->LandNumber == PLAYER_SYMBOL_LAND_TWO_NUMBER &&
			    player_number == PLAYER_SYMBOL_SECOND_PLAYER)
			{
				symbol = player_number;
			}
			if (GGame::g_game->LandNumber == PLAYER_SYMBOL_LAND_FOUR_NUMBER &&
			    player_number == PLAYER_SYMBOL_SECOND_PLAYER)
			{
				symbol = 2;
			}
			UpdateComputerSymbol(player_number, symbol);
			continue;
		}
		GInterfaceStatus* status = player != NULL ? player->GetLeaderInterfaceStatus() : NULL;
		if (status == NULL)
		{
			continue;
		}
		PlayerProfile* profile = NULL;
		if (GGame::g_game->network.session != NULL)
		{
			profile = (PlayerProfile*)GGame::g_game->network.session->GetUserData(status->GetInterface()->player);
		}
		PlayerProfile* local_profile = NULL;
		if (player_number == GGame::g_game->MyPlayer()->GetPlayerNumber() &&
		    status == GGame::g_game->MyInterfaceStatus())
		{
			RebuildLocalTattoo(&PlayerProfile::Profile, NULL, GGame::g_game->MyPlayer()->GetPlayerNumber(), true, NULL);
			local_profile = (PlayerProfile*)NEW(PLAYER_SYMBOL_PROFILE_ALLOCATION_LINE)
				uint8_t[sizeof(PlayerProfile) + PLAYER_SYMBOL_PROFILE_SYMBOL_BYTES];
			memcpy(local_profile, &PlayerProfile::Profile, sizeof(PlayerProfile));
			local_profile->UserDataFlags = 0;
			uint32_t local_symbol = PlayerProfile::Profile.PlayerSymbol;
			if (PlayerSymbol::SymbolPixels[local_symbol] != NULL)
			{
				local_profile->UserDataFlags = PLAYER_SYMBOL_USER_DATA_FLAG;
				unsigned char* symbol_data = (unsigned char*)local_profile + sizeof(PlayerProfile);
				memset(symbol_data, PLAYER_SYMBOL_EMPTY_BYTE, PLAYER_SYMBOL_PROFILE_SYMBOL_BYTES);
				CompressSymbol(symbol_data, local_symbol);
			}
			profile = local_profile;
		}
		if (profile != NULL)
		{
			Creature* creature = player->creature.Get();
			bool      is_local_leader = status == GGame::g_game->MyInterfaceStatus();
			RebuildLocalTattoo(profile, creature, player_number, false, is_local_leader ? tattoo_path : NULL);
		}
		delete[] (uint8_t*)local_profile;
	}
	LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
	if (vram != NULL)
	{
		SymbolsTexture->YouLostYourVRAM();
		vram->Texture = NULL;
	}
}
