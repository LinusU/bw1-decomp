// Native, non-matching implementations of the FireFly functions that upstream has not decompiled yet.
#include <Black/FireFly.h>
#include <Black/GameOSFile.h>

#include <math.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LHPoint.h>

#include <Black/Game.h>
#include <Black/GameInfo.h>
#include <Black/GJUtils.h>
#include <Black/MapCoords.h>
#include <Black/Rand.h>
#include <Black/MagicInfo.h>
#include <Black/OneOffSpellSeed.h>
#include <Black/SingleMapFixedInfo.h>
#include <Black/SpellSeedInfo.h>
#include <Black/SpriteBank.h>
#include <Black/Tree.h>
#include <Black/Utils.h>

float FireFly::SpellRewardProbabilities[MAGIC_TYPE_LAST];
float FireFly::SpellRewardCumulativeProbabilities[MAGIC_TYPE_LAST];

// BW1W120 0052b630 BW1M119 010dc9e0
void FireFly::SetSpellRewardProbability(MAGIC_TYPE type, float probability)
{
	if (type < 0 || type >= MAGIC_TYPE_LAST)
	{
		return;
	}
	SpellRewardProbabilities[type] = probability;
	float total = 0.0f;
	for (int index = 0; index < MAGIC_TYPE_LAST; index++)
	{
		total += SpellRewardProbabilities[index];
		SpellRewardCumulativeProbabilities[index] = total;
	}
}

#define FIREFLY_SPELL_REWARD_LINE 670

// BW1W120 0052b5a0 BW1M119 inlined
static FireFly* FindFireFlyAt(const MapCoords& coords)
{
	for (Object* object = coords.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
	     object = coords.FindType(OBJECT_TYPE_ANY, object))
	{
		if (coords == object->Pos)
		{
			FireFly* fly = dynamic_cast<FireFly*>(object);
			if (fly != NULL)
			{
				return fly;
			}
		}
	}
	return NULL;
}

// BW1W120 0052b6f0 BW1M119 010dc730
void FireFly::CreateRandomSpell(const MapCoords& coords)
{
	float roll = GAME_FLOAT_RAND(FIREFLY_SPELL_REWARD_LINE, SpellRewardCumulativeProbabilities[MAGIC_TYPE_LAST - 1]);
	if (roll == 0.0f)
	{
		return;
	}
	int type = 0;
	while (roll > SpellRewardCumulativeProbabilities[type])
	{
		type++;
		if (type == MAGIC_TYPE_LAST)
		{
			return;
		}
	}
	if (type == 0)
	{
		return;
	}
	GSpellSeedInfo* info = GMagicInfo::Infos[type]->GetSpellSeedInfo();
	SPELL_SEED_TYPE seed_type = GSpellSeedInfo::GetTypeFromInfo(info);
	POWER_UP_TYPE   power_up = info->GetPowerUpFromMagicType((MAGIC_TYPE)type);
	if (info->Enabled)
	{
		OneOffSpellSeed::Create(coords, seed_type, power_up, 1.0f);
	}
}

// Fireflies at a spot give way to the spell that they were guarding.
// BW1W120 0052b600 BW1M119 010dcb20
void FireFly::CheckForFireFly(const MapCoords& coords)
{
	FireFly* fly = FindFireFlyAt(coords);
	if (fly != NULL)
	{
		fly->ToBeDeleted(false);
		CreateRandomSpell(coords);
	}
}

