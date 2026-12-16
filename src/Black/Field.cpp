#include "GameTimeConstants.h"
#include "Field.h"

#include "Town.h"

#include "ColourConstants.h" /* For White */
#include "FieldTypeInfo.h"
#include "MapCoordsMeters.h" /* For MapCoords::MetersX */
#include <chlasm/HelpTextEnums.h> /* For HELP_TEXT_* */
#include <Black/Interface.h>
#include <Black/TribeInfo.h>
#include <Black/FieldInfo.h>
#include <Black/Creature.h>
#include <Black/LandFeature.h>
#include <Black/AbodeInfo.h>
#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameOSFile.h>
#include <Black/InterfaceStatus.h>
#include <Black/Pot.h>
#include <Black/PotInfo.h>
#include <Black/PSysGlobal.h>
#include <Black/Rand.h>
#include <Black/SpellWater.h>
#include <Black/ToolTips.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#define FIELD_INFO_FIRST_VALUE         0x120
#define FIELD_INFO_TAIL_VALUE          0x138
#define FIELD_GAME_TURNS_PER_GROWTH    10
#define FIELD_ALIGNMENT_GROWTH_SCALE   0.5f
#define FIELD_GROWTH_BASE              1.0f
#define FIELD_GROWTH_MULTIPLIER        2.0f
#define FIELD_RANDOM_POS_RADIUS_METRES 10.0f
#define FIELD_RANDOM_POS_CENTRE_METRES 5.0f
#define FIELD_TOUCH_RADIUS_METRES      5.0f
#define FIELD_ACTIVITY_NONE            0
#define FIELD_ACTIVITY_PLANT           1
#define FIELD_ACTIVITY_HARVEST         2
#define FIELD_DRAW_MIN_RIPENESS_RATIO 0.375f
#define FIELD_DRAW_SWAY_ANGLES        16
#define FIELD_DRAW_SWAY_SCALE         1.75f
#define FIELD_DRAW_FADE_OUT_START     -1.8f
#define FIELD_DRAW_FADE_OUT_HOLD      -0.8f
#define FIELD_DRAW_MAX_SNOW_LEVEL     0x40
#define FIELD_DRAW_SNOW_LEVEL_SCALE   0x40
#define FIELD_DRAW_ZOOM_TIME          1.0f
#define FIELD_DRAW_MILLISECONDS       0.001f

// Layout of the float tail of GFieldTypeInfo; its members upstream are only named up to RipenessForFood, and the
// rest are read here through the hex offsets the original used.
enum FIELD_INFO_VALUE
{
	FIELD_INFO_RIPENESS_FOR_GROWTH = 0x120,
	FIELD_INFO_HAND_FOOD_AMOUNT = 0x12c,
	FIELD_INFO_DRY_UNRIPE_RATE = 0x138,
	FIELD_INFO_DRY_RIPE_RATE = 0x13c,
	FIELD_INFO_RAIN_UNRIPE_RATE = 0x140,
	FIELD_INFO_RAIN_RIPE_RATE = 0x144,
	FIELD_INFO_UNRIPE_FOOD_RATIO = 0x14c,
	FIELD_INFO_WATER_RIPENESS = 0x150
};

static float GetFieldInfoValue(const GFieldTypeInfo* info, int offset)
{
	float          value;
	const uint8_t* data;
	if (offset < FIELD_INFO_TAIL_VALUE)
		data = (const uint8_t*)&info->field_0x120 + (offset - FIELD_INFO_FIRST_VALUE);
	else
		data = (const uint8_t*)info->field_0x138 + (offset - FIELD_INFO_TAIL_VALUE);
	memcpy(&value, data, sizeof(value));
	return value;
}

// Defined in Tree.cpp.
extern float SwayX[];

extern float SwayZ[];

// BW1W120 00ccf050
static LH3DColor FieldRipeColor(0xff, 0xff, 0xff, 0xff);

// BW1W120 00ccf054
static LH3DColor FieldGrowingColor(0x79, 0x91, 0x19, 0xff);

// BW1W120 00ccf058
static LH3DColor FieldSeedlingColor(0xaa, 0xd4, 0x43, 0xff);

