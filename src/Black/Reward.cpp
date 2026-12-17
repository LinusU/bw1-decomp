#include "GameTimeConstants.h"
#include "Reward.h"
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include "RewardInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Town.h"
#include "Player.h"
#include "SpellSeedGraphic.h" /* For class SpellSeedGraphic */
#include "Game.h"             /* For class GGame */
#include "Landscape.h"        /* For class GLandscape */
#include "InterfaceStatus.h"  /* For class GInterfaceStatus */
#include "Global.h"           /* For class GGlobal */
#include "Audio.h"            /* For class GAudio */
#include "Game3DObject.h"     /* For class Game3DObject */
#include "CreatureInfo.h"
#include "MobileStaticInfo.h"
#include "ScaffoldInfo.h"
#include "SpellSeedInfo.h"
#include "MagicInfo.h"
#include "MobileStatic.h"
#include "OneOffSpellSeed.h"
#include "ParticleContainer.h"
#include "Pot.h"
#include "PSysGlobal.h"
#include "Rand.h"
#include "Scaffold.h"
#include "TownCentre.h"
#include "Workshop.h"
#include "Interface.h"
#include <Lionhead/LHAudio/ver7.0/LH_SamplePlayOptions.h>   /* For struct LH_SamplePlayOptions */
#include <chlasm/LHSample.h>                                /* For enum LH_SAMPLE */
#include <Lionhead/LH3DLib/development/LH3DCameraChecker.h> /* For class LH3DCameraChecker */
#include <Lionhead/LH3DLib/development/LH3DMath.h>          /* For PI_F */
#include <Lionhead/LH3DLib/development/LH3DSprite.h>        /* For struct LH3DSprite */
#include <Lionhead/LHLib/ver5.0/LHWin.h>                    /* For NEW */
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>

#define REWARD_ANIM_PATH         "Data\\MISC\\coffre.anm"
#define REWARD_CLOSED_MESH_PATH  "Data\\MISC\\chest0.l3d"
#define REWARD_OPEN_MESH_PATH    "Data\\MISC\\coffre.l3d"
#define REWARD_DUST_OFFSET_RANGE 2.0f
#define REWARD_DUST_SIZE         0.7f
#define REWARD_DUST_LAST_FRAME   15.0f
#define REWARD_DUST_MIN_SHADE    0.25f
#define REWARD_DUST_RED          212.0f
#define REWARD_DUST_GREEN        180.0f
#define REWARD_DUST_BLUE         140.0f

// BW1W120 00d50bf8
GRewardInfo GRewardInfo::Infos[REWARD_OBJECT_INFO_LAST];

// BW1W120 00d55468
GRewardProgress GRewardProgress::InfosGood[REWARD_INFO_PROGRESS_GOOD_LAST];

// BW1W120 00d506c8
GRewardProgress GRewardProgress::InfosEvil[REWARD_INFO_PROGRESS_EVIL_LAST];

Reward* Reward::FirstDrawn;

// BW1W120 00d55994
LH3DAnim* Reward::OpenAnim;

// BW1W120 00d55998
LH3DMesh* Reward::ClosedMesh;

// BW1W120 00d5599c
LH3DMesh* Reward::OpenMesh;

static int GetPowerUpLevelCount(const GSpellSeedInfo* info)
{
	int count = 1;
	for (int i = 1; i <= POWER_UP_TYPE_LAST; i++)
	{
		if (info->MagicTypes[i] != MAGIC_TYPE_NONE)
		{
			count++;
		}
	}
	return count;
}

static void LoadAssets()
{
	if (Reward::OpenAnim == NULL)
	{
		Reward::OpenAnim = LH3DAnim::Load(REWARD_ANIM_PATH);
	}
	if (Reward::ClosedMesh == NULL)
	{
		Reward::ClosedMesh = LH3DMesh::CreateFromHD(REWARD_CLOSED_MESH_PATH, false);
	}
	if (Reward::OpenMesh == NULL)
	{
		Reward::OpenMesh = LH3DMesh::CreateFromHD(REWARD_OPEN_MESH_PATH, false);
	}
}

