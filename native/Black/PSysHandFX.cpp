// Native, non-matching implementations of the hand effects that upstream has not decompiled yet.
#include <math.h>

#include <Lionhead/LH3DLib/development/LH3DAnim.h> /* For LH3DAnim::GetGraspPoint */
#include <Lionhead/LH3DLib/development/LH3DComplexObject.h>
#include <Lionhead/LH3DLib/development/LH3DGJAnimVolFX.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h> /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LHLib/ver5.0/LHWin.h>           /* For NEW */

#include <Black/Creature3D.h>
#include <Black/Game.h>
#include <Black/GJUtils.h>
#include <Black/Interface.h>
#include <Black/InterfaceStatus.h>
#include <Black/Object.h>
#include <Black/Player.h>
#include <Black/PSysHandFX.h>

#define MILLISECONDS_TO_SECONDS  0.001f
#define HAND_FX_HELD_OBJECT_GLOW 0.8f
#define HAND_FX_GLOW_VISIBLE     0.01f

#define HAND_GLOW_MESH                  0x20d
#define HAND_GLOW_MATERIAL_TYPE         3
#define HAND_GLOW_INTENSITY             2.0f
#define HAND_GLOW_U_SPEED               2.0f
#define HAND_GLOW_V_SPEED               0.2f
#define HAND_GLOW_HEAD_SPIN_SPEED       1.0f
#define HAND_GLOW_HEAD_HEIGHT           1.3f
#define HAND_GLOW_HEAD_HEIGHT_PER_SIZE  15.0f
#define HAND_GLOW_SHADOW_SCALE          1.0f
#define HAND_GLOW_MIRROR                -1.0f
#define HAND_GLOW_ROTATION_ENTRIES      9
#define HAND_GLOW_MIRRORED_ENTRIES_FROM 6
#define HAND_GLOW_LEVELS                5
#define HAND_GLOW_LEVEL_STEP            0.25f
#define HAND_GLOW_POWER_PER_LEVEL       2.0f
#define HAND_GLOW_FULL_SCALE            1.0f
#define HAND_GLOW_FULL_TIME             1.0f

enum HAND_GLOW_BODY_PART
{
	HAND_GLOW_BODY_PART_LEFT_HAND = HAND_GLOW_TYPE_0,
	HAND_GLOW_BODY_PART_BELLY = HAND_GLOW_TYPE_1,
	HAND_GLOW_BODY_PART_RIGHT_HAND = HAND_GLOW_TYPE_2,
	HAND_GLOW_BODY_PART_HEAD = HAND_GLOW_TYPE_3,
};

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

// BW1W120 0068cb10 BW1M119 01417680
PHandFX::PHandFX()
{
	BandMesh = NULL;
	field_0x8 = 0;
	field_0xc = 10.0f;
	field_0x10 = 100.0f;
	field_0x14 = 12.0f;
	field_0x18 = 10.0f;
	field_0x1c = 40.0f;
	field_0x20 = 15;
	field_0x21 = 3;
	field_0x22 = 50;
	field_0x23 = 5;
	field_0x24 = 3.5f;
	field_0x28 = 1.0f;
	field_0x2c = 6.0f;
	field_0x30 = 0.3f;
	field_0x34 = 120;
	field_0x35 = 20;
	field_0x36 = 130;
	field_0x37 = 20;
	field_0x38 = 0.85f;
	field_0x3c = 4.0f;
	field_0x40 = 0.5f;
	field_0x54 = 0;
	field_0x58 = 0;
	field_0x5c = -20.0f;
	field_0x60 = 0x20;
	field_0x64 = 0;
	field_0x68 = 0;
	field_0x6c = 0;
	field_0x70 = 0;
	field_0x71 = 0;
}