static uint32_t ModulateFieldColor(uint32_t a, uint32_t b)
{
	return ((((a >> 24) * (b >> 24)) >> 8) << 24) | (((((a >> 16) & 0xff) * ((b >> 16) & 0xff)) >> 8) << 16) |
	       (((((a >> 8) & 0xff) * ((b >> 8) & 0xff)) >> 8) << 8) | (((a & 0xff) * (b & 0xff)) >> 8);
}

GFieldTypeInfo GFieldTypeInfo::Infos[FIELD_INFO_TYPE_LAST];

bool32_t GFieldTypeInfo::IsOkToCreateAtPos(const MapCoords& coords, float y_angle, float scale) const
{
	return coords.IsSuitableForFixed(GetMesh(), y_angle, scale) != false;
}

void Field::ToBeDeleted(bool32_t delete_now)
{
	Abode::ToBeDeleted(delete_now);
}

char* Field::GetDebugText()
{
	return "Field:";
}

float Field::GetMeshRadius() const
{
	return 5.0f;
}

MapCoords Field::GetDoorPos()
{
	return Pos;
}

float Field::Get2DRadius()
{
	return 5.0f;
}

MapCoords Field::GetArrivePos()
{
	return Pos;
}

uint32_t Field::GetSaveType()
{
	return GAME_THING_TYPE_FIELD;
}

bool Field::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t Field::CanBecomeAPhysicsObject()
{
	return false;
}

RESOURCE_TYPE Field::GetResourceType()
{
	return RESOURCE_TYPE_FOOD;
}

PlannedMultiMapFixed* Field::ConvertToPlanned()
{
	return NULL;
}

uint32_t Field::GetCreatureBeliefType()
{
	return CREATURE_BELIEF_TYPE_FIELD;
}