static void PositionObject(Reward* reward)
{
	reward->Game3dObject->SetPosition(reward->Pos, reward->GetXAngle(), reward->GetYAngle(), reward->GetZAngle(),
	                                  reward->GetScale());
}

static MapCoords RaisedCoords(const MapCoords& coords, float height)
{
	MapCoords raised = coords;
	raised.SetAltitude(coords.Altitude() + height);
	return raised;
}

static LHPoint LandscapePoint(const MapCoords& coords)
{
	LHPoint point;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, point);
	return point;
}

static void PlayTapSound(int sample)
{
	GGlobal::Global.audio->PlaySoundEffect(NULL, sample, LH_SAMPLE_PLAY_TYPE_ONCE, 0, false, false,
	                                       AUDIO_SFX_BANK_TYPE_IN_GAME);
}

// BW1W120 006e54b0 BW1M119 01143e80
GRewardInfo::~GRewardInfo() {}

// BW1W120 006e5580 BW1M119 01143d00
GRewardProgress::~GRewardProgress() {}

// BW1W120 006e5620 BW1M119 01144cd0
Reward::Reward()
{
	NextDrawn = FirstDrawn;
	FirstDrawn = this;
	DustSprites = NULL;
}

uint32_t Reward::GetSaveType()
{
	return GAME_THING_TYPE_REWARD;
}

Reward::~Reward()
{
	Reward* previous = NULL;
	Reward* reward = FirstDrawn;
	while (reward != NULL && reward != this)
	{
		previous = reward;
		reward = reward->NextDrawn;
	}
	if (reward == this)
	{
		if (previous == NULL)
		{
			FirstDrawn = NextDrawn;
		}
		else
		{
			previous->NextDrawn = NextDrawn;
		}
	}
}