// BW1W120 0068c9d0 BW1M119 01417a90
HandFX* PSysHandFX::CreateHandFX()
{
	PHandFX* fx = NEW(147) PHandFX();
	if (fx->BandMesh == NULL)
	{
		MaterialProperties props = {true, false, true, true, true};
		fx->BandMesh = GJUtils::GetSharedMesh(".\\data\\spells\\meshes\\Power_Up_Band.L3d", props);
	}
	return (HandFX*)fx;
}

// Only the plain hand is native so far; the glow, the charging of a spell and the bands round the hand trap.
// BW1W120 0068d0c0 BW1M119 0107cc90
void PHandFX::Draw(float time)
{
	GInterface*       my_interface = GGame::g_game->MyInterface();
	GInterfaceStatus* status = my_interface->status;
	GPlayer*          player = status->GetPlayer();

	field_0x54 = 0;
	if (status->HandHoldingSomething)
	{
		Object* object = status->GetFirstObjectInCurrentHand();
		if (object->info->type == OBJECT_TYPE_MAGIC || object->info->type == OBJECT_TYPE_MAGIC_LIVING ||
		    object->IsSpellSeed() != NULL)
		{
			field_0x54 = HAND_FX_HELD_OBJECT_GLOW;
		}
	}

	field_0x70 = field_0x71;
	field_0x71 = player->GetHasSpellCharging(status);
	if (field_0x70 && !field_0x71)
	{
		my_interface->StopImmersion(IMMERSION_EFFECT_TYPE_MISC_HEART);
	}
	if (field_0x71)
	{
		bw1_trap_missing_function("PHandFX::Draw while a spell charges [BW1W120 0068d0c0]");
	}
	if (field_0x54 > HAND_FX_GLOW_VISIBLE)
	{
		bw1_trap_missing_function("PHandFX::Draw glow of the hand [BW1W120 0068d0c0]");
	}
	if (BandMesh == NULL || PermBands.First != NULL || Bands.First != NULL)
	{
		bw1_trap_missing_function("PHandFX::Draw bands round the hand [BW1W120 0068d0c0]");
	}
}

// BW1W120 0068dd60 BW1M119 0101e350
void PHandFX::DrawHandFX()
{
	if (GGame::g_game->GameFlags & GAME_FLAG_PAUSED)
	{
		Draw(0.0f);
	}
	else
	{
		Draw(LH3DTech::g_game_time_inc * MILLISECONDS_TO_SECONDS);
	}
}

// BW1W120 0068cac0 BW1M119 inlined
PHandFX__Band::~PHandFX__Band()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
}

// BW1W120 0068cbc0 BW1M119 inlined
PHandFX::~PHandFX()
{
	if (BandMesh != NULL)
	{
		BandMesh = NULL;
	}
	while (PermBands.First != NULL)
	{
		PermBands.DeleteFromList(PermBands.First);
	}
	while (Bands.First != NULL)
	{
		Bands.DeleteFromList(Bands.First);
	}
}

// BW1W120 0068ca10 BW1M119 014179e0
void PHandFX::Release()
{
	if (this != NULL)
	{
		this->~PHandFX();
		operator delete(this);
	}
}

// BW1W120 0068e070 BW1M119 01416210
HandGlow::HandGlow()
{
	Power = 1.0f;
	Scale = 1.0f;
	Time = 0.0f;
	Object = LH3DObject::Create(LH3DObject::STATIC);
	Object->SetMesh(LH3DMesh::GetPackedMesh(HAND_GLOW_MESH), NULL, NULL);
	Object->SetEnvMap(LH3DObject::ENV_MAP_TYPE_DEFAULT);
	VolFX = LH3DGJAnimVolFX::Create(
		Object, GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)HAND_GLOW_MATERIAL_TYPE));
}

// BW1W120 0068e0f0 BW1M119 01416150
HandGlow::~HandGlow()
{
	if (Object != NULL)
	{
		Object->Release();
		Object = NULL;
	}
	if (VolFX != NULL)
	{
		VolFX->Release();
		VolFX = NULL;
	}
}

