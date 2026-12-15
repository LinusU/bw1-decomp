#include "MobileStatic.h"
#include "MobileStaticInfo.h"
#include "GameOSFile.h" /* For class GameOSFile */
#include "Landscape.h"  /* For GLandscape */
#include "Player.h"
#include <chlasm/AllMeshes.h> /* For MSH_B_*_FENCE */
#include "AnimatedStatic.h"
#include "AnimatedStaticInfo.h"
#include "Artifact.h"
#include "Bonfire.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameReturns.h"
#include "PhysicsObject.h"
#include "Rock.h"
#include "Script.h"
#include "Setup.h"
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DJustFootPrint.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <stdio.h>
#include <string.h>

GMobileStaticInfo GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_LAST];

bool32_t MobileStatic::CanBecomeAPhysicsObject()
{
	return true;
}

bool32_t MobileStatic::BlocksTownClearArea() const
{
	return false;
}

SCRIPT_OBJECT_TYPE MobileStatic::GetScriptObjectType()
{
	return SCRIPT_OBJECT_TYPE_MOBILE_STATIC;
}

bool MobileStatic::ChecksVerticesVObjects()
{
	return true;
}

bool32_t MobileStatic::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadPtr((GameThing**)&Parent);
		file.ReadIt(XAngle);
		file.ReadIt(ZAngle);
		return true;
	}
	return false;
}

bool32_t MobileStatic::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WritePtr(Parent);
		file.WriteIt(XAngle);
		file.WriteIt(ZAngle);
		return true;
	}
	return false;
}

MobileStatic::~MobileStatic() {}

void MobileStatic::ToBeDeleted(bool32_t delete_now)
{
	MultiMapFixed::ToBeDeleted(delete_now);
}

void MobileStatic::GetWorldMatrix(LHMatrix* matrix)
{
	LHPoint pos;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, pos);
	float scale = GetScale();
	if (scale != 1.0f)
	{
		matrix->SetYXZMatrixOnly(GetYAngle(), GetXAngle(), GetZAngle());
		matrix->PreScale(scale, scale, scale);
		matrix->SetTranslateOnly(pos);
		return;
	}
	matrix->SetYXZMatrixOnly(GetYAngle(), GetXAngle(), GetZAngle());
	matrix->SetTranslateOnly(pos);
}

bool32_t MobileStatic::CreatureMustAvoid(Creature* creature)
{
	return Object::CreatureMustAvoid(creature);
}

#ifdef VERSION_BW1WCI
GBaseOnly* GBaseOnly::Create(const MapCoords& coords, const GObjectInfo* info, float y_angle, float scale)
{
	GBaseOnly* base = NEW(700) GBaseOnly(coords, info, y_angle, scale);
	base->CallVirtualFunctionsForCreation(coords);
	return base;
}
#else
GBaseOnly* GBaseOnly::Create(const MapCoords& coords, const GObjectInfo* info)
{
	GBaseOnly* base = NEW(583) GBaseOnly(coords, info);
	base->CallVirtualFunctionsForCreation(coords);
	return base;
}
#endif

GBaseInfo* GMobileStaticInfo::GetBaseInfo(uint32_t& info_count)
{
	info_count = MOBILE_STATIC_INFO_LAST;
	return Infos;
}

// BW1W120 00608560 BW1M119 013c6550
GMobileStaticInfo::~GMobileStaticInfo() {}

// BW1W120 00d3ee54
LHListHead<GBaseOnly> GBaseOnly::AllBases;

namespace
{
const float METRES_PER_MAP_UNIT = MAP_COORDS_METRES_PER_CELL / MAP_COORDS_UNITS_PER_CELL;
const float UNIT_SCALE = 1.0f;
const float GATE_TOTEM_HOLD_LOWERING_MULTIPLIER = 0.7f;
const float SINGING_STONE_HOLD_LOWERING_MULTIPLIER = 0.4f;
const float NO_ROTATION = 0.0f;

// The one 3D object that every base is drawn with, whichever mesh it is given.
// BW1W120 00d3ee58
Game3DObject* BaseDrawObject = NULL;

void PlaceBaseDrawObject(const MapCoords& coords)
{
	LHPoint position((float)coords.x * METRES_PER_MAP_UNIT, LH3DIsland::GetAltitude(coords) + coords.altitude,
	                 (float)coords.z * METRES_PER_MAP_UNIT);
	BaseDrawObject->matrix.Translation(position);
	BaseDrawObject->scale = UNIT_SCALE;
	BaseDrawObject->y_angle = NO_ROTATION;
}

// Gives back the footprint of the base and takes the base out of the list of all bases.
// BW1W120 006094a0
void ReleaseBase(GBaseOnly* base)
{
	if (base->FootPrint != NULL)
	{
		base->FootPrint->Release();
		base->FootPrint = NULL;
	}
	if (GBaseOnly::AllBases.Get() == base)
	{
		GBaseOnly::AllBases.Set(base->next);
		return;
	}
	for (GBaseOnly* previous = GBaseOnly::AllBases.Get(); previous != NULL; previous = previous->next)
	{
		if (previous->next == base)
		{
			previous->next = base->next;
			return;
		}
	}
}
} // namespace