#define FIREFLY_ALLOCATION_LINE                  89
#define FIREFLY_SPEED_RANDOM_RANGE               0.8f
#define FIREFLY_SPEED_RANDOM_MINIMUM             0.6f
#define FIREFLY_PHASE_RANGE                      6.2831855f
#define FIREFLY_DEFAULT_MOVE_DURATION            0.5f
#define FIREFLY_MIN_MOVE_DURATION                0.5f
#define FIREFLY_SPEED_DISTANCE_FACTOR            3.0f
#define FIREFLY_MILLISECONDS_TO_SECONDS          0.001f
#define FIREFLY_SPRITE_FRAME                     37
#define FIREFLY_SPRITE_SIZE                      0.3f
#define FIREFLY_SPRITE_SHEET                     ".\\data\\textures\\S_SpriteSheet3.raw"
#define FIREFLY_SEARCH_RADIUS                    300.0f
#define FIREFLY_SEARCH_CELL_SIZE                 10.0f
#define FIREFLY_MILL_HEIGHT_ABOVE_OBJECT         2.0f
#define FIREFLY_MILL_HEIGHT_WITHOUT_LIGHT        4.0f
#define FIREFLY_SEARCH_OFFSET                    15.0f
#define FIREFLY_WHOLE_DISTANCE_PER_METRE_INVERSE (1.0f / 65536.0f)
#define FIREFLY_WHOLE_DISTANCE_SCALE             65536.0f
#define FIREFLY_OUT_VISUAL_TIME                  12.0f
#define FIREFLY_OUT_SKY_TYPE                     1.0f
#define FIREFLY_SPAWN_TREE_CHANCE                2
#define FIREFLY_SEARCH_SKIP_CHANCE               2
#define FIREFLY_SEARCH_KEEP_CHANCE               3
#define FIREFLY_FAR_DISTANCE_SQUARED             90000.0f
#define FIREFLY_NEAR_DISTANCE_SQUARED            10000.0f
#define FIREFLY_MAX_ALPHA                        190.0f
#define FIREFLY_ALPHA_SHIFT                      24
#define FIREFLY_WHITE_RGB                        0xffffff
#define FIREFLY_FADE_OUT_START                   0.8f
#define FIREFLY_FADE_IN_END                      0.2f
#define FIREFLY_FADE_SCALE                       5.0f
#define FIREFLY_SLOW_ORBIT_RATE                  0.1f
#define FIREFLY_SLOW_ORBIT_RADIUS                8.0f
#define FIREFLY_FAST_ORBIT_RATE_FIRST            1.0f
#define FIREFLY_FAST_ORBIT_RATE_SECOND           1.21f
#define FIREFLY_FAST_ORBIT_RADIUS                1.0f
#define FIREFLY_ORBIT_HEIGHT_SCALE               0.5f

// The sprite sheet material shared by all fireflies.
// BW1W120 00ccfc60 BW1M119 inlined
static LH3DMaterial* FireFlyMaterial;
// Whether the fireflies were last sent home, so that they get sent out again in the evening.
// BW1W120 00be9da0 BW1M119 inlined
static bool32_t FireFliesAreHome = true;

// BW1W120 0052a1e0 BW1M119 010deda0
void FireFly::OnClearMap()
{
	for (int type = 0; type < MAGIC_TYPE_LAST; type++)
	{
		SpellRewardProbabilities[type] = 0.0f;
		SpellRewardCumulativeProbabilities[type] = 0.0f;
	}
	FireFliesAreHome = true;
}

// BW1W120 0052b1a0 BW1M119 inlined
static bool32_t IsHidingPlace(Object* object)
{
	return object->IsRock() || object->IsAnyKindOfTree();
}

// BW1W120 0052b1d0 BW1M119 inlined
static bool32_t IsMillingPlace(Object* object)
{
	return object->IsAbode() || object->IsStreetLight();
}

// Finds a map object around pos for which wanted holds, preferring nearer ones.
// BW1W120 0052a670 BW1M119 010de360
Object* FireFly::FindRandomMillObjectForFly(const MapCoords& pos, float radius)
{
	MapCoords probe = pos;
	long      spiral_x = 1;
	long      spiral_z = 1;
	Object*   found = NULL;
	float     best_distance = 0.0f;
	int       cells = (int)ceil(radius * 2.0f / FIREFLY_SEARCH_CELL_SIZE);
	cells *= cells;
	for (int cell = cells; cell > 0; cell--)
	{
		if (probe.InBounds() && GAME_RAND(202, FIREFLY_SEARCH_SKIP_CHANCE) != 0)
		{
			for (Object* object = probe.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = probe.FindType(OBJECT_TYPE_ANY, object))
			{
				if (!IsMillingPlace(object))
				{
					continue;
				}
				float distance = GUtils::GetDistanceInMetres(pos, object->Pos);
				if (distance < best_distance || found == NULL)
				{
					best_distance = distance;
					found = object;
					if (GAME_RAND(213, FIREFLY_SEARCH_KEEP_CHANCE) == 0)
					{
						break;
					}
				}
			}
		}
		probe += *GUtils::Spiral(spiral_x, spiral_z);
	}
	return found;
}

