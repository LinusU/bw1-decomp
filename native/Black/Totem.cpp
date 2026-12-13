// Native, non-matching implementations of the Totem functions that upstream has not decompiled yet.
#include <Black/InterfaceStatus.h>
#include <Black/Totem.h>

// BW1W120 00737430 BW1M119 0154c400
void Totem::ToBeDeleted(int delete_now)
{
	DeleteDependancys();
	Abode::ToBeDeleted(delete_now);
}

// BW1W120 00737410 BW1M119 0154c480
void Totem::Delete()
{
	DeleteDependancys();
	Abode::Delete();
}

// BW1W120 00737520 BW1M119 0154c080
bool32_t Totem::ValidForLockedSelectProcess(GInterfaceStatus* status)
{
	return status->GetPlayer() == GetPlayer() && IsFunctional() && IsBuilt();
}