// BW1W120 00608710 BW1M119 013c8c20
MobileStatic::MobileStatic(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent, float y_angle,
                           float scale)
	: MultiMapFixed(coords, (const GMultiMapFixedInfo*)info, y_angle, scale, 0.0f, 0), Parent(parent), XAngle(0.0f),
	  ZAngle(0.0f)
{
}

// BW1W120 00608770 BW1M119 013c88d0
MobileStatic* MobileStatic::Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent,
                                   GPlayer* player, float y_angle, float scale)
{
	if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_BONFIRE])
	{
		return (MobileStatic*)Bonfire::Create(coords, MOBILE_STATIC_BONFIRE_TEMPERATURE, y_angle, scale);
	}

	MobileStatic* mobile_static;
	if (info->BaseOnlyType == MOBILE_STATIC_INFO_ROCK)
	{
		mobile_static = NEW(88) Rock(coords, info, parent, player, y_angle, scale);
	}
	else if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_SINGING_STONE_BASE])
	{
		return NULL;
	}
	else
	{
		mobile_static = NEW(97) MobileStatic(coords, info, parent, y_angle, scale);
	}
	if (mobile_static != NULL)
	{
		mobile_static->CallVirtualFunctionsForCreation(coords);
	}
	return mobile_static;
}

// BW1W120 00608840 BW1M119 013c8700
MobileStatic* MobileStatic::Create(const MapCoords& coords, const GMobileStaticInfo* info, Object* parent,
                                   GPlayer* player, float x_angle, float y_angle, float z_angle, float scale)
{
	MobileStatic* mobile_static = NULL;
	if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_SINGING_STONE_BASE])
	{
		mobile_static = (MobileStatic*)GBaseOnly::Create(coords, (const GObjectInfo*)info);
	}
	else if (info == &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_STREET_LANTERN])
	{
		return NULL;
	}
	else
	{
		mobile_static = Create(coords, info, parent, player, y_angle, scale);
	}
	if (mobile_static != NULL)
	{
		mobile_static->SetXYZAnglesAndScale(x_angle, y_angle, z_angle, scale);
	}
	return mobile_static;
}

// BW1W120 00609700 BW1M119 013c60f0
void MobileStatic::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle(), GetZAngle(), GetScale());
	}
}

// BW1W120 006088e0 BW1M119 013c82f0
uint32_t MobileStatic::SaveObject(LHOSFile& file, const MapCoords* coords)
{
	char text[200];
	char coord_text[200];

	if (CheckAndSetSaved())
	{
		MapCoords relative = (coords != NULL) ? (Pos - *coords) : Pos;
		if (Parent != NULL)
		{
			return 0;
		}
		sprintf(text, GSetup::GetCommandAsText(SCRIPT_FEATURE_COMMANDS_CREATE_MOBILE_STATIC),
		        relative.ConvertToText(coord_text), (const GMobileStaticInfo*)info - GMobileStaticInfo::GetInfo(),
		        (double)relative.Altitude(), (double)GetXAngle(), (double)GetYAngle(), (double)GetZAngle(),
		        (double)GetScale());
		GSetup::WriteToFile(this, file, text, strlen(text));
		if (IsTownArtifact() && GetTownArtifact() != NULL)
		{
			((TownArtifact*)GetTownArtifact())->SaveObject(file, *coords);
		}
		// Stones standing on the same spot are saved with this one.
		MobileStatic* other = dynamic_cast<MobileStatic*>(Pos.FindType(OBJECT_TYPE_MOBILE_STATIC, NULL));
		while (other != NULL)
		{
			if (Pos.WholeX() == other->Pos.WholeX() && Pos.WholeZ() == other->Pos.WholeZ() &&
			    Pos.Altitude() == other->Pos.Altitude() && other != this && info == other->info)
			{
				other->CheckAndSetSaved();
			}
			other = dynamic_cast<MobileStatic*>(Pos.FindType(OBJECT_TYPE_MOBILE_STATIC, other));
		}
		return CheckAndSetSaved();
	}
	return 0;
}

