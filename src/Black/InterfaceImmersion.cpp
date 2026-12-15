#include <Black/ControlHand.h>
#include <Black/Game.h>
#include <Black/Interface.h>
#include <Lionhead/LH3DLib/development/Leash.h>
#include <Black/InterfaceStatus.h>
#include <Black/HelpProfile.h>
#include <Black/LeashStatus.h>
#include <Black/Creature.h>
#include <Black/Game3DObject.h>

#define LEASH_HALF                    0.5f
#define LEASH_SECONDS_PER_MILLISECOND 0.001f
#define LEASH_HIDE_FIZZ_LEVEL         0.4f

namespace
{
const float LEASH_TEXTURE_SCALE = 2.5f;

const float EVIL_LEASH_TEXTURE_V0 = 0.375f;

const float EVIL_LEASH_TEXTURE_V1 = 0.5f;

const float EVIL_LEASH_RADIUS = 0.15f;

const float GOOD_LEASH_TEXTURE_V0 = 0.25f;

const float GOOD_LEASH_TEXTURE_V1 = 0.375f;

const float GOOD_LEASH_RADIUS = 0.225f;

const float ROPE_LEASH_TEXTURE_V0 = 0.125f;

const float ROPE_LEASH_TEXTURE_V1 = 0.25f;

const float ROPE_LEASH_RADIUS = 0.15f;
}

// BW1W120 005d8320 BW1M119 010935d0
void GInterface::UpdateCollideImmersion() {}

// BW1W120 005d8610 BW1M119 0136f3c0
bool32_t GInterface::IsImmersionPlaying(IMMERSION_EFFECT_TYPE type)
{
	return false;
}

// BW1W120 005d89f0 BW1M119 0136f2e0
void GInterface::ActualStartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long iterations) {}

// BW1W120 005d8a10 BW1M119 0136f240
void GInterface::StartImmersion(IMMERSION_EFFECT_TYPE type, unsigned long iterations) {}

// BW1W120 005d8a80 BW1M119 0136f1a0
void GInterface::StopImmersion(IMMERSION_EFFECT_TYPE type) {}

// BW1W120 005d8af0 BW1M119 0136f110
void GInterface::StopAllImmersion() {}

// BW1W120 005d8d00 BW1M119 0136f050
void GInterface::SetPeriodAndDurationKeepingRatio(IMMERSION_EFFECT_TYPE type, float period) {}

// Where the far end of the leash is: on whatever it is attached to, else on the hand.
// BW1W120 005d8ea0 BW1M119 0136ffa0
void GInterface::GetLeashStartPoint(LHPoint* point, bool use_safe_buffer)
{
	GameThingWithPos* attached = status->LeashStatus->ObjectAttachedTo;
	if (attached == NULL)
	{
		if (GGame::g_game->MyInterface() != this)
		{
			*point = status->CameraPos;
		}
		else if (use_safe_buffer)
		{
			*point = status->ReportedHandPos;
		}
		else
		{
			*point = hand.Get()->TransformedMatrices[0].GetPos();
		}
		return;
	}
	if (attached->IsCreature())
	{
		LH3DCreature* creature3d = static_cast<Creature*>(attached)->GetCreature3D();
		LHMatrix*     matrices = use_safe_buffer ? creature3d->SafeBuffer0 : creature3d->TransformedMatrices;
		*point = matrices[creature3d->HeadGrowBone].GetPos();
		return;
	}
	if (!attached->IsObject())
	{
		*point = attached->Pos.GetLHPoint();
		point->y += attached->GetHeight() * LEASH_HALF;
		return;
	}
	Object*        object = static_cast<Object*>(attached);
	MultiMapFixed* building = object->AsMultiMapFixed();
	if (building != NULL && building->GetPercentBuilt() <= LEASH_HALF)
	{
		*point = object->Pos.GetLHPoint();
		return;
	}
	LHMatrix  world_matrix;
	LHMatrix* matrix;
	if (object->Game3dObject != NULL && !use_safe_buffer)
	{
		matrix = &object->Game3dObject->matrix;
	}
	else
	{
		object->GetWorldMatrix(&world_matrix);
		matrix = &world_matrix;
	}
	LHPoint base = matrix->GetPos();
	float   along_up = object->GetHeight() * LEASH_HALF / object->GetScale();
	point->x = base.x + matrix->m[3] * along_up;
	point->y = base.y + matrix->m[4] * along_up;
	point->z = base.z + matrix->m[5] * along_up;
}