// BW1W120 0052a7a0 BW1M119 010de140
Object* FireFly::FindRandomHideObjectForFly(const MapCoords& pos, float radius)
{
	MapCoords probe = pos;
	long      spiral_x = 1;
	long      spiral_z = 1;
	Object*   found = NULL;
	float     best_distance = 0.0f;
	int       cells = (int)ceil(radius * 2.0f / FIREFLY_SEARCH_CELL_SIZE);
	cells *= cells;
	for (int cell = cells; cell > 0; cell--)
	{
		if (probe.InBounds() && GAME_RAND(238, FIREFLY_SEARCH_SKIP_CHANCE) != 0)
		{
			for (Object* object = probe.FindType(OBJECT_TYPE_ANY, NULL); object != NULL;
			     object = probe.FindType(OBJECT_TYPE_ANY, object))
			{
				if (!IsHidingPlace(object))
				{
					continue;
				}
				float distance = GUtils::GetDistanceInMetres(pos, object->Pos);
				if (distance < best_distance || found == NULL)
				{
					best_distance = distance;
					found = object;
					if (GAME_RAND(250, FIREFLY_SEARCH_KEEP_CHANCE) == 0)
					{
						break;
					}
				}
			}
		}
		probe += *GUtils::Spiral(spiral_x, spiral_z);
	}
	return found;
}

// Moves a position away from the original one by the offset the original applied when nothing was found.
static void ShiftSearchPosition(const MapCoords& pos, MapCoords* result)
{
	*result = pos;
	result->x = (int)((result->x * FIREFLY_SEARCH_CELL_SIZE * FIREFLY_WHOLE_DISTANCE_PER_METRE_INVERSE +
	                   FIREFLY_SEARCH_OFFSET) *
	                  FIREFLY_WHOLE_DISTANCE_SCALE / FIREFLY_SEARCH_CELL_SIZE);
}

// BW1W120 0052a5d0 BW1M119 010de580
void FireFly::FindLightToMillAt(const MapCoords& pos, MapCoords* result)
{
	Object* light = FindRandomMillObjectForFly(pos, FIREFLY_SEARCH_RADIUS);
	if (light != NULL)
	{
		*result = light->Pos;
		result->altitude += light->GetHeight() + FIREFLY_MILL_HEIGHT_ABOVE_OBJECT;
	}
	else
	{
		ShiftSearchPosition(pos, result);
		result->altitude = FIREFLY_MILL_HEIGHT_WITHOUT_LIGHT;
	}
}

// BW1W120 0052a8d0 BW1M119 010de070
void FireFly::FindPlaceToHide(const MapCoords& pos, MapCoords* result)
{
	Object* place = FindRandomHideObjectForFly(pos, FIREFLY_SEARCH_RADIUS);
	if (place != NULL)
	{
		*result = place->Pos;
	}
	else
	{
		ShiftSearchPosition(pos, result);
		result->altitude = 0.0f;
	}
}

// BW1W120 0052a380 BW1M119 010de9c0
void FireFly::SetToZero()
{
	sprite = NULL;
	State = FIREFLY_STATE_HIDDEN;
	field_0x90 = 0;
	Progress = 0.0f;
	MoveDuration = FIREFLY_DEFAULT_MOVE_DURATION;
	field_0x94 = 0;
	Speed = GAME_FLOAT_RAND(120, FIREFLY_SPEED_RANDOM_RANGE) + FIREFLY_SPEED_RANDOM_MINIMUM;
	field_0xa4 = GAME_FLOAT_RAND(121, FIREFLY_SPEED_RANDOM_RANGE) + FIREFLY_SPEED_RANDOM_MINIMUM;
	Phases[0] = GAME_FLOAT_RAND(123, FIREFLY_PHASE_RANGE);
	Phases[1] = GAME_FLOAT_RAND(124, FIREFLY_PHASE_RANGE);
	Phases[2] = GAME_FLOAT_RAND(125, FIREFLY_PHASE_RANGE);
	Phases[3] = GAME_FLOAT_RAND(127, FIREFLY_PHASE_RANGE);
	Phases[4] = GAME_FLOAT_RAND(128, FIREFLY_PHASE_RANGE);
	Phases[5] = GAME_FLOAT_RAND(129, FIREFLY_PHASE_RANGE);
	Flags |= FIREFLY_FLAG_HIDING;
}