// BW1W120 00608d60 BW1M119 013c7ad0
void MobileStatic::SetXYZAnglesAndScale(float x_angle, float y_angle, float z_angle, float scale)
{
	bool32_t in_map = IsObjectInMap();
	if (in_map)
	{
		RemoveMapObject();
	}
	XAngle = x_angle;
	SetYJustAngle(y_angle);
	ZAngle = z_angle;
	SetJustScale(scale);
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, scale);
	}
	if (in_map)
	{
		InsertMapObject();
	}
}

// BW1W120 00608ce0 BW1M119 013c7c00
void MobileStatic::SetXYZAngles(float x_angle, float y_angle, float z_angle)
{
	bool32_t in_map = IsObjectInMap();
	if (in_map)
	{
		RemoveMapObject();
	}
	XAngle = x_angle;
	SetYJustAngle(y_angle);
	ZAngle = z_angle;
	if (Game3dObject != NULL)
	{
		Game3dObject->SetPosition(Pos, x_angle, y_angle, z_angle, GetScale());
	}
	if (in_map)
	{
		InsertMapObject();
	}
}

// BW1W120 00609110 BW1M119 0104fe20
bool32_t MobileStatic::IsFence()
{
	MESH_LIST mesh = info->GetMesh();
	return mesh == MSH_B_AMCN_FENCE || (mesh >= MSH_B_CELT_FENCE_SHORT && mesh <= MSH_B_CELT_FENCE_TALL);
}

// BW1W120 00609020 BW1M119 013c7590
bool32_t MobileStatic::IsToy(Creature* creature)
{
	MESH_LIST mesh = info->GetMesh();
	return mesh >= MSH_O_TOY_BALL && mesh <= MSH_O_TOY_SKITTLE;
}

// BW1W120 00609050 BW1M119 013c7510
bool32_t MobileStatic::IsToyBall(Creature* creature)
{
	return info->GetMesh() == MSH_O_TOY_BALL;
}

// BW1W120 00609070 BW1M119 013c7490
bool32_t MobileStatic::IsToyDie(Creature* creature)
{
	return info->GetMesh() == MSH_O_TOY_DIE;
}

// BW1W120 00609090 BW1M119 013c7410
bool32_t MobileStatic::IsToyCuddly(Creature* creature)
{
	return info->GetMesh() == MSH_O_TOY_CUDDLY;
}

// BW1W120 00608ac0 BW1M119 013c8210
void MobileStatic::AddToRoutePlan(RPHolder* holder, Creature* creature, int update,
                                  void(__cdecl* add_function)(int, Point2D, float, int))
{
	if (IsFence())
	{
		Object::AddToRoutePlan(holder, creature, update, add_function);
	}
	else
	{
		SimpleAddToRoutePlan(holder, creature, update, add_function);
	}
}

// BW1W120 006093a0 BW1M119 013c68c0
void GBaseOnly::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	InitialiseIsFixedForMapList();
	if (Flags & GAME_THING_FLAG_UNAVAILABLE)
	{
		return;
	}
	if (BaseDrawObject == NULL)
	{
		BaseDrawObject = Game3DObject::Create((LH3DObject::ObjectType)0);
	}
	BaseDrawObject->SetMesh(LH3DMesh::GetPackedMesh(info->GetMesh()), NULL, NULL);
	PlaceBaseDrawObject(coords);
	FootPrint = LH3DJustFootPrint::Create(BaseDrawObject);
	BaseDrawObject->SetMesh(LH3DMesh::g_pack->Meshes[0], NULL, NULL);
	next = AllBases.Get();
	AllBases.Set(this);
}

// BW1W120 00609540 BW1M119 013c6740
void GBaseOnly::Draw()
{
	Game3dObject = BaseDrawObject;
	PlaceBaseDrawObject(Pos);
	BaseDrawObject->AddForDrawing(this);
}

// BW1W120 006095c0 BW1M119 013c6660
void GBaseOnly::ToBeDeleted(int delete_now)
{
	ReleaseBase(this);
	Game3dObject = NULL;
	Object::ToBeDeleted(delete_now);
}

// BW1W120 006094e0 BW1M119 013c67f0
void GBaseOnly::ReleaseAll()
{
	for (GBaseOnly* base = AllBases.Get(); base != NULL;)
	{
		GBaseOnly* following = base->next;
		ReleaseBase(base);
		base = following;
	}
}