bool32_t Field::CanBePoodOn(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBePickedUpByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeStompedOnByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeGivenToVillager(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBePutInAStoragePit(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeDestroyedByStoning(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeExaminedByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::CanBeEatenByCreature(Creature* param_1)
{
	return true;
}

bool32_t Field::CanBeSleptNextToByCreature(Creature* param_1)
{
	return false;
}

bool32_t Field::IsBeingBuilt(Creature* param_1)
{
	return false;
}

bool32_t Field::NeedsRepair(Creature* param_1)
{
	return false;
}

bool32_t Field::IsTuggable()
{
	return false;
}

bool32_t Field::IsLockedInInteract()
{
	return true;
}

bool32_t Field::CanBeHiddenIn()
{
	return false;
}

bool32_t Field::CanBeDestroyedBySpell(Spell* param_1)
{
	return false;
}

uint32_t Field::GetOverwriteInteractableToolTip()
{
	return HELP_TEXT_TOOLTIP_PICK_UP;
}

GPlayer* Field::GetPlayer()
{
	if (town.Get() != NULL)
	{
		return town.Get()->GetPlayer();
	}
	return NULL;
}

bool32_t Field::IsField(Creature* creature)
{
	return true;
}

int Field::IsField()
{
	return true;
}

Town* Field::GetTown()
{
	return town.Get();
}

// BW1W120 00527cc0 BW1M119 010da9e0
GFieldInfo::~GFieldInfo() {}

// BW1W120 00527da0 BW1M119 010d6540
GFieldTypeInfo::~GFieldTypeInfo() {}

// BW1W120 00527dd0 BW1M119 010da5b0
Field::Field(const MapCoords& coords, const GFieldTypeInfo* type, const GAbodeInfo* abode_info, Town* owner_town,
             float y_angle, float food, int wood)
	: Abode(coords, abode_info, owner_town, y_angle, 1.0f, food, wood)
{
	CollideData = NULL;
	next.Set(NULL);
	town.Set(NULL);
	type_info = (GFieldTypeInfo*)type;
	GGame::g_game->GameLists.fields.AddToFirst(this);
	town.Set(owner_town);
	if (owner_town != NULL)
	{
		owner_town->FieldList.Add(this);
		owner_town->SetTownArea(this);
	}
	field_0x11c = GAME_RAND(64, FIELD_GAME_TURNS_PER_GROWTH);
	field_0xcc = 0;
	Ripeness = 0.0f;
	FoodAmount = 0.0f;
	field_0xe4 = -1.0f;
	GrowthZoomer.SetPosition(-1.0f);
}

// BW1W120 00527f50 BW1M119 010dac70
bool32_t Field::BenefitsFromHavingWaterSprinkledOnIt(Creature* creature)
{
	return IsFieldWhichNeedsWatering(creature);
}

// BW1W120 00528090 BW1M119 010daaf0
Field::~Field() {}

// BW1W120 005280c0
bool32_t Field::CreatureMustAvoid(Creature* creature)
{
	return creature != NULL && !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && IsOnFire();
}

// BW1W120 00528100 BW1M119 010d9e30
void Field::DeleteDependancys()
{
	// Leaving the farm state may unlink further farmers, so the next one is looked up by its villager.
	Villager* farmer = Farmers.FindNext(NULL);
	while (farmer != NULL)
	{
		Villager* following = Farmers.FindNext(farmer);
		farmer->SetTopState(VILLAGER_STATE_DECIDE_WHAT_TO_DO);
		farmer->TargetThing = NULL;
		farmer = following;
	}
	if (town.Get() != NULL && town.Get()->FieldList.Find(this) != NULL)
	{
		town.Get()->FieldList.Remove(this);
		town.Get()->SetTownArea();
	}
	if (IsObjectInMap())
		RemoveMapObject();
	GGame::g_game->GameLists.fields.Remove(this);
}

// BW1W120 00528280 BW1M119 010d9c90
Field* Field::Create(const MapCoords& coords, const GFieldTypeInfo* type_info, Town* town, float y_angle, float food,
                     int wood)
{
	MapCoords         position = coords;
	const GAbodeInfo* abode_info = &GAbodeInfo::GetInfo()[ABODE_INFO_CELTIC_FIELD];
	if (town != NULL)
		abode_info = GAbodeInfo::Find(town->GetTribe()->type, ABODE_NUMBER_FIELD);
	Field* field = NEW(157) Field(position, type_info, abode_info, town, y_angle, food, wood);
	if (field != NULL)
	{
		field->CallVirtualFunctionsForCreation(position);
		field->Init(0, 0, 0);
	}
	return field;
}

// BW1W120 00528340 BW1M119 010d9a20
void Field::RemoveFarmer(Villager* farmer)
{
	if (Farmers.IsThisInList(farmer))
		Farmers.Remove(farmer, true);
	farmer->TargetThing = NULL;
}

// BW1W120 005283e0
void Field::AddFarmer(Villager* farmer)
{
	if (Farmers.IsThisInList(farmer) || farmer == NULL)
		return;
	Farmers.Add(farmer);
}

// BW1W120 005284c0
static LH3DColor BlendColor(int amount, LH3DColor* from, LH3DColor* to)
{
	LH3DColor result;
	result.b = (uint8_t)((from->b * (255 - amount) + to->b * amount) / 255);
	result.g = (uint8_t)((from->g * (255 - amount) + to->g * amount) / 255);
	result.r = (uint8_t)((from->r * (255 - amount) + to->r * amount) / 255);
	result.a = 0xff;
	return result;
}

// BW1W120 00528570 BW1M119 01039a50
void Field::Draw()
{
	float ripenessForGrowth;
	memcpy(&ripenessForGrowth, &type_info->field_0x120, sizeof(ripenessForGrowth));
	if (ripenessForGrowth * FIELD_DRAW_MIN_RIPENESS_RATIO > Ripeness)
		return;
	if ((float)GPotInfo::GetInfo()[POT_INFO_HAND_FOOD].StartMultiPickupAmount > FoodAmount)
		return;

	field_0xe4 = 0.0f;
	float missingFood = 1.0f - FoodAmount / type_info->MaxFood;
	field_0xe4 = -missingFood;

	LH3DColor color = FieldRipeColor;
	float     savedX = 0.0f;
	float     savedZ = 0.0f;
	bool      swayed = false;
	if (Ripeness < ripenessForGrowth)
	{
		color = BlendColor((int)(missingFood * 255.0f), &FieldGrowingColor, &FieldSeedlingColor);
	}
	else if (Ripeness < type_info->RipenessForFood)
	{
		color = BlendColor(
			(int)((Ripeness - ripenessForGrowth) / (type_info->RipenessForFood - ripenessForGrowth) * 255.0f),
			&FieldGrowingColor, &FieldRipeColor);
	}
	else
	{
		savedX = Game3dObject->matrix._21;
		savedZ = Game3dObject->matrix._23;
		swayed = true;
		uint32_t angleIndex = (uint32_t)((uint32_t)this >> 16) & (FIELD_DRAW_SWAY_ANGLES - 1);
		Game3dObject->matrix._21 = GetScale() * SwayX[angleIndex] * FIELD_DRAW_SWAY_SCALE;
		Game3dObject->matrix._23 = GetScale() * SwayZ[angleIndex] * FIELD_DRAW_SWAY_SCALE;
	}

	GrowthZoomer.SetDestinationWithSpeedAndTime(field_0xe4, 0.0f, FIELD_DRAW_ZOOM_TIME);
	GrowthZoomer.Update(LH3DTech::GetGameTimeInc() * FIELD_DRAW_MILLISECONDS);

	float         zoom = GrowthZoomer.GetCurrentValue();
	Game3DObject* object = Game3dObject;
	float         savedY = object->matrix._42;
	if (zoom < FIELD_DRAW_FADE_OUT_START)
	{
		object->SetDrawWithGlobalAlpha(true);
		uint32_t alpha = (uint32_t)(int)(((zoom - FIELD_DRAW_FADE_OUT_START) * 2.0f + 1.0f) * 255.0f) & 0xff;
		object->color = (object->color & LH3D_COLOR_RGB_MASK) | (alpha << 24);
		zoom = FIELD_DRAW_FADE_OUT_HOLD;
	}
	object = Game3dObject;
	object->matrix._42 += object->scale * object->GetMesh()->GetBoundingBox().size.y * zoom * 2.0f;
	object->SnowLevelScale = FIELD_DRAW_SNOW_LEVEL_SCALE;
	object->MaxSnowLevel = FIELD_DRAW_MAX_SNOW_LEVEL;

	object = Game3dObject;
	FireEffect* fire = GetFireEffect();
	if (fire != NULL)
	{
		uint32_t charing = fire->GetFireEffectCharingColor();
		uint32_t specular = fire->GetFireEffectSpecularColor();
		object->CombineColorFromPos(ModulateFieldColor(charing, color.GetColor()), specular);
		object->AddForDrawing(this);
		DrawFireEffect();
	}
	else
	{
		object->CombineColorFromPos(color.GetColor(), 0);
		object->AddForDrawing(this);
	}

	Game3dObject->matrix._42 = savedY;
	if (swayed)
	{
		Game3dObject->matrix._21 = savedX;
		Game3dObject->matrix._23 = savedZ;
	}
}

// BW1W120 005288d0 BW1M119 010d9600
void Field::GetFireGPHXDrawn(bool* param_1, bool* param_2, bool* param_3, bool* param_4)
{
	Object::GetFireGPHXDrawn(param_1, param_2, param_3, param_4);
	*param_4 = false;
}

// BW1W120 00528900 BW1M119 010d9550
bool32_t Field::IsEffectReceiver(EffectValues* effect)
{
	if (ValidForPlaceInHand(NULL))
		return true;
	return effect == NULL || effect->numbers.values[EFFECT_TYPE_BURN] <= 0.0f;
}

// BW1W120 00528970 BW1M119 010d9310
MapCoords Field::GetRandomFieldPos()
{
	MapCoords result = Pos;
	float     offset_x = FIELD_RANDOM_POS_CENTRE_METRES - GAME_FLOAT_RAND(356, FIELD_RANDOM_POS_RADIUS_METRES);
	float     offset_z = FIELD_RANDOM_POS_CENTRE_METRES - GAME_FLOAT_RAND(357, FIELD_RANDOM_POS_RADIUS_METRES);
	result.SetMetersX(Pos.MetersX() + offset_x);
	result.SetMetersZ(Pos.MetersZ() + offset_z);
	return result;
}

// BW1W120 00528a40 BW1M119 010d9070
void Field::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	Game3dObject = Game3DObject::Create(LH3DObject::MORPHABLE);
	Game3dObject->SetCastDynamicShadow(true);
	Game3dObject->importance = 0.0f;
	Game3dObject->SetMesh(LH3DMesh::GetPackedMesh(GetMesh()), NULL, NULL);
	Game3dObject->SetFootPrintOnTexture(true);
	float scale = GetScale();
	float z_angle = GetZAngle();
	float y_angle = GetYAngle();
	float x_angle = GetXAngle();
	Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, scale);
	Game3dObject->UpdateMelting();
	InitialiseIsFixedForMapList();
	AllocateMultiChild();
	if (!IsInMagicHand() && !(GameThing::Flags & (GAME_THING_FLAG_UNAVAILABLE | GAME_THING_FLAG_PSYS_FLYING)))
		InsertMapObject();
	GrowthZoomer.SetPosition(-1.0f);
	field_0xe4 = -1.0f;
}

// BW1W120 00528ce0 BW1M119 010d8b50
uint32_t Field::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char     text[200];
	char     coord_text[200];
	uint32_t saved = CheckAndSetSaved();
	if (saved)
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		uint32_t  type_index = (uint32_t)(type_info - GFieldTypeInfo::GetInfo());
		float     y_angle = GetYAngle();
		Town*     owner = GetTown();
		if (owner == NULL || owner->ID == (uint32_t)-1)
		{
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_FIELD),
			        relative.ConvertToText(coord_text), type_index, (double)y_angle);
		}
		else
		{
			sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_NEW_TOWN_FIELD), owner->ID,
			        relative.ConvertToText(coord_text), type_index, (double)y_angle);
		}
		GSetup::WriteToFile(this, file, text, strlen(text));
	}
	return saved;
}