// BW1W120 0052a340 BW1M119 010deac0
FireFly::FireFly()
{
	next = NULL;
	HidePos = MapCoords();
	MillPos = MapCoords();
	PreviousPos = MapCoords();
	SetToZero();
}

// BW1W120 0052a280 BW1M119 010deb50
FireFly::FireFly(const MapCoords& coords) : Object(coords, &GSingleMapFixedInfo::Infos[MISC_INFO_FIREFLY])
{
	next = NULL;
	HidePos = MapCoords();
	MillPos = MapCoords();
	PreviousPos = MapCoords();
	SetToZero();
	GGame::g_game->GameLists.FireFlies.AddToFirst(this);
}

// BW1W120 0052a310 BW1M119 010de920
FireFly::~FireFly()
{
	if (sprite != NULL)
	{
		SpriteBank::ReleaseSprite(sprite);
	}
}

// BW1W120 0052a200 BW1M119 010dec40
FireFly* FireFly::Create(const MapCoords& coord)
{
	FireFly* fly = NEW(FIREFLY_ALLOCATION_LINE) FireFly(coord);
	if (fly != NULL)
	{
		fly->CallVirtualFunctionsForCreation(coord);
	}
	return fly;
}

// BW1W120 0052a4c0 BW1M119 010de7f0
void FireFly::ToBeDeleted(int param_1)
{
	GGame::g_game->GameLists.FireFlies.Remove(this);
	Object::ToBeDeleted(0);
}

// BW1W120 0052a510 BW1M119 010de690
void FireFly::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Object::CallVirtualFunctionsForCreation(coords);
	HidePos = coords;
	PreviousPos = coords;
	sprite = SpriteBank::CreateSprite(true);
	if (sprite != NULL)
	{
		if (FireFlyMaterial == NULL)
		{
			LH3DTexture* texture = GJUtils::CreateSharedTexture(FIREFLY_SPRITE_SHEET);
			FireFlyMaterial = LH3DRender::CreateMaterial(
				LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, texture);
		}
		sprite->material = FireFlyMaterial;
		sprite->Frame = FIREFLY_SPRITE_FRAME;
		sprite->Horizontal = false;
		sprite->UseMaterial = true;
		float scale = FIREFLY_SPRITE_SIZE / sprite->Size;
		sprite->OffsetX *= scale;
		sprite->OffsetY *= scale;
		sprite->Size = FIREFLY_SPRITE_SIZE;
	}
}

// BW1W120 0052a950 BW1M119 010ddf80
void FireFly::GoMillAtPos(const MapCoords& pos)
{
	State = FIREFLY_STATE_GOING_TO_MILL;
	MillPos = pos;
	PreviousPos = Pos;
	LHPoint hide_point = HidePos.GetLHPoint();
	memcpy(field_0x84, &hide_point, sizeof(hide_point));
	Progress = 0.0f;
	MoveDuration = GUtils::GetDistanceInMetres(MillPos, HidePos) / (FIREFLY_SPEED_DISTANCE_FACTOR * Speed);
	if (MoveDuration <= FIREFLY_MIN_MOVE_DURATION)
	{
		MoveDuration = FIREFLY_MIN_MOVE_DURATION;
	}
}

// BW1W120 0052aa10 BW1M119 010ddec0
void FireFly::GoHideAtPos(const MapCoords& pos)
{
	State = FIREFLY_STATE_GOING_TO_HIDE;
	HidePos = pos;
	Progress = 0.0f;
	MoveDuration = GUtils::GetDistanceInMetres(MillPos, HidePos) / (FIREFLY_SPEED_DISTANCE_FACTOR * Speed);
	if (MoveDuration <= FIREFLY_MIN_MOVE_DURATION)
	{
		MoveDuration = FIREFLY_MIN_MOVE_DURATION;
	}
}

