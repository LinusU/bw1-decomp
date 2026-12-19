#include "ParticleConstants.h"
#include "HalfLifeConstants.h"
#include "MagicFireBall.h"
#include "MagicFireBallInfo.h"
#include "Game.h"
#include "PSysAtomCore.h"
#include "PSysRules.h"
#include "Audio.h"
#include "GameOSFile.h"
#include "Global.h"
#include "Interface.h"
#include "InterfaceStatus.h"
#include "Landscape.h"
#include "MagicInfo.h"
#include "PSysManager.h"
#include "Player.h"
#include "Spell.h"
#include "SpellSeed.h"
#include "SpellSeedInfo.h"
#include <chlasm/AudioSFX.h>
#include <chlasm/LHSample.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <windows.h> /* For GetTickCount */

#define FIREBALL_RADIUS_SCALE            1.0f
#define FIREBALL_HEAT_CAPACITY_SCALE     0.0625f
#define FIREBALL_PASS_BY_DISTANCE_SQ     1600.0f
#define FIREBALL_PASS_BY_SPEED_SQ        400.0f
#define FIREBALL_PASS_BY_SAMPLES         5
#define FIREBALL_COLLISION_MIN_ALPHA     30
#define FIREBALL_LANDSCAPE_TO_MAP        6553.6
#define FIREBALL_SPELL_SEED_CHANT_MARGIN 1.0f

GMagicFireBallInfo GMagicFireBallInfo::Infos[MAGIC_FIREBALL_TYPE_LAST];

uint32_t MagicFireBall::GetSaveType()
{
	return GAME_THING_TYPE_MAGIC_FIREBALL;
}

void MagicFireBall::InsertMapObject() {}

void MagicFireBall::Draw() {}

GBaseInfo* GMagicFireBallInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = MAGIC_FIREBALL_TYPE_LAST;
	return Infos;
}