// BW1W120 00528ef0 BW1M119 010d89d0
bool32_t Field::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

// BW1W120 00528f30 BW1M119 010d8810
float Field::ApplyWaterSpell(SpellWater* spell)
{
	float result = Object::ApplyWaterSpell(spell);
	if (spell->GetPlayer() != NULL)
	{
		spell->GetPlayer()->ConsiderMakingCreatureMimicPlayer(
			spell->GetInterfaceStatus(), DETECTED_PLAYER_ACTION_CAST_WATER_ON_CROPS, this, MAGIC_TYPE_WATER);
	}
	if (IsOnFire())
		return result;
	if ((float)field_0xcc <= type_info->MaxGrowthStages)
	{
		field_0xcc = (uint8_t)(int)(type_info->MaxGrowthStages + 1.0f);
	}
	else if (Ripeness <= type_info->RipenessForFood)
	{
		float water = GetFieldInfoValue(type_info, FIELD_INFO_WATER_RIPENESS);
		Ripeness += water;
		FoodAmount += water * type_info->MaxFood / type_info->RipenessForFood;
	}
	return result;
}

// BW1W120 00529020 BW1M119 01055d40
uint32_t Field::Process()
{
	Abode::Process();
	if ((GGame::g_game->GetGameTurn() + field_0x11c) % FIELD_GAME_TURNS_PER_GROWTH != 0 || IsOnFire() == true)
		return true;
	if ((float)field_0xcc < type_info->MaxGrowthStages || Ripeness > type_info->RipenessForFood)
		return true;
	bool32_t was_ripe = IsUnripe();
	float    growth = (Pos.GetAlignment() * FIELD_ALIGNMENT_GROWTH_SCALE + FIELD_GROWTH_BASE) * FIELD_GROWTH_MULTIPLIER;
	LHPoint  point = Pos.GetLHPoint();
	bool     raining = GClimate::IsRaining(point);
	bool     growing = Ripeness < GetFieldInfoValue(type_info, FIELD_INFO_RIPENESS_FOR_GROWTH);
	if (raining)
		growth *= GetFieldInfoValue(type_info, growing ? FIELD_INFO_RAIN_UNRIPE_RATE : FIELD_INFO_RAIN_RIPE_RATE);
	else
		growth *= GetFieldInfoValue(type_info, growing ? FIELD_INFO_DRY_UNRIPE_RATE : FIELD_INFO_DRY_RIPE_RATE);
	Ripeness += growth;
	FoodAmount += growth * type_info->MaxFood / type_info->RipenessForFood;
	// The original tests IsUnripe() twice in a row here (never true both ways); the intent is
	// recovered as "the field has just ripened".
	if (!was_ripe && IsUnripe())
	{
		Town* owner = GetTown();
		if (owner != NULL)
		{
			owner->DesireDirty = true;
			owner->DesireDirtyTimer = 0;
		}
	}
	return true;
}