// BW1W120 0068e120 BW1M119 01415fa0
void HandGlow::DrawAt(const LHMatrix& matrix, float scale)
{
	Object->matrix = matrix;
	for (int i = 0; i < HAND_GLOW_ROTATION_ENTRIES; i++)
	{
		Object->matrix.m[i] *= Scale;
	}
	Object->scale = scale * Scale;
	if (VolFX != NULL)
	{
		VolFX->Intensity = HAND_GLOW_INTENSITY * Power;
		VolFX->USpeed = HAND_GLOW_U_SPEED;
		VolFX->VSpeed = HAND_GLOW_V_SPEED;
		VolFX->Material =
			GlobalTextures::GetAnimVolFXMaterial((GlobalTextures::VOL_FX_MAT_TYPE)HAND_GLOW_MATERIAL_TYPE);
		VolFX->Update(LH3DTech::g_delta_time * MILLISECONDS_TO_SECONDS);
		VolFX->AddDrawing();
	}
}

// BW1W120 0068e230 BW1M119 01415f00
HandGlows* HandGlows::Create()
{
	return NEW(925) HandGlows();
}

// BW1W120 0068e260 BW1M119 01415e00
void HandGlows::Release()
{
	if (this != NULL)
	{
		DeleteAll();
		operator delete(this);
	}
}

// BW1W120 0068e2a0 BW1M119 inlined
void HandGlows::DeleteAll()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL)
		{
			delete Glows[type];
			Glows[type] = NULL;
		}
	}
}

// BW1W120 0068e2d0 BW1M119 inlined
void HandGlows::Stop(HAND_GLOW_TYPE type)
{
	if (Glows[type] != NULL)
	{
		delete Glows[type];
		Glows[type] = NULL;
	}
}

// BW1W120 0068e300 BW1M119 01415cd0
void HandGlows::Start(HAND_GLOW_TYPE type)
{
	if (Glows[type] == NULL)
	{
		Glows[type] = HandGlow::Create();
	}
}

// A glow without a scale is no glow at all.
// BW1W120 0068e340 BW1M119 01415af0
void HandGlows::SetScalePowerTime(HAND_GLOW_TYPE type, float scale, float power, float time)
{
	if (scale == 0.0f)
	{
		Stop(type);
		return;
	}
	Start(type);
	Glows[type]->SetPower(power);
	Glows[type]->SetScale(scale);
}

// BW1W120 0068e3a0 BW1M119 01415a60
void HandGlows::GetScalePower(HAND_GLOW_TYPE type, float* scale, float* power)
{
	if (type >= 0 && type < HAND_GLOW_TYPE_LAST && Glows[type] != NULL)
	{
		*scale = Glows[type]->GetScale();
		*power = Glows[type]->GetPower();
		return;
	}
	*power = 0.0f;
	*scale = 0.0f;
}

// BW1W120 0068e3f0 BW1M119 01415990
bool HandGlows::IsAnyActive()
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		if (Glows[type] != NULL && Glows[type]->GetPower() > 0.0f)
		{
			return true;
		}
	}
	return false;
}