// BW1W120 006e5710 BW1M119 011449b0
void Reward::Swap3DObject()
{
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (OpenMesh == NULL)
	{
		OpenMesh = LH3DMesh::CreateFromHD(REWARD_OPEN_MESH_PATH, false);
	}
	Game3dObject = Game3DObject::Create(LH3DObject::ANIMATED);
	Game3dObject->SetMesh(OpenMesh, NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCastDynamicShadow(true);
	PositionObject(this);
	Game3dObject->SetNeedSorting(true);
	Game3dObject->SetSpecialLight(true);
	LH3DMaterial& glow =
		Game3dObject->GetMesh()->GetListPtrSubmesh()[0]->GetListPtrPrimitive()[REWARD_GLOW_PRIMITIVE]->Material;
	glow.render_mode = LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ;
	glow.Flags |= LH3DMaterial::FLAG_NEED_TILLING;
	if (OpenAnim == NULL)
	{
		OpenAnim = LH3DAnim::Load(REWARD_ANIM_PATH);
	}
	Game3dObject->SetCurrentAnim(OpenAnim);
}

// BW1W120 006e5830 BW1M119 011447f0
Reward::Reward(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, float y_angle, float scale,
               Town* town)
	: MobileObject(coords, info, NULL, y_angle, scale)
{
	NextDrawn = FirstDrawn;
	FirstDrawn = this;
	Alignment = 0.0f;
	SeedGraphic = NULL;
	Player = player;
	GGame::g_game->GameLists.rewards.Add(this);
	this->town = town;
	OpenTimeLeft = REWARD_OPEN_DURATION;
	DustSprites = NULL;
}

// BW1W120 006e58c0 BW1M119 01144650
Reward* Reward::Create(const MapCoords& coords, const GRewardInfo* info, GPlayer* player, bool32_t landed,
                       float saved_value, float unused, Town* town)
{
	Reward* reward = NEW(130) Reward(coords, info, player, 0.0f, 1.0f, NULL);
	if (reward == NULL)
	{
		return NULL;
	}
	if (town != NULL)
	{
		reward->town = town;
	}
	reward->CallVirtualFunctionsForCreation(coords);
	reward->Active = false;
	reward->field_0x80 = 0;
	reward->Landed = landed;
	reward->FallTime = 0.0f;
	reward->LastDrawnFrame = -1;
	reward->SavedValue = saved_value;
	reward->InsertPending = false;
	if (landed)
	{
		reward->State = REWARD_STATE_LANDED;
		reward->DustTimeLeft = 0;
		reward->DustSprites = NULL;
		reward->InsertMapObject();
		GLandscape::DrawListRebuildCount = 1;
		return reward;
	}
	reward->State = REWARD_STATE_FALLING;
	reward->DustTimeLeft = REWARD_CLOSED_DUST_TIME;
	return reward;
}

// BW1W120 006e59b0 BW1M119 01144290
void Reward::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	LoadAssets();
	Game3dObject = Game3DObject::Create(LH3DObject::STATIC);
	InitialiseIsFixedForMapList();
	Game3dObject->SetMesh(ClosedMesh, NULL, NULL);
	Game3dObject->SetDynamicLighting(true);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->SetShadowOnTexture(true);
	PositionObject(this);
	if (!(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE))
	{
		DustSprites = LH3DSprite::Create(REWARD_DUST_SPRITE_COUNT, true);
		for (int i = 0; i < REWARD_DUST_SPRITE_COUNT; i++)
		{
			LH3DSprite* sprite = &DustSprites[i];
			float       offsetX = Random(-REWARD_DUST_OFFSET_RANGE, REWARD_DUST_OFFSET_RANGE);
			float       offsetY = Random(0.0f, REWARD_DUST_OFFSET_RANGE);
			float       offsetZ = Random(-REWARD_DUST_OFFSET_RANGE, REWARD_DUST_OFFSET_RANGE);
			sprite->pos.x = offsetX + Game3dObject->matrix.GetPos().x;
			sprite->pos.y = offsetY + Game3dObject->matrix.GetPos().y;
			sprite->pos.z = offsetZ + Game3dObject->matrix.GetPos().z;
			sprite->SetMaterial(g_smoke_mat);
			sprite->SetFrame((int)Random(0.0f, REWARD_DUST_LAST_FRAME));
			sprite->SetSize(REWARD_DUST_SIZE);
			float shade = Random(REWARD_DUST_MIN_SHADE, 1.0f);
			sprite->colour = LH3DColor(((int)(shade * REWARD_DUST_RED) << 16) |
			                           ((int)(shade * REWARD_DUST_GREEN) << 8) | (int)(shade * REWARD_DUST_BLUE));
		}
	}
	if (State == REWARD_STATE_OPENED)
	{
		Swap3DObject();
	}
	if (Landed)
	{
		InsertPending = false;
		if (!(GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_UNAVAILABLE_FOR_STATE_CHANGE))
		{
			InsertMapObject();
		}
	}
}

void Reward::ToBeDeleted(bool32_t delete_now)
{
	if (SeedGraphic != NULL)
	{
		SeedGraphic->ToBeDeleted(false);
		SeedGraphic = NULL;
	}
	if (DustSprites != NULL)
	{
		DustSprites->Release();
		DustSprites = NULL;
	}
	GGame::g_game->GameLists.rewards.Remove(this);
	MobileObject::ToBeDeleted(delete_now);
}

uint32_t Reward::InterfaceValidToTap(GInterfaceStatus* status)
{
	if (status->GetPlayer() == GetPlayer())
	{
		return State != REWARD_STATE_OPENED;
	}
	return false;
}