// Moves the leashes of everybody who is holding one.
// BW1W120 005d9130 BW1M119 01033f60
void GInterface::UpdateAllLeashes()
{
	GGame* game = GGame::g_game;
	float  seconds = game->TimeInc * LEASH_SECONDS_PER_MILLISECOND;

	GPlayer* player = NULL;
	while ((player = game->GetNextPlayer(player)) != NULL)
	{
		GInterfaceStatus* interface_status = NULL;
		while ((interface_status = player->GetNextInterfaceStatus(interface_status)) != NULL)
		{
			if (interface_status->LeashStatus->Activated && player->GetCreature() != NULL)
			{
				LH3DCreature* creature3d = player->GetCreature()->GetCreature3D();
				LHPoint       creature_point = creature3d->TransformedMatrices[creature3d->HeadGrowBone].GetPos();
				LHPoint       start_point;
				interface_status->GetInterface()->GetLeashStartPoint(&start_point, false);
				interface_status->GetInterface()->LocalLeash->Update(&creature_point, &start_point, seconds);
			}
		}
	}

	GInterface* my_interface = game->MyInterface();
	if (my_interface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
	{
		GameThingWithPos* attached = my_interface->status->LeashStatus->ObjectAttachedTo;
		LHPoint           hand_point = my_interface->hand.Get()->position;
		LH3DCreature*     creature3d = game->MyPlayer()->GetCreature()->GetCreature3D();
		if (attached != NULL)
		{
			LHPoint attached_point = attached->Pos.ConvertToLHPoint();
			LHPoint creature_point = creature3d->TransformedMatrices[creature3d->HeadGrowBone].GetPos();
			my_interface->Leash0x19c->Update(&creature_point, &hand_point, seconds);
			my_interface->Leash0x1a0->Update(&attached_point, &hand_point, seconds);
		}
	}
}

// BW1W120 005d9310 BW1M119 01034250
void GInterface::DrawAllLeashes()
{
	GGame*      game = GGame::g_game;
	GInterface* my_interface = game->MyInterface();

	GPlayer* player = NULL;
	while ((player = game->GetNextPlayer(player)) != NULL)
	{
		GInterfaceStatus* interface_status = NULL;
		while ((interface_status = player->GetNextInterfaceStatus(interface_status)) != NULL)
		{
			if (!interface_status->LeashStatus->Activated)
			{
				continue;
			}
			bool32_t hidden_by_script = !game->script->DrawLeash;
			if (game->help_system->WideScreen && game->help_system->WideScreenControl && hidden_by_script)
			{
				continue;
			}
			GInterface* leash_interface = interface_status->GetInterface();
			if (leash_interface == my_interface && player->GetRenderHand()->CursorOn && hidden_by_script)
			{
				continue;
			}
			if (player == game->MyPlayer() && my_interface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
			{
				continue;
			}
			Creature* creature = player->GetCreature();
			if (creature == NULL || creature->GetFizzCurr() < LEASH_HIDE_FIZZ_LEVEL || player == game->MyPlayer())
			{
				leash_interface->LocalLeash->Draw();
			}
		}
	}

	if (game->script->DrawLeash && my_interface->ActionState == INTERFACE_ACTION_STATE_LEASH_INTERACT)
	{
		my_interface->Leash0x19c->Draw();
		my_interface->Leash0x1a0->Draw();
	}
}

// BW1W120 005d94a0 BW1M119 01033e80
void GInterface::UpdateLocalLeashesFromInterfaceStatus()
{
	GPlayer* player = NULL;
	while ((player = GGame::g_game->GetNextPlayer(player)) != NULL)
	{
		GInterfaceStatus* interface_status = NULL;
		while ((interface_status = player->GetNextInterfaceStatus(interface_status)) != NULL)
		{
			if (interface_status->LeashStatus->Activated)
			{
				interface_status->GetInterface()->SetLocalLeashFromInterfaceStatus();
			}
		}
	}
}

// BW1W120 005d9510 BW1M119 inlined
void GInterface::SetLocalLeashFromInterfaceStatus()
{
	GLeashStatus* leash_status = status->LeashStatus;
	LocalLeash->RestLength = leash_status->HalfLeashLength;
	LocalLeash->TautLength = leash_status->LeashLength;
	LocalLeash->TextureScale = LEASH_TEXTURE_SCALE;
	LocalLeash->UnusedStyleFlag = false;
	switch (leash_status->LeashType)
	{
	case LEASH_TYPE_EVIL:
		LocalLeash->TextureV0 = EVIL_LEASH_TEXTURE_V0;
		LocalLeash->TextureV1 = EVIL_LEASH_TEXTURE_V1;
		LocalLeash->Radius = EVIL_LEASH_RADIUS;
		break;
	case LEASH_TYPE_GOOD:
		LocalLeash->TextureV0 = GOOD_LEASH_TEXTURE_V0;
		LocalLeash->TextureV1 = GOOD_LEASH_TEXTURE_V1;
		LocalLeash->Radius = GOOD_LEASH_RADIUS;
		break;
	default:
		LocalLeash->TextureV0 = ROPE_LEASH_TEXTURE_V0;
		LocalLeash->TextureV1 = ROPE_LEASH_TEXTURE_V1;
		LocalLeash->Radius = ROPE_LEASH_RADIUS;
		break;
	}
}

// BW1W120 005d95e0 BW1M119 0136f9b0
float GInterface::GetLocalLeashAppliedForce()
{
	return LocalLeash->Tautness;
}