// BW1W120 005291a0 BW1M119 010d8750
bool32_t Field::PlantCrop(const MapCoords& coords)
{
	if ((float)field_0xcc < type_info->MaxGrowthStages)
	{
		field_0xcc++;
		return true;
	}
	return false;
}

// BW1W120 00529210 BW1M119 010d86e0
bool32_t Field::GetPlantCropPos()
{
	return (float)field_0xcc < type_info->MaxGrowthStages;
}

// BW1W120 00529240 BW1M119 010d8630
bool32_t Field::GetHarvestCropPos(Villager* villager, MapCoords& pos)
{
	if (Ripeness < type_info->RipenessForFood)
		return false;
	pos = GetRandomFieldPos();
	return true;
}

// BW1W120 00529290 BW1M119 inlined
bool32_t Field::IsTouching(const MapCoords& coords)
{
	float centre_x = Pos.MetersX();
	float centre_z = Pos.MetersZ();
	float x = coords.MetersX();
	float z = coords.MetersZ();
	return x >= centre_x - FIELD_TOUCH_RADIUS_METRES && x < centre_x + FIELD_TOUCH_RADIUS_METRES &&
	       z >= centre_z - FIELD_TOUCH_RADIUS_METRES && z < centre_z + FIELD_TOUCH_RADIUS_METRES;
}