bool32_t MagicFireBall::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeSetOnFire(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeStompedOnByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeThrownByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBePutInAStoragePit(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeDestroyedByStoning(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeStonedAndEatenByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeExaminedByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBeFoughtByCreature(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanActAsAContainer(Creature* creature)
{
	return false;
}

bool32_t MagicFireBall::CanBecomeAPhysicsObject()
{
	return false;
}

char* MagicFireBall::GetDebugText()
{
	return "FireBall:";
}

uint32_t MagicFireBall::SaveObject(LHOSFile&, const MapCoords*)
{
	return 0;
}

MagicFireBall::~MagicFireBall() {}

// BW1W120 00682910 BW1M119 014066a0
GMagicFireBallInfo::~GMagicFireBallInfo() {}

// BW1W120 00682950 BW1M119 01017bf0
void MagicFireBall::DrawCollisions()
{
	for (MagicFireBall* fire_ball = GGame::g_game->GameLists.MagicFireBalls.head; fire_ball != NULL;
	     fire_ball = fire_ball->next.Get())
	{
		fire_ball->DrawCollision();
	}
}

// BW1W120 00682c30 BW1M119 01406ff0
void MagicFireBall::ToBeDeleted(int delete_now)
{
	if (Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	if (Atom != NULL)
	{
		const AttatchFireBallToAtom* attach_rule;
		Atom->Collection->FindModifier(attach_rule);
		if (attach_rule != NULL)
		{
			for (GJDoubleLinkList<BaseAtomModifierData>::Iterator it(Atom->ModifierData); !it.IsFinished(); it++)
			{
				if (it->Modifier == attach_rule)
				{
					static_cast<AttatchFireBallToAtom::AtomData*>(it.GetRef())->FireBall = NULL;
					break;
				}
			}
		}
		Atom->Collection->DeleteFromAtomList(Atom);
	}
	GGame::g_game->GameLists.MagicFireBalls.Remove(this);
	Object::ToBeDeleted(delete_now);
}

POWER_UP_TYPE PSysManager::GetPowerUpLevel()
{
	if (OwnerSpell != NULL)
	{
		return static_cast<Spell*>(OwnerSpell)->GetMagicInfo()->PowerUpType;
	}
	return POWER_UP_TYPE_NONE;
}

MagicFireBall::MagicFireBall() : Object()
{
	Atom = NULL;
	field_0x58 = true;
}

MagicFireBall::MagicFireBall(const MapCoords& coords, const GMagicFireBallInfo* info, AtomCore* atom)
	: Object(coords, info)
{
	Atom = NULL;
	field_0x58 = true;
	GGame::g_game->GameLists.MagicFireBalls.AddToFirst(this);
	Atom = atom;
}

MagicFireBall* MagicFireBall::Create(const MapCoords& coords, const GMagicFireBallInfo* info, AtomCore* atom)
{
	MagicFireBall* fire_ball = NEW(46) MagicFireBall(coords, info, atom);
	if (fire_ball == NULL)
	{
		return NULL;
	}
	fire_ball->CallVirtualFunctionsForCreation(coords);
	PSysManager* manager = atom->Collection->Manager;
	Spell*       spell = static_cast<Spell*>(manager->OwnerSpell);
	GameThing*   source = spell != NULL ? spell->creator.Get() : NULL;
	fire_ball->SetTemperature(manager->ProcessInfo.Strength * info->field_0x100, source);
	if (spell != NULL)
	{
		fire_ball->field_0x58 = !spell->IsScriptCasting();
	}
	else
	{
		fire_ball->field_0x58 = true;
	}
	return fire_ball;
}

bool32_t MagicFireBall::IsMagicFireBall()
{
	return true;
}

GPlayer* MagicFireBall::GetPlayer()
{
	if (Atom != NULL)
	{
		return Atom->Collection->Manager->GetPlayer();
	}
	return GGame::g_game->MyPlayer();
}

float MagicFireBall::Get2DRadius()
{
	return GetScale() * FIREBALL_RADIUS_SCALE;
}

float MagicFireBall::GetHeight()
{
	return Get2DRadius();
}

float MagicFireBall::GetHeatCapacity()
{
	float radius = GetHeight();
	float area = radius * radius * FIREBALL_HEAT_CAPACITY_SCALE;
	float capacity = Object::GetHeatCapacity() * area;
	if (Atom != NULL)
	{
		return capacity * Atom->Collection->Manager->ProcessInfo.Strength;
	}
	return capacity * 1.0f;
}

void MagicFireBall::GetFireGPHXDrawn(bool* draw_flames, bool* draw_smoke, bool* draw_steam, bool* draw_light)
{
	*draw_flames = false;
	*draw_steam = true;
	*draw_smoke = false;
	*draw_light = false;
}

float MagicFireBall::GetRainCoolingMultiplier()
{
	if (field_0x58)
	{
		return Object::GetRainCoolingMultiplier();
	}
	return 0.0f;
}

bool32_t MagicFireBall::ValidForPlaceInHand(GInterfaceStatus* status)
{
	if (status != NULL && status->GetPlayer() == GetPlayer())
	{
		return false;
	}
	return true;
}

static bool32_t PutFireBallInHand(MagicFireBall* fire_ball, GInterfaceStatus* status)
{
	if (!status->IsHandReadyForObject())
	{
		return false;
	}
	if (!fire_ball->ValidForPlaceInHand(status))
	{
		return false;
	}
	SpellSeed* seed = SpellSeed::Create(fire_ball->Pos, &GSpellSeedInfo::Infos[SPELL_SEED_TYPE_FIRE], status,
	                                    POWER_UP_TYPE_NONE, FIREBALL_SPELL_SEED_CHANT_MARGIN);
	if (seed == NULL)
	{
		return false;
	}
	status->PlaceObjectInMagicHand(seed);
	seed->SetWaitBeforeActive(false);
	seed->AddToChantStore(seed->GetChantNeededForSpellSeed(seed->PowerUp));
	return true;
}

bool32_t MagicFireBall::DeleteAndPutIntoSpellSeed(SpellSeed* seed)
{
	const GMagicFireBallInfo* fire_ball_info = static_cast<const GMagicFireBallInfo*>(info);
	seed->PSysPower = (fire_ball_info->field_0x108 + 1.0f) * seed->PSysPower;
	ToBeDeleted(0);
	return true;
}

uint32_t MagicFireBall::InterfaceValidToTap(GInterfaceStatus* status)
{
	return 1;
}

uint32_t MagicFireBall::InterfaceTap(GInterfaceStatus* status)
{
	if (PutFireBallInHand(this, status) == 1)
	{
		ToBeDeleted(0);
		return 1;
	}
	return 0;
}

bool32_t MagicFireBall::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	if (PutFireBallInHand(this, status))
	{
		ToBeDeleted(0);
	}
	return false;
}

void MagicFireBall::DrawCollision()
{
	if (Atom != NULL && Atom->Colour.a > FIREBALL_COLLISION_MIN_ALPHA)
	{
		LHPoint position = *(LHPoint*)&Atom->LastDrawPosInfo.Transform._41;
		float   radius = Atom->Scale * Atom->BaseScale;
		GGame::g_game->MyInterface();
		GInterface::SendInvisibleDrawCollision(this, &position, radius);
	}
	if (fire_effect.Get() != NULL)
	{
		DrawFireEffect();
	}
}

bool32_t MagicFireBall::Save(GameOSFile& file)
{
	if (!Object::Save(file))
	{
		return false;
	}
	file.WriteSafe(reinterpret_cast<PSysBase* const&>(Atom));
	file.WriteSafe((uint8_t&)field_0x58);
	return true;
}

bool32_t MagicFireBall::Load(GameOSFile& file)
{
	if (!Object::Load(file))
	{
		return false;
	}
	file.ReadSafe((PSysBase*&)Atom);
	file.ReadSafe((uint8_t&)field_0x58);
	return true;
}

AttatchFireBallToAtom::AtomData::~AtomData()
{
	if (FireBall.Pointer != NULL)
	{
		FireBall.Pointer->Atom = NULL;
		FireBall.Pointer->ToBeDeleted(0);
	}
}

bool AttatchFireBallToAtom::ModifyAtomCollection(AtomCollection* collection) const
{
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		AtomData* data;
		atom->GetModifierData(this, data);
		if (data->FirstUpdate)
		{
			data->FirstUpdate = false;
			LH3DMapCoords coords;
			coords.x = (long)(atom->LocalPos.x * FIREBALL_LANDSCAPE_TO_MAP);
			coords.z = (long)(atom->LocalPos.z * FIREBALL_LANDSCAPE_TO_MAP);
			coords.altitude = 0.0f;
			POWER_UP_TYPE level = collection->Manager->GetPowerUpLevel();
			data->FireBall =
				MagicFireBall::Create((const MapCoords&)coords, &GMagicFireBallInfo::Infos[level == 0], atom);
		}
		if (data->FireBall.Pointer != NULL)
		{
			data->FireBall.IsValid();
		}
		MagicFireBall* fire_ball = data->FireBall.Pointer;
		if (fire_ball != NULL)
		{
			LHPoint    local = atom->LocalPos;
			MapCoords& pos = fire_ball->Pos;
			pos.x = (long)(local.x * FIREBALL_LANDSCAPE_TO_MAP);
			pos.z = (long)(local.z * FIREBALL_LANDSCAPE_TO_MAP);
			pos.altitude = 0.0f;
			pos.altitude = local.y - LH3DIsland::GetAltitude((LH3DMapCoords&)pos);
			fire_ball->SetScale(atom->Scale * atom->BaseScale);
			const GMagicFireBallInfo* fire_ball_info = static_cast<const GMagicFireBallInfo*>(fire_ball->info);
			if (fire_ball->GetTemperature() < fire_ball_info->field_0x104)
			{
				atom->HasBeenDeflected = true;
			}
			GGame::g_game->GetCamera();
			LHPoint camera = LH3DTech::g_camera.pos;
			LHPoint last(atom->LastDrawPosInfo.Transform._41 - camera.x, atom->LastDrawPosInfo.Transform._42 - camera.y,
			             atom->LastDrawPosInfo.Transform._43 - camera.z);
			if (last.x * last.x + last.y * last.y + last.z * last.z < FIREBALL_PASS_BY_DISTANCE_SQ)
			{
				LHPoint current(atom->DrawPosInfo.Transform._41 - camera.x, atom->DrawPosInfo.Transform._42 - camera.y,
				                atom->DrawPosInfo.Transform._43 - camera.z);
				if (current.x * current.x + current.y * current.y + current.z * current.z >
				    FIREBALL_PASS_BY_DISTANCE_SQ)
				{
					LHPoint velocity = atom->Velocity;
					if (velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z >
					    FIREBALL_PASS_BY_SPEED_SQ)
					{
						GGlobal::Global.audio->PlaySoundEffect(
							NULL, LH_SAMPLE_G_FIREBALLPAST_01 + GetTickCount() % FIREBALL_PASS_BY_SAMPLES, 2, 0, 0, 0,
							AUDIO_SFX_BANK_TYPE_IN_GAME);
					}
				}
			}
		}
	}
	return true;
}