// BW1W120 006e5d00 BW1M119 011431a0
uint32_t Reward::InterfaceTap(GInterfaceStatus* status)
{
	if (status == GGame::g_game->MyInterfaceStatus())
	{
		LH_SamplePlayOptions options;
		options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
		options.SampleNumber = LH_SAMPLE_G_CLICKSIGNPOST;
		options.Follow = false;
		options.AttachedObject = NULL;
		options.Positional = false;
		GGlobal::Global.audio->PlaySoundEffect(&options);
	}
	if (State != REWARD_STATE_LANDED || Active)
	{
		return true;
	}
	Active = true;
	State = REWARD_STATE_OPENED;
	Swap3DObject();
	PlayTapSound(LH_SAMPLE_G_REWARDSTING);
	PlayTapSound(LH_SAMPLE_G_OPENCHEST);
	const GRewardInfo* rewardInfo = GetInfo();
	if (rewardInfo->FoodValue > 0.0f)
	{
		Pot::AddResourceToPos(Pos, GGame::g_game->MyInterfaceStatus(), RESOURCE_TYPE_FOOD, (int)rewardInfo->FoodValue,
		                      false, false);
		return true;
	}
	if (rewardInfo->WoodValue > 0)
	{
		Pot::AddResourceToPos(Pos, GGame::g_game->MyInterfaceStatus(), RESOURCE_TYPE_WOOD, rewardInfo->WoodValue, false,
		                      false);
		return true;
	}
	if (rewardInfo->BeliefValue != 0.0f)
	{
		if (town != NULL)
		{
			GParticleContainer::CreateSpotVisualWithSpecifiedDuration(Pos, SPOT_VISUAL_MAGIC_OBJECT_CREATED, 1.0f,
			                                                          REWARD_BELIEF_SPOT_DURATION, NULL);
			town->belief.AddToBelief(GetPlayer(), rewardInfo->BeliefValue, NULL, true, GUIDANCE_ALIGNMENT_GOOD);
		}
		return true;
	}
	if (rewardInfo->MobileStaticIndex != -1)
	{
		MobileStatic::Create(Pos, &GMobileStaticInfo::Infos[rewardInfo->MobileStaticIndex], NULL, GetPlayer(), 0.0f,
		                     1.0f);
		return true;
	}
	if (rewardInfo->IsScaffold)
	{
		if (town != NULL && town->WorkshopList.count > 0)
		{
			Workshop* workshop = town->WorkshopList.head;
			Scaffold* scaffold = Scaffold::Create(Pos, GScaffoldInfo::Infos, town, workshop, 0.0f, 1.0f);
			if (scaffold != NULL)
			{
				scaffold->SetScaffoldValue(1);
				workshop->Scaffolds.Add(scaffold);
				workshop->ScaffoldCount++;
			}
		}
		return true;
	}

	SPELL_SEED_TYPE seedType = rewardInfo->SpellSeedType;
	MAGIC_TYPE      magicType = rewardInfo->MagicType;
	if (rewardInfo == &GRewardInfo::Infos[REWARD_OBJECT_INFO_INCREMENT])
	{
		if (town == NULL)
		{
			GPlayer* player = GetPlayer();
			for (Town* candidate = player->towns.head; candidate != NULL; candidate = candidate->next)
			{
				if (candidate->GetTownCentre() != NULL &&
				    candidate->GetTownCentre()->GetNumberOfSpells() < REWARD_MAX_TOWN_SPELLS)
				{
					town = candidate;
					break;
				}
			}
		}
		MAGIC_TYPE nextMagicType = GetPlayer()->GetNextMagicTypeToEnable();
		if (nextMagicType != MAGIC_TYPE_NONE)
		{
			seedType = GSpellSeedInfo::GetFirstSpellSeedForMagicType(nextMagicType);
		}
		else
		{
			float            alignment = GetPlayer()->GetAlignmentValue();
			GRewardProgress* progress;
			if (alignment == 0.0f)
			{
				progress = GAME_RAND(390, 2) != 0 ? GRewardProgress::InfosGood : GRewardProgress::InfosEvil;
			}
			else if (alignment <= 0.0f)
			{
				progress = GRewardProgress::InfosEvil;
			}
			else
			{
				progress = GRewardProgress::InfosGood;
			}
			MAGIC_TYPE magic = MAGIC_TYPE_NONE;
			do
			{
				int index = GAME_RAND(409, REWARD_INFO_PROGRESS_GOOD_LAST);
				if (progress[index].AvailableOnLand[GGame::g_game->LandNumber])
				{
					magic = progress[index].MagicType;
				}
			} while (magic == MAGIC_TYPE_NONE);
			OneOffSpellSeed::Create(RaisedCoords(Pos, REWARD_SEED_HEIGHT),
			                        GSpellSeedInfo::GetFirstSpellSeedForMagicType(magic), POWER_UP_TYPE_NONE, 1.0f);
			return true;
		}
	}

	if (seedType == SPELL_SEED_TYPE_NONE && magicType != MAGIC_TYPE_NONE)
	{
		GESTURE_TYPE gesture = GMagicInfo::Infos[magicType]->GestureType;
		if (gesture != GESTURE_TYPE_NONE)
		{
			PSysGlobal::FakeGestureOnLandscape(gesture, LandscapePoint(Pos), REWARD_GESTURE_SCALE, status);
		}
		return true;
	}

	if (seedType == SPELL_SEED_TYPE_NONE)
	{
		return true;
	}
	GSpellSeedInfo* seedInfo = &GSpellSeedInfo::Infos[seedType];
	MAGIC_TYPE      seedMagicType = seedInfo->GetMagicType(GESTURE_TYPE_NONE);
	if (!GetPlayer()->IsMagicTypeEnabled(seedMagicType))
	{
		if (town == NULL)
		{
			OneOffSpellSeed::Create(RaisedCoords(Pos, REWARD_SEED_HEIGHT), seedType, POWER_UP_TYPE_NONE, 1.0f);
		}
		else if (town->AddMagicTypesHeld(seedMagicType))
		{
			SeedGraphic = SpellSeedGraphic::Create(RaisedCoords(Pos, REWARD_SEED_GRAPHIC_HEIGHT), seedType, GetPlayer(),
			                                       REWARD_SEED_GRAPHIC_SCALE, POWER_UP_TYPE_NONE);
		}
		else
		{
			OneOffSpellSeed::Create(RaisedCoords(Pos, REWARD_SEED_HEIGHT), seedType, POWER_UP_TYPE_NONE, 1.0f);
		}
		return true;
	}

	int        levelCount = GetPowerUpLevelCount(seedInfo);
	int        level = 0;
	MAGIC_TYPE levelMagicType = MAGIC_TYPE_NONE;
	while (level < levelCount)
	{
		levelMagicType = seedInfo->GetMagicTypeFromPULevel((POWER_UP_TYPE)level);
		if (!GetPlayer()->IsMagicTypeEnabled(levelMagicType))
		{
			break;
		}
		level++;
	}
	if (level == levelCount || levelMagicType == MAGIC_TYPE_NONE)
	{
		OneOffSpellSeed::Create(RaisedCoords(Pos, REWARD_SEED_HEIGHT), seedType, POWER_UP_TYPE_NONE, 1.0f);
		return true;
	}
	if (town != NULL)
	{
		town->AddMagicTypesHeld(levelMagicType);
	}
	else
	{
		GetPlayer()->SetMagicTypeEnabled(levelMagicType, true);
	}
	GESTURE_TYPE gesture = GMagicInfo::Infos[levelMagicType]->GestureType;
	if (gesture != GESTURE_TYPE_NONE)
	{
		PSysGlobal::FakeGestureOnLandscape(gesture, LandscapePoint(Pos), REWARD_GESTURE_SCALE, status);
	}
	return true;
}