// BW1W120 00529350 BW1M119 01000690
int Field::GetFieldActivity(int param_1)
{
	if (GetPercentFull() < 1.0f)
		return FIELD_ACTIVITY_PLANT;
	if (Ripeness >= GetFieldInfoValue(type_info, FIELD_INFO_RIPENESS_FOR_GROWTH))
		return FIELD_ACTIVITY_HARVEST;
	return FIELD_ACTIVITY_NONE;
}

// BW1W120 005293a0 BW1M119 010d8040
float Field::GetDesireToBeFarmed()
{
	if (GetFireEffect() != NULL || IsFunctional() != true)
		return 0.0f;
	float farmer_ratio = (float)Farmers.count / (float)type_info->Capacity;
	if (farmer_ratio > 1.0f)
		farmer_ratio = 1.0f;
	float free_farmer_ratio = 1.0f - farmer_ratio;
	float percent_full = GetPercentFull() < 1.0f ? GetPercentFull() : 1.0f;
	int   activity = GetFieldActivity(0);
	if (activity == FIELD_ACTIVITY_HARVEST)
	{
		if (Ripeness >= type_info->RipenessForFood)
			return free_farmer_ratio;
		return 0.0f;
	}
	if (activity == FIELD_ACTIVITY_PLANT)
		return (1.0f - percent_full) * free_farmer_ratio * free_farmer_ratio * free_farmer_ratio;
	return 0.0f;
}

// BW1W120 00529500
float Field::GetPercentFull()
{
	return (float)field_0xcc / type_info->MaxGrowthStages;
}

// BW1W120 00529520 BW1M119 010d7e60
bool32_t Field::InterfaceSetInMagicHand(GInterfaceStatus* status)
{
	int  amount = (int)GetFieldInfoValue(type_info, FIELD_INFO_HAND_FOOD_AMOUNT);
	Pot* pot =
		Pot::Create(Pos, &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD], amount, NULL, GetTown(), false, 0.0f, 1.0f, false);
	if (pot != NULL)
		status->PlaceObjectInMagicHand(pot);
	RemoveFood((float)amount);
	return false;
}