// Every glow sits at a bone of the creature: the hands, the belly or, spinning round, the head.
// BW1W120 0068e430 BW1M119 01415510
void HandGlows::Draw(LH3DCreature* creature)
{
	for (int type = 0; type < HAND_GLOW_TYPE_LAST; type++)
	{
		HandGlow* glow = Glows[type];
		if (glow == NULL)
		{
			continue;
		}

		LHMatrix* matrices = creature->TransformedMatrices;
		long      bone = 0;
		LHPoint   grasp(0.0f, 0.0f, 0.0f);
		switch (type)
		{
		case HAND_GLOW_BODY_PART_LEFT_HAND:
		case HAND_GLOW_BODY_PART_RIGHT_HAND:
			bone = type == HAND_GLOW_BODY_PART_LEFT_HAND ? creature->GetLeftHand() : creature->RightHand;
			LH3DAnim::GetGraspPoint(matrices, creature->GetMesh(), grasp, bone);
			break;
		case HAND_GLOW_BODY_PART_BELLY:
			bone = creature->BellyBone;
			break;
		case HAND_GLOW_BODY_PART_HEAD:
			bone = creature->HeadBone;
			break;
		}

		LHMatrix matrix = matrices[bone];
		matrix.NormaliseMatrixOnly();
		if (type == HAND_GLOW_BODY_PART_LEFT_HAND || type == HAND_GLOW_BODY_PART_RIGHT_HAND)
		{
			matrix._41 = grasp.x;
			matrix._42 = grasp.y;
			matrix._43 = grasp.z;
		}
		else if (type == HAND_GLOW_BODY_PART_HEAD)
		{
			glow->Time += LH3DTech::g_game_time_inc * HAND_GLOW_HEAD_SPIN_SPEED * MILLISECONDS_TO_SECONDS;
			float spin = glow->Time;
			matrix._11 = cosf(spin);
			matrix._12 = 0.0f;
			matrix._13 = sinf(spin);
			matrix._21 = 0.0f;
			matrix._22 = 1.0f;
			matrix._23 = 0.0f;
			matrix._31 = -sinf(spin);
			matrix._32 = 0.0f;
			matrix._33 = cosf(spin);
			matrix._41 = creature->DynamicShadow->matrix._41;
			matrix._42 = creature->DynamicShadow->matrix._42;
			matrix._43 = creature->DynamicShadow->matrix._43;
			matrix._42 += HAND_GLOW_HEAD_HEIGHT * creature->Size1 * HAND_GLOW_HEAD_HEIGHT_PER_SIZE;
		}

		float scale = HAND_GLOW_SHADOW_SCALE * creature->DynamicShadow->scale;
		for (int i = 0; i < HAND_GLOW_MIRRORED_ENTRIES_FROM; i++)
		{
			matrix.m[i] *= scale;
		}
		for (int i = HAND_GLOW_MIRRORED_ENTRIES_FROM; i < HAND_GLOW_ROTATION_ENTRIES; i++)
		{
			matrix.m[i] = matrix.m[i] * scale * HAND_GLOW_MIRROR;
		}
		glow->DrawAt(matrix, scale);
	}
}

// The creed of the creature glows the more the closer it is to the feeling of its sound, in steps of a quarter.
// BW1W120 0068e6e0 BW1M119 01415130
void LH3DCreature::UpdateHandGlows(LHSoundAction action)
{
	HAND_GLOW_TYPE type = HAND_GLOW_TYPE_0;
	if (action >= SOUND_ACTION_CREED_GLOW_RIGHT_0 && action <= SOUND_ACTION_CREED_GLOW_RIGHT_100)
	{
		type = HAND_GLOW_TYPE_2;
	}
	else if (action >= SOUND_ACTION_CREED_GLOW_CENTRE_0 && action <= SOUND_ACTION_CREED_GLOW_CENTRE_100)
	{
		type = HAND_GLOW_TYPE_1;
	}
	float level = 0.0f;
	if (action >= SOUND_ACTION_CREED_GLOW_LEFT_0 && action <= SOUND_ACTION_CREED_GLOW_CENTRE_100)
	{
		level = ((action - SOUND_ACTION_CREED_GLOW_LEFT_0) % HAND_GLOW_LEVELS) * HAND_GLOW_LEVEL_STEP;
	}

	if (Glows == NULL)
	{
		Glows = HandGlows::Create();
	}
	if (level == 0.0f)
	{
		Glows->Stop(type);
		return;
	}
	Glows->Start(type);
	Glows->SetScalePowerTime(type, HAND_GLOW_FULL_SCALE, level * HAND_GLOW_POWER_PER_LEVEL, HAND_GLOW_FULL_TIME);
}