// The position a fraction of the way from one position to another.
// BW1W120 0052aea0 BW1M119 inlined
static MapCoords InterpolatePosition(const MapCoords& from, const MapCoords& to, float fraction)
{
	LHPoint start = from.GetLHPoint();
	LHPoint end = to.GetLHPoint();
	LHPoint point(start.x + (end.x - start.x) * fraction, start.y + (end.y - start.y) * fraction,
	              start.z + (end.z - start.z) * fraction);
	return MapCoords(point);
}

// BW1W120 0052af90 BW1M119 010dd590
void FireFly::ProcessFly()
{
	float seconds = (float)GGameInfo::Info.MillisecondsPerGameTurn * FIREFLY_MILLISECONDS_TO_SECONDS;
	switch (State)
	{
	case FIREFLY_STATE_HIDDEN:
		Progress = 0.0f;
		break;
	case FIREFLY_STATE_MILLING:
		Progress = 1.0f;
		break;
	case FIREFLY_STATE_GOING_TO_HIDE:
	case FIREFLY_STATE_GOING_TO_MILL: {
		bool            hiding = State == FIREFLY_STATE_GOING_TO_HIDE;
		const MapCoords from = hiding ? MillPos : HidePos;
		const MapCoords to = hiding ? HidePos : MillPos;
		Progress += seconds / MoveDuration;
		if (Progress > 1.0f)
		{
			Progress = 1.0f;
		}
		if (Progress == 1.0f)
		{
			PreviousPos = Pos;
			MoveMapObject(to);
			State = hiding ? FIREFLY_STATE_HIDDEN : FIREFLY_STATE_MILLING;
			break;
		}
		float     eased = Progress * Progress * (3.0f - 2.0f * Progress);
		MapCoords position = InterpolatePosition(from, to, eased);
		PreviousPos = Pos;
		MoveMapObject(position);
		break;
	}
	}
}

// BW1W120 0052b200 BW1M119 010dd200
void FireFly::SendAllOutOnce()
{
	for (int32_t fly = GGame::g_game->GameLists.FireFlies.count; fly < (int32_t)GGame::g_game->MaxFireFlies; fly++)
	{
		if (GAME_RAND(494, FIREFLY_SPAWN_TREE_CHANCE) != 0)
		{
			LHLinkedList<Tree*>& trees = GGame::g_game->GameLists.trees;
			Tree*                tree = trees.GetAtPosition(GAME_RAND(499, trees.count));
			if (tree != NULL)
			{
				Create(tree->Pos);
			}
		}
		else
		{
			LHLinkedList<MultiMapFixed*>& fixed = GGame::g_game->GameLists.multi_map_fixed;
			LHLinkedNode<MultiMapFixed*>* node = fixed.GetNodeAtPosition(GAME_RAND(508, fixed.count));
			while (node != NULL && !node->payload->IsRock())
			{
				node = node->next.Get();
			}
			if (node != NULL)
			{
				Create(node->payload->Pos);
			}
		}
	}
}

// BW1W120 0052b350 BW1M119 010dcf00
void FireFly::SendAllOut()
{
	FireFly* fly = GGame::g_game->GameLists.FireFlies.head;
	if (fly == NULL || !(fly->Flags & FIREFLY_FLAG_HIDING))
	{
		return;
	}
	bool hiding_place_gone = true;
	for (Object* object = fly->Pos.GetFirstObjectFixed(); object != NULL;
	     object = object->GetMapChild(*fly->Pos.ToMap()))
	{
		if (IsHidingPlace(object) && object->Pos == fly->Pos)
		{
			hiding_place_gone = false;
		}
		if (object != fly)
		{
			FireFly* other = dynamic_cast<FireFly*>(object);
			if (other != NULL && other->Pos == fly->Pos)
			{
				fly->ToBeDeleted(0);
				return;
			}
		}
	}
	if (hiding_place_gone)
	{
		fly->ToBeDeleted(0);
		return;
	}
	MapCoords mill_pos;
	FindLightToMillAt(fly->Pos, &mill_pos);
	fly->GoMillAtPos(mill_pos);
	fly->Flags &= ~FIREFLY_FLAG_HIDING;
	GGame::g_game->GameLists.FireFlies.Remove(fly);
	GGame::g_game->GameLists.FireFlies.AddToLast(fly);
}