float Reward::GetAngleFalling(float time)
{
	if (time <= 0.0f)
	{
		return 0.0f;
	}
	return time * PI_F;
}

void Reward::ProcessReachFloor()
{
	if (Landed)
	{
		return;
	}
	LH_SamplePlayOptions options;
	options.Bank = GGlobal::Global.audio->AudioBanks[AUDIO_SFX_BANK_TYPE_IN_GAME];
	options.SampleNumber = LH_SAMPLE_G_PLANTSCAFFOLD_01;
	options.Follow = false;
	options.AttachedObject = NULL;
	options.Positional = false;
	GGlobal::Global.audio->PlaySoundEffect(&options);
	InsertPending = true;
	Landed = true;
	State = REWARD_STATE_LANDED;
	LH3DCameraChecker::Create(REWARD_LAND_SHAKE_RADIUS, LHPoint(0.0f, 0.0f, 0.0f), 1.0f, REWARD_LAND_SHAKE_TIME, false);
}

// BW1W120 006e6470 BW1M119 01142fb0
float Reward::GetAltitutdFalling(float time)
{
	if (time <= 0.0f)
	{
		return REWARD_FALL_HEIGHT;
	}
	float altitude = REWARD_FALL_HEIGHT - time * REWARD_FALL_SPEED;
	if (altitude <= 0.0f)
	{
		ProcessReachFloor();
		return 0.0f;
	}
	return altitude;
}

