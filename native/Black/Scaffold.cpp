// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/Game3DObject.h>
#include <Black/Scaffold.h>
#include <Black/ScaffoldInfo.h>

// BW1W120 00d959d0
GScaffoldInfo GScaffoldInfo::Infos[SCAFFOLD_INFO_LAST];

// BW1W120 006e8500
void Scaffold::SetToZero()
{
	building_site = NULL;
	Planned = NULL;
	SecondPlanned = NULL;
	HandObject = NULL;
	FadeTime = 0;
	field_0x7c = 0;
	HandAngle = 0.0f;
	HandScale = 0.0f;
	Appearing = 0;
	field_0x88_1 = 0;
	WorkshopPosition = 0;
	field_0x88_8 = 0;
	HandAngleSet = 0;
	field_0x88_a = 0;
	DestroyWhenFinished = 0;
	field_0x88_c = 0;
	town = NULL;
	BuildingType = (ABODE_NUMBER)-1;
	field_0x94 = 0;
}

// BW1W120 006e8540
void Scaffold::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MobileObject::CallVirtualFunctionsForCreation(coords);
	if (!(GameThing::Flags & 1))
		HandObject = Game3DObject::Create((LH3DObject::ObjectType)1);
}

// BW1W120 006e9d10
int Scaffold::GetScaffoldValue()
{
	return (int)((GetScale() - 0.5f) * 4.9999995f + 0.5f);
}

// BW1W120 006e9d40
void Scaffold::SetScaffoldValue(uint32_t value)
{
	SetScale((float)value * 0.1f + 0.5f);
}

// BW1W120 006e9d30
int Scaffold::GetDefaultResource()
{
	return GetScaffoldValue() * ((const GObjectInfo*)info)->WoodValue;
}

// BW1W120 006eaea0
bool32_t Scaffold::IsResourceStore(RESOURCE_TYPE type)
{
	return type == RESOURCE_TYPE_WOOD && !IsAvailableToBeBuiltWith();
}

// BW1W120 006eaec0
bool32_t Scaffold::DeleteObjectAndTakeResource(Object* object, GInterfaceStatus* status)
{
	if (building_site == NULL)
		return false;
	DoDeleteObjectAndTakeResource(object, status);
	return true;
}