// BW1W120 0052b4c0 BW1M119 010dcc30
void FireFly::SendAllHome()
{
	FireFly* fly = GGame::g_game->GameLists.FireFlies.head;
	if (fly == NULL || (fly->Flags & FIREFLY_FLAG_HIDING))
	{
		return;
	}
	MapCoords hide_pos;
	FindPlaceToHide(fly->Pos, &hide_pos);
	fly->GoHideAtPos(hide_pos);
	fly->Flags |= FIREFLY_FLAG_HIDING;
	GGame::g_game->GameLists.FireFlies.Remove(fly);
	GGame::g_game->GameLists.FireFlies.AddToLast(fly);
}

// BW1W120 0052b7a0 BW1M119 0107fcb0
void FireFly::ProcessAll()
{
	float visual_time = GGameInfo::Info.GetVisualTime();
	if (visual_time > FIREFLY_OUT_VISUAL_TIME &&
	    LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime()) > FIREFLY_OUT_SKY_TYPE)
	{
		if (FireFliesAreHome)
		{
			SendAllOutOnce();
		}
		SendAllOut();
		FireFliesAreHome = false;
	}
	else if (GGameInfo::Info.GetVisualTime() < FIREFLY_OUT_VISUAL_TIME &&
	         LH3DSky::Time2SkyType(GGameInfo::Info.GetVisualTime()) < FIREFLY_OUT_SKY_TYPE)
	{
		SendAllHome();
		FireFliesAreHome = true;
	}
	FOREACH_LH_LIST_HEAD(FireFly, fly, GGame::g_game->GameLists.FireFlies)
	{
		fly->ProcessFly();
	}
}

// BW1W120 0052b870 BW1M119 010dbcb0
bool32_t FireFly::Save(GameOSFile& file)
{
	if (!Object::Save(file))
	{
		return false;
	}
	file.WriteIt(State);
	file.WriteIt(HidePos);
	file.WriteIt(MillPos);
	file.WriteIt(PreviousPos);
	file.WriteIt(field_0x84);
	file.WriteIt(field_0x90);
	file.WriteIt(field_0x94);
	file.WriteIt(Progress);
	file.WriteIt(MoveDuration);
	file.WriteIt(Speed);
	file.WriteIt(field_0xa4);
	for (int i = 0; i < 6; i++)
	{
		file.WriteIt(Phases[i]);
	}
	file.WriteIt(Flags);
	file.WriteArray(SpellRewardCumulativeProbabilities, MAGIC_TYPE_LAST);
	file.WriteArray(SpellRewardProbabilities, MAGIC_TYPE_LAST);
	bool fliesAreHome = FireFliesAreHome;
	file.WriteIt(fliesAreHome);
	return true;
}

// BW1W120 0052bbc0 BW1M119 010db470
bool32_t FireFly::Load(GameOSFile& file)
{
	if (!Object::Load(file))
	{
		return false;
	}
	file.ReadIt(State);
	file.ReadIt(HidePos);
	file.ReadIt(MillPos);
	file.ReadIt(PreviousPos);
	file.ReadIt(field_0x84);
	file.ReadIt(field_0x90);
	file.ReadIt(field_0x94);
	file.ReadIt(Progress);
	file.ReadIt(MoveDuration);
	file.ReadIt(Speed);
	file.ReadIt(field_0xa4);
	for (int i = 0; i < 6; i++)
	{
		file.ReadIt(Phases[i]);
	}
	file.ReadIt(Flags);
	file.ReadArray(SpellRewardCumulativeProbabilities);
	file.ReadArray(SpellRewardProbabilities);
	bool fliesAreHome;
	file.ReadIt(fliesAreHome);
	FireFliesAreHome = fliesAreHome;
	return true;
}