// BW1W120 006e64c0 BW1M119 01142a60
void Reward::ProcessDrawing()
{
	if (LastDrawnFrame == LH3DRender::g_frame)
	{
		return;
	}
	LastDrawnFrame = LH3DRender::g_frame;
	long cycleTime = 0;
	if (State == REWARD_STATE_OPENED)
	{
		LH3DAnim* anim = Game3dObject->GetCurrentAnim();
		cycleTime = Game3dObject->GetCurrentCycleTime() + LH3DTech::g_game_time_inc;
		if (anim->Flags & LH3D_ANIM_FLAG_CYCLIC)
		{
			cycleTime = cycleTime % anim->Duration;
		}
		else if (anim->Duration - 1 < cycleTime)
		{
			cycleTime = anim->Duration - 1;
		}
	}
	Game3dObject->SetCurrentCycleTime(cycleTime);
	LH3DIsland::GetColorAndSpecularWithFog(&Game3dObject->matrix.GetPos(), &Game3dObject->color,
	                                       &Game3dObject->specular);
	int fadeAlpha = (OpenTimeLeft - REWARD_FADE_TURNS) * REWARD_COLOR_CHANNEL_MAX / REWARD_FADE_RANGE;
	if (fadeAlpha < 0)
	{
		fadeAlpha = 0;
	}
	if (fadeAlpha > REWARD_COLOR_CHANNEL_MAX)
	{
		fadeAlpha = REWARD_COLOR_CHANNEL_MAX;
	}
	LH3DColor* objectColor = (LH3DColor*)&Game3dObject->color;
	objectColor->a = (uint8_t)(objectColor->a * fadeAlpha);
	if (State == REWARD_STATE_FALLING)
	{
		Pos.SetAltitude(GetAltitutdFalling(FallTime));
		SetYAngle(GetAngleFalling(FallTime));
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, point);
		Game3dObject->LH3DObject::SetPosition(point, GetYAngle(), GetScale());
	}
	FallTime += LH3DTech::g_game_time_inc * REWARD_FALL_TIME_SCALE;
	if (Active)
	{
		float glow = Game3dObject->GetCurrentCycleTime() * REWARD_GLOW_SPEED / Game3dObject->GetCurrentAnim()->Duration;
		LH3DColor glowColor((uint8_t)(int)(glow * REWARD_GLOW_RED), (uint8_t)(int)(glow * REWARD_GLOW_GREEN),
		                    (uint8_t)(int)(glow * REWARD_GLOW_BLUE));
		Game3dObject->specular = *(uint32_t*)&glowColor;
		if (SeedGraphic != NULL)
		{
			SeedGraphic->DrawSpellGraphic(this, false, true, objectColor->a);
		}
	}
	LH3DIsland::GetColorAndSpecularWithFog(&Game3dObject->matrix.GetPos(), &Game3dObject->color,
	                                       &Game3dObject->specular);
	Game3dObject->AddForDrawing(this);
	if (LH3DObject::g_b_last_on_screen && LH3DObject::g_last_selected_box)
	{
		GGame::g_game->MyInterface()->SendObjectDrawCollision(this, 0.0f, NULL);
	}
	DrawDust();
}

void Reward::DrawAll()
{
	for (Reward* reward = FirstDrawn; reward != NULL; reward = reward->NextDrawn)
	{
		if (reward->State == REWARD_STATE_FALLING)
		{
			reward->ProcessDrawing();
		}
	}
}

// BW1W120 006e67a0 BW1M119 011427c0
void Reward::DrawDust()
{
	if (State != REWARD_STATE_LANDED || DustTimeLeft == 0)
	{
		return;
	}
	float fade = DustTimeLeft * REWARD_DUST_FADE_SCALE;
	float size = (1.0f - fade) * REWARD_DUST_MAX_SIZE + REWARD_DUST_MIN_SIZE;
	for (int i = 0; i < REWARD_DUST_SPRITE_COUNT; i++)
	{
		LH3DSprite* sprite = &DustSprites[i];
		sprite->colour.a = (uint8_t)(fade * REWARD_COLOR_CHANNEL_MAX);
		sprite->SetSize(size);
		sprite->AddDrawing();
	}
	DustTimeLeft -= LH3DTech::g_game_time_inc;
	if (DustTimeLeft < 0)
	{
		DustTimeLeft = 0;
	}
}