// BW1W120 00609130 BW1M119 inlined
static bool IsGateTotemOrWeepingStone(const GObjectInfo* info)
{
	long type = static_cast<const GMobileStaticInfo*>(info) - GMobileStaticInfo::Infos;
	return (type >= MOBILE_STATIC_INFO_GATE_TOTEM_APE && type <= MOBILE_STATIC_INFO_GATE_TOTEM_TIGER) ||
	       type == MOBILE_STATIC_INFO_WEEPING_STONE || type == MOBILE_STATIC_INFO_WEEPING_STONE_REWARD;
}

// BW1W120 00609180 BW1M119 inlined
static bool IsSingingStone(const GObjectInfo* info)
{
	return static_cast<const GMobileStaticInfo*>(info) - GMobileStaticInfo::Infos == MOBILE_STATIC_INFO_SINGING_STONE_1;
}

// BW1W120 006090b0 BW1M119 013c7310
bool MobileStatic::InteractsWithPhysicsObjects()
{
	if (IsToy(NULL) || IsGateTotemOrWeepingStone(info) || IsFence() || IsSingingStone(info))
	{
		return true;
	}
	MOBILE_STATIC_INFO baseOnlyType = static_cast<const GMobileStaticInfo*>(info)->BaseOnlyType;
	if (baseOnlyType == MOBILE_STATIC_INFO_ROCK || baseOnlyType == MOBILE_STATIC_INFO_IDOL)
	{
		return true;
	}
	return MultiMapFixed::InteractsWithPhysicsObjects();
}

// BW1W120 00608fc0 BW1M119 013c7680
void MobileStatic::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	if (IsFence() && !(Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE))
	{
		Object* hitBy = physics_object->GetGameObjectWhoHitMe();
		if (hitBy != NULL && hitBy->IsResourceStore(RESOURCE_TYPE_WOOD))
		{
			hitBy->DeleteObjectAndTakeResource(this, physics_object->status);
		}
	}
}

// BW1W120 00609270 BW1M119 013c6c20
PHYSICS_CONSTANTS_TYPE MobileStatic::GetPhysicsConstantsType()
{
	if (IsGateTotemOrWeepingStone(info) || IsSingingStone(info) ||
	    static_cast<const GMobileStaticInfo*>(info)->BaseOnlyType == MOBILE_STATIC_INFO_ROCK)
	{
		return PHYSICS_CONSTANTS_TYPE_ROCK;
	}
	if (IsFence())
	{
		return PHYSICS_CONSTANTS_TYPE_FENCE;
	}
	if (!IsToy(NULL))
	{
		return Object::GetPhysicsConstantsType();
	}
	switch (info->GetMesh())
	{
	case MSH_O_TOY_BALL:
		return PHYSICS_CONSTANTS_TYPE_TOY_BALL;
	case MSH_O_TOY_BOWLING_BALL:
		return PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
	case MSH_O_TOY_CUDDLY:
		return PHYSICS_CONSTANTS_TYPE_TOY_CUDDLY;
	case MSH_O_TOY_DIE:
		return PHYSICS_CONSTANTS_TYPE_TOY_DIE;
	case MSH_O_TOY_SKITTLE:
		return PHYSICS_CONSTANTS_TYPE_SKITTLE;
	}
	return PHYSICS_CONSTANTS_TYPE_ROCK;
}

// BW1W120 006091b0 BW1M119 01099370
HOLD_TYPE MobileStatic::GetHoldType()
{
	if (IsGateTotemOrWeepingStone(info) || IsSingingStone(info))
	{
		return HOLD_TYPE_SIDE;
	}
	if (IsToy(NULL))
	{
		MESH_LIST mesh = info->GetMesh();
		if (mesh == MSH_O_TOY_CUDDLY || mesh == MSH_O_TOY_SKITTLE)
		{
			return HOLD_TYPE_SIDE;
		}
	}
	return HOLD_TYPE_ABOVE;
}

// BW1W120 00609230 BW1M119 01099460
float MobileStatic::GetHoldLoweringMultiplier()
{
	if (IsGateTotemOrWeepingStone(info))
	{
		return GATE_TOTEM_HOLD_LOWERING_MULTIPLIER;
	}
	if (IsSingingStone(info))
	{
		return SINGING_STONE_HOLD_LOWERING_MULTIPLIER;
	}
	return Object::GetHoldLoweringMultiplier();
}