// BW1W120 005295a0 BW1M119 010d7c70
float Field::RemoveFood(float amount)
{
	if (FoodAmount <= 0.0f || (float)field_0xcc < type_info->MaxGrowthStages)
		return 0.0f;
	int   whole_amount = (int)amount;
	int   removed = whole_amount;
	bool  unripe = Ripeness < type_info->RipenessForFood;
	float unripe_ratio = GetFieldInfoValue(type_info, FIELD_INFO_UNRIPE_FOOD_RATIO);
	if (unripe)
		removed = (int)(amount * unripe_ratio + whole_amount);
	if ((float)removed < FoodAmount)
	{
		FoodAmount -= (float)removed;
		return (float)whole_amount;
	}
	SetTemperature(0.0f, NULL);
	Town* owner = GetTown();
	if (owner != NULL)
	{
		owner->DesireDirty = true;
		owner->DesireDirtyTimer = 0;
	}
	if (unripe)
	{
		FoodAmount = 0.0f;
		return (float)(int)(amount * unripe_ratio);
	}
	int taken = (int)FoodAmount;
	FoodAmount = 0.0f;
	field_0xcc = 0;
	Ripeness = 0.0f;
	return (float)taken;
}

// BW1W120 00529700
float Field::GetFoodValue()
{
	if (Ripeness < type_info->RipenessForFood)
		return 0.0f;
	return FoodAmount;
}

// BW1W120 00529730 BW1M119 010d7950
uint32_t Field::ProcessInInteract(GInterfaceStatus* status)
{
	Pot* pot = dynamic_cast<Pot*>(status->GetFirstObjectInCurrentHand());
	if (pot == NULL)
		return false;
	RESOURCE_TYPE   type = GetResourceType();
	const GPotInfo* hand_info = &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD];
	int             amount = hand_info->GetAmountToPickUpDuringMultiPickup(status->GetMultiPickupTicks());
	if ((float)amount > FoodAmount)
		amount = (int)FoodAmount;
	PSysGlobal::SetMultiPickUpFraction(status, PSysGlobal::PICKUP_TYPE_FOOD,
	                                   hand_info->GetSoundFractionThroughMultiPickUp(status->GetMultiPickupTicks()));
	int room = pot->GetInfo()->MaxHandResource;
	if (room != 0)
	{
		room -= pot->GetResource(pot->GetResourceType());
		if (room < amount)
			amount = room;
	}
	if (IsUnripe())
		amount /= 2;
	if (amount <= 0)
	{
		PSysGlobal::StopMultiPickup(status);
		return false;
	}
	RemoveFood((float)amount);
	pot->AddResource(type, amount, NULL, false, NULL, 0);
	if (GameThing::Flags & GAME_THING_FLAG_UNAVAILABLE)
		PSysGlobal::StopMultiPickup(status);
	if (status->GetPlayer() == GGame::g_game->MyPlayer())
		ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_AMOUNT, (float)pot->ResourceAmount);
	return true;
}

// BW1W120 005298d0 BW1M119 01097400
bool32_t Field::IsUnripe()
{
	return Ripeness >= type_info->RipenessForFood;
}

// BW1W120 00529900 BW1M119 010d7630
bool32_t Field::NetworkFriendlyStartLockedSelect(GInterfaceStatus* status)
{
	const GPotInfo* hand_info = &GPotInfo::GetInfo()[POT_INFO_HAND_FOOD];
	uint32_t        amount = hand_info->StartMultiPickupAmount;
	if ((float)amount > FoodAmount)
		amount = (uint32_t)FoodAmount;
	if (IsUnripe())
		amount >>= 1;
	if (amount == 0)
		return false;
	RemoveFood((float)amount);
	Pot* pot = Pot::Create(status->Pos, hand_info, amount, NULL, GetTown(), false, 0.0f, 1.0f, false);
	if (pot == NULL)
		return false;
	status->PlaceObjectInMagicHand(pot);
	status->MultiPickupPlayer = Pos.CalculateMostInfluentialPlayer();
	PSysGlobal::StartMultiPickup(status, Pos, PSysGlobal::PICKUP_TYPE_FOOD);
	return true;
}