float Reward::GetWeight()
{
	return REWARD_WEIGHT;
}

// BW1W120 006e6890 BW1M119 01090310
void Reward::ProcessList()
{
	LHLinkedList<Reward*>& rewards = GGame::g_game->GameLists.rewards;
	Reward*                reward = rewards.GetHead();
	while (reward != NULL)
	{
		Reward* next = rewards.FindNext(reward);
		reward->Process();
		reward = next;
	}
}

uint32_t Reward::Process()
{
	if (InsertPending)
	{
		InsertPending = false;
		InsertMapObject();
		if (GLandscape::DrawObjectCount != GLANDSCAPE_MAX_DRAW_OBJECTS - 1 && !InDrawList &&
		    !(GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE) && (Game3dObject == NULL || !Game3dObject->GetDontDraw()))
		{
			GLandscape::DrawObjects[GLandscape::DrawObjectCount] = this;
			InDrawList = true;
			GLandscape::DrawObjectCount++;
		}
	}
	if (State == REWARD_STATE_OPENED)
	{
		OpenTimeLeft--;
		if (OpenTimeLeft <= 0)
		{
			ToBeDeleted(false);
		}
	}
	return true;
}

// BW1W120 006e6980 BW1M119 011424b0
bool32_t Reward::CanBecomeAPhysicsObject()
{
	return State == REWARD_STATE_LANDED;
}

void Reward::PhysicsEditorCreate(int param_1) {}

bool32_t Reward::ValidForPlaceInHand(GInterfaceStatus* param_1)
{
	return false;
}

uint32_t Reward::GetOverwriteTapToolTip()
{
	return HELP_TEXT_TOOLTIP_134;
}

GBaseInfo* GRewardInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_OBJECT_INFO_LAST;
	return Infos;
}

GBaseInfo* GRewardProgress::GetBaseInfo(uint32_t& info_count)
{
	info_count = REWARD_INFO_PROGRESS_GOOD_LAST;
	return InfosGood;
}

SCRIPT_OBJECT_TYPE Reward::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_REWARD;
}

char* Reward::GetDebugText()
{
	return "Reward:";
}

void Reward::ResolveLoad()
{
	Object::ResolveLoad();
}

bool32_t Reward::Load(GameOSFile& file)
{
	if (MobileObject::Load(file))
	{
		file.ReadPtr((GameThing**)&SeedGraphic);
		file.ReadPtr((GameThing**)&Player);
		file.ReadPtr((GameThing**)&town);
		file.ReadIt(Alignment);
		file.ReadIt(Active);
		file.ReadIt(field_0x80);
		file.ReadIt(State);
		file.ReadIt(Landed);
		file.ReadIt(InsertPending);
		file.ReadIt(FallTime);
		file.ReadIt(LastDrawnFrame);
		file.ReadIt(SavedValue);
		file.ReadIt(DustTimeLeft);
		return true;
	}
	return false;
}

bool32_t Reward::Save(GameOSFile& file)
{
	if (MobileObject::Save(file))
	{
		file.WritePtr(SeedGraphic);
		file.WritePtr(Player);
		file.WritePtr(town);
		file.WriteIt(Alignment);
		file.WriteIt(Active);
		file.WriteIt(field_0x80);
		file.WriteIt(State);
		file.WriteIt(Landed);
		file.WriteIt(InsertPending);
		file.WriteIt(FallTime);
		file.WriteIt(LastDrawnFrame);
		file.WriteIt(SavedValue);
		file.WriteIt(DustTimeLeft);
		return true;
	}
	return false;
}

GPlayer* Reward::GetPlayer()
{
	return Player;
}

void Reward::Draw()
{
	ProcessDrawing();
}

bool32_t Reward::IsReward() const
{
	return true;
}

bool32_t Reward::IsActive() const
{
	return Active;
}