namespace
{
// Gate stones are the mobile statics whose base-only type is the ape gate totem; they are put on a gate stone plinth.
bool IsGateStone(const GObjectInfo* info)
{
	return static_cast<const GMobileStaticInfo*>(info)->BaseOnlyType == MOBILE_STATIC_INFO_GATE_TOTEM_APE;
}

bool IsGateStonePlinth(const AnimatedStatic* target)
{
	return static_cast<const GAnimatedStaticInfo*>(target->info) - GAnimatedStaticInfo::Infos ==
	       ANIMATED_STATIC_INFO_GATE_STONE_PLINTH;
}
} // namespace

// BW1W120 00608bb0 BW1M119 013c7ee0
uint32_t MobileStatic::ValidToApplyThisToObject(GInterfaceStatus* status, Object* target)
{
	if (IsGateStone(info))
	{
		AnimatedStatic* plinth = dynamic_cast<AnimatedStatic*>(target);
		return plinth != NULL && IsGateStonePlinth(plinth);
	}
	return IsFence() && target != NULL && target->IsResourceStore(RESOURCE_TYPE_WOOD);
}

// BW1W120 00608c30 BW1M119 013c7d30
uint32_t MobileStatic::ApplyThisToObject(GInterfaceStatus* status, Object* target, GestureSystemPacketData* packet)
{
	if (IsGateStone(info))
	{
		AnimatedStatic* plinth = dynamic_cast<AnimatedStatic*>(target);
		if (plinth == NULL)
		{
			return GAME_RETURNS_NONE;
		}
		plinth->AddGateStone(info->GetMesh());
		GoolooGooloo(this);
		ToBeDeleted(false);
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	if (IsFence() && target != NULL && target->IsResourceStore(RESOURCE_TYPE_WOOD) &&
	    !(Flags & GAME_THING_WITH_POS_FLAG_INDESTRUCTIBLE) && target->DeleteObjectAndTakeResource(this, status))
	{
		return GAME_RETURNS_RESOURCE_TAKEN;
	}
	return GAME_RETURNS_NONE;
}

// BW1W120 00608b30 BW1M119 013c8030
uint32_t MobileStatic::ApplyThisToMapCoord(GInterfaceStatus* status, const MapCoords& coords,
                                           GestureSystemPacketData* packet)
{
	if (IsFence())
	{
		MultiMapFixed* site = Pos.IsWithinBuilingSite();
		if (site != NULL && site->IsResourceStore(GetResourceType()) && site->DeleteObjectAndTakeResource(this, status))
		{
			return GAME_RETURNS_RESOURCE_TAKEN;
		}
	}
	ThrowObjectFromHand(status, false);
	return GAME_RETURNS_REMOVE_FROM_HAND;
}

// BW1W120 006096b0 BW1M119 013c62b0
RESOURCE_TYPE MobileStatic::GetResourceType()
{
	return IsFence() ? RESOURCE_TYPE_WOOD : RESOURCE_TYPE_NONE;
}

// BW1W120 006096d0 BW1M119 013c6210
int MobileStatic::GetDefaultResource()
{
	return IsFence() ? (int)GetWoodValue() : 0;
}

// BW1W120 00608f40 BW1M119 013c7780
void MobileStatic::GetBoundingSphere(LHPoint& centre, float& radius)
{
	float half_height = GetHeight() * 0.5f;
	float half_radius = Get2DRadius() * 0.5f;
	radius = (float)sqrt(half_radius * half_radius + half_height * half_height);
	centre.y = LH3DIsland::GetAltitude(Pos) + Pos.altitude + half_height;
	centre.x = (float)Pos.x * METRES_PER_MAP_UNIT;
	centre.z = (float)Pos.z * METRES_PER_MAP_UNIT;
}

// BW1W120 006088b0 BW1M119 013c8650
GPlayer* MobileStatic::GetPlayer()
{
	if (Parent != NULL)
	{
		return Parent->GetPlayer();
	}
	return GGame::g_game->GetNeutralPlayer();
}

// BW1W120 00608b10 BW1M119 013c8190
uint32_t MobileStatic::GetCreatureBeliefType()
{
	return IsRock() ? CREATURE_BELIEF_TYPE_ROCK : CREATURE_BELIEF_TYPE_MOBILE_OBJECT;
}

// BW1W120 00609210 BW1M119 013c6e20
bool MobileStatic::PhysicallyDestroysAbodes()
{
	PHYSICS_CONSTANTS_TYPE type = GetPhysicsConstantsType();
	return type == PHYSICS_CONSTANTS_TYPE_ROCK || type == PHYSICS_CONSTANTS_TYPE_BOWLING_BALL;
}