// BW1W120 005299e0 BW1M119 010d75b0
bool32_t Field::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return Ripeness > 0.0f && FoodAmount > 1.0f;
}

// BW1W120 00529a20 BW1M119 010d7520
bool32_t Field::NetworkUnfriendlyLockedSelect(ControlHandUpdateInfo* info)
{
	return Ripeness > 0.0f && FoodAmount > 0.0f;
}

// BW1W120 00529a60 BW1M119 010d7420
bool32_t Field::NetworkUnfriendlyEndLockedSelect()
{
	if (GetPlayer() == GGame::g_game->MyPlayer())
	{
		Pot* pot = dynamic_cast<Pot*>(GGame::g_game->MyInterface()->GetStatus()->GetFirstObjectInCurrentHand());
		if (pot != NULL)
			ToolTips::ForceToolTips(HELP_TEXT_TOOLTIP_AMOUNT, (float)pot->ResourceAmount);
	}
	return true;
}

// BW1W120 00529af0 BW1M119 010d73a0
bool32_t Field::NetworkFriendlyEndLockedSelect(GInterfaceStatus* status)
{
	PSysGlobal::StopMultiPickup(status);
	return true;
}

// BW1W120 00529b10 BW1M119 010d6f10
bool32_t Field::Save(GameOSFile& file)
{
	if (!Abode::Save(file))
		return false;
	file.WriteInfo(type_info);
	file.WriteIt(field_0xc8);
	file.WriteIt(FoodAmount);
	file.WritePtr(town.Get());
	file.WriteIt(field_0x11c);
	file.WriteIt(field_0xcc);
	file.WriteIt(Ripeness);
	file.WriteSafe(Farmers);
	uint8_t saved_0xe0 = (uint8_t)field_0xe0;
	file.WriteIt(saved_0xe0);
	return true;
}

// BW1W120 00529d60 BW1M119 010d69b0
bool32_t Field::Load(GameOSFile& file)
{
	if (!Abode::Load(file))
		return false;
	const GBaseInfo* info = NULL;
	file.ReadInfo(&info);
	type_info = (GFieldTypeInfo*)info;
	file.ReadIt(field_0xc8);
	file.ReadIt(FoodAmount);
	file.ReadPtr((GameThing**)&town);
	file.ReadIt(field_0x11c);
	file.ReadIt(field_0xcc);
	file.ReadIt(Ripeness);
	file.ReadSafe(Farmers);
	uint8_t loaded_0xe0 = 0;
	file.ReadIt(loaded_0xe0);
	field_0xe0 = loaded_0xe0;
	return true;
}

// BW1W120 00529fb0 BW1M119 010d68b0
uint32_t Field::GetDiscipleStateIfInteractedWith(GInterfaceStatus* status, Villager* villager)
{
	if (status->GetPlayer() == villager->GetPlayer())
		return IsBuilt() == true ? VILLAGER_DISCIPLE_FARMER : VILLAGER_DISCIPLE_BUILDER;
	return VILLAGER_DISCIPLE_NONE;
}

// BW1W120 0052a010 BW1M119 010d6770
uint32_t Field::DestroyedByEffect(GPlayer* param_1, float param_2)
{
	if (GetFireEffect() != NULL)
		GetFireEffect()->ToBeDeleted(false);
	return true;
}

// BW1W120 0052a050 BW1M119 010d6700
float Field::ReduceLifeDueToBurning(float param_1, GPlayer* param_2)
{
	RemoveFood(param_1 * type_info->MaxFood);
	return 1.0f;
}

// BW1W120 0052a080
float Field::GetPercentFullWithFood()
{
	return FoodAmount / type_info->MaxFood;
}

// BW1W120 0052a0a0 BW1M119 010d6650
float Field::ReduceLife(float value, GPlayer* player)
{
	return GetLife();
}

// BW1W120 0052a0b0
bool32_t Field::Built()
{
	bool32_t built = Abode::Built();
	RequestChangeTexture(this);
	return built;
}
