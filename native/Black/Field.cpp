// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Field.h>
#include <Black/FieldInfo.h>
#include <Black/FieldTypeInfo.h>
#include <Black/Creature.h>
#include <Black/LandFeature.h>
#include <Black/Villager.h>

// BW1W120 00ccf868
GFieldInfo GFieldInfo::Infos[2];

// BW1W120 00529500
float Field::GetPercentFull()
{
	return (float)field_0xcc / type_info->MaxGrowthStages;
}

// BW1W120 0052a080
float Field::GetPercentFullWithFood()
{
	return FoodAmount / type_info->MaxFood;
}

// BW1W120 00529700
float Field::GetFoodValue()
{
	if (Ripeness < type_info->RipenessForFood)
		return 0.0f;
	return FoodAmount;
}

// BW1W120 005283e0
void Field::AddFarmer(Villager* farmer)
{
	if (Farmers.IsThisInList(farmer) || farmer == NULL)
		return;
	Farmers.Add(farmer);
}

// BW1W120 005280c0
bool32_t Field::CreatureMustAvoid(Creature* creature)
{
	return creature != NULL && !(creature->Flags & GAME_THING_WITH_POS_FLAG_CONTROLLED_BY_SCRIPT) && IsOnFire();
}

// BW1W120 0052a0b0
bool32_t Field::Built()
{
	bool32_t built = Abode::Built();
	RequestChangeTexture(this);
	return built;
}