// BW1W120 inlined BW1M119 010dd940
void FireFly::UpdateDrawPos()
{
	float time;
	memcpy(&time, &field_0x90, sizeof(time));
	time += (float)LH3DTech::g_game_time_inc * FIREFLY_MILLISECONDS_TO_SECONDS;
	memcpy(&field_0x90, &time, sizeof(time));

	float slow_time = time * Speed;
	float fast_time = time * field_0xa4;
	float slow_first = fmod(slow_time * FIREFLY_SLOW_ORBIT_RATE + Phases[0], FIREFLY_PHASE_RANGE);
	float slow_second = fmod(slow_time * FIREFLY_SLOW_ORBIT_RATE + Phases[1], FIREFLY_PHASE_RANGE);
	float fast_first = fmod(fast_time * FIREFLY_FAST_ORBIT_RATE_FIRST + Phases[3], FIREFLY_PHASE_RANGE);
	float fast_second = fmod(fast_time * FIREFLY_FAST_ORBIT_RATE_SECOND + Phases[4], FIREFLY_PHASE_RANGE);

	float blend;
	memcpy(&blend, &field_0x94, sizeof(blend));
	switch (State)
	{
	case FIREFLY_STATE_HIDDEN:
		blend = 0.0f;
		break;
	case FIREFLY_STATE_MILLING:
		blend = 1.0f;
		break;
	case FIREFLY_STATE_GOING_TO_HIDE:
		blend =
			Progress > FIREFLY_FADE_OUT_START ? 1.0f - (Progress - FIREFLY_FADE_OUT_START) * FIREFLY_FADE_SCALE : 1.0f;
		break;
	case FIREFLY_STATE_GOING_TO_MILL:
		blend = Progress < FIREFLY_FADE_IN_END ? Progress * FIREFLY_FADE_SCALE : 1.0f;
		break;
	}
	memcpy(&field_0x94, &blend, sizeof(blend));

	LHPoint fast_orbit(cosf(fast_second) * cosf(fast_first) * FIREFLY_FAST_ORBIT_RADIUS,
	                   sinf(fast_second) * FIREFLY_ORBIT_HEIGHT_SCALE * FIREFLY_FAST_ORBIT_RADIUS,
	                   cosf(fast_second) * sinf(fast_first) * FIREFLY_FAST_ORBIT_RADIUS);
	LHPoint slow_orbit(cosf(slow_second) * cosf(slow_first) * FIREFLY_SLOW_ORBIT_RADIUS,
	                   sinf(slow_second) * FIREFLY_ORBIT_HEIGHT_SCALE * FIREFLY_SLOW_ORBIT_RADIUS,
	                   cosf(slow_second) * sinf(slow_first) * FIREFLY_SLOW_ORBIT_RADIUS);

	LHPoint current = Pos.GetLHPoint();
	LHPoint previous = PreviousPos.GetLHPoint();
	float   fraction = GGame::g_game->TurnFraction;
	LHPoint draw_pos(blend * (slow_orbit.x + fast_orbit.x) + previous.x + (current.x - previous.x) * fraction,
	                 blend * (slow_orbit.y + fast_orbit.y) + previous.y + (current.y - previous.y) * fraction,
	                 blend * (slow_orbit.z + fast_orbit.z) + previous.z + (current.z - previous.z) * fraction);
	memcpy(field_0x84, &draw_pos, sizeof(draw_pos));
}

// BW1W120 0052aa90 BW1M119 010dde70
void FireFly::Draw()
{
	if (sprite == NULL)
	{
		return;
	}
	LHPoint draw_pos;
	memcpy(&draw_pos, field_0x84, sizeof(draw_pos));
	float dx = LH3DTech::g_camera.pos.x - draw_pos.x;
	float dy = LH3DTech::g_camera.pos.y - draw_pos.y;
	float dz = LH3DTech::g_camera.pos.z - draw_pos.z;
	float distance_squared = dx * dx + dy * dy + dz * dz;
	if (distance_squared > FIREFLY_FAR_DISTANCE_SQUARED)
	{
		return;
	}
	uint8_t alpha = (uint8_t)FIREFLY_MAX_ALPHA;
	if (distance_squared > FIREFLY_NEAR_DISTANCE_SQUARED)
	{
		alpha = (uint8_t)((1.0f - (distance_squared - FIREFLY_NEAR_DISTANCE_SQUARED) /
		                              (FIREFLY_FAR_DISTANCE_SQUARED - FIREFLY_NEAR_DISTANCE_SQUARED)) *
		                  FIREFLY_MAX_ALPHA);
	}
	sprite->colour = LH3DColor((alpha << FIREFLY_ALPHA_SHIFT) | FIREFLY_WHITE_RGB);
	UpdateDrawPos();
	memcpy(&sprite->pos, field_0x84, sizeof(draw_pos));
	sprite->AddDrawing();
}
