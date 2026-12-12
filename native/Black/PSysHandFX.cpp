// Native, non-matching implementations of the hand effects that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DTech.h>     /* For LH3DTech::g_game_time_inc */
#include <Lionhead/LHLib/ver5.0/LHWin.h>               /* For NEW */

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
	field_0x44 = 0;
	PowerUpLevel = 0;
	field_0x4c = 0;
	field_0x50 = 0;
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
	if (BandMesh == NULL || field_0x44 != 0 || field_0x4c != 0)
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
