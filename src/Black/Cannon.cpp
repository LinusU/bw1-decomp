#ifdef VERSION_BW1WCI

#include "Cannon.h"
#include "CannonAmmo.h"

#include <math.h>
#include <windows.h>
#include <chlasm/LHSample.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DLine.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LH3DLib/development/LHRandom.h>
#include <Lionhead/LHLib/ver5.0/LHWin.h>

#include "Audio.h"
#include "Game.h"
#include "Game3DObject.h"
#include "GameOSFile.h"
#include "Global.h"
#include "MapCoordsMeters.h"
#include "MobileStaticInfo.h"
#include "PhysicsObject.h"
#include "Script.h"
#include "Utils.h"

const float    Cannon::MaxBarrelAngle = PI_F / 3.0f;
const float    Cannon::ShotPitchSpeed = 45.0f;
const uint32_t Cannon::ShotsPerBurst = 8;
const uint32_t Cannon::ReloadTurns = 5;

LH3DMaterial* CannonTarget::Material;
LH3DTexture*  WaterDrop::Texture;
LH3DMaterial* WaterDrop::Material;

inline CannonTarget::CannonTarget()
{
	Time = 0;
	Sprites = LH3DSprite::Create(CANNON_TARGET_SPRITES, true);
	for (int i = 0; i < CANNON_TARGET_SPRITES; ++i)
	{
		if (!Material)
		{
			Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
			                                      g_weather_texture);
		}
		LH3DSprite* sprite = &Sprites[i];
		sprite->SetMaterial(Material);
		Material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
		sprite->FramesPerRow = CANNON_TARGET_COLUMNS;
		sprite->SetOffset(CANNON_TARGET_FRAME - i);
		sprite->SetHorizontal();
		sprite->SetSize(CANNON_TARGET_RADIUS);
	}
}

inline CannonTarget::~CannonTarget()
{
	if (Sprites)
	{
		Sprites->Release();
	}
}

inline void CannonTarget::Draw(const LHPoint& pos)
{
	Time -= LH3DTech::GetGameTimeInc();
	if (Time < 0)
	{
		Time = CANNON_TARGET_CYCLE;
	}
	float scale = Time * (1.0f / CANNON_TARGET_CYCLE) + CANNON_TARGET_MIN_SCALE;
	int   alpha = LH3D_COLOR_OPAQUE - (int)(scale * CANNON_TARGET_FADE);
	Sprites[1].colour = LH3DColor((alpha << 24) | LH3D_COLOR_RGB_MASK);
	float radius = scale * CANNON_TARGET_RADIUS;
	Sprites[1].SetSize(radius * CANNON_TARGET_GROWTH);
	for (int i = 0; i < CANNON_TARGET_SPRITES; i++)
	{
		Sprites[i].pos = pos;
		Sprites[i].AddDrawing();
	}
}

Cannon::Cannon() {}

Cannon::Cannon(const MapCoords& coords, const GMultiMapFixedInfo* info, GMobileStaticInfo* ammo_info, float y_angle,
               float scale)
	: MultiMapFixed(coords, info, y_angle, scale, 1.0f, false)
{
	BarrelAngle = 0.0f;
	BarrelPitch = 0.0f;
	AmmoInfo = ammo_info;
	LastBurstTurn = 0;
	ShotsFired = 0;
	GGame::g_game->GameLists.cannons.AddToFirst(this);
	Target = NEW(39) CannonTarget;
}

Cannon::~Cannon()
{
	GGame::g_game->GameLists.cannons.Remove(this);
	if (Target)
	{
		delete Target;
		Target = NULL;
	}
}

Cannon* Cannon::Create(const MapCoords& coords, const GMultiMapFixedInfo* info, GMobileStaticInfo* ammo_info,
                       float y_angle, float scale)
{
	Cannon* cannon = NEW(56) Cannon(coords, info, ammo_info, y_angle, scale);
	cannon->CallVirtualFunctionsForCreation(coords);
	return cannon;
}

void Cannon::CallVirtualFunctionsForCreation(const MapCoords& coords)
{
	MultiMapFixed::CallVirtualFunctionsForCreation(coords);
	Barrel = Game3DObject::Create(LH3DObject::STATIC);
	Barrel->SetMesh(LH3DMesh::GetPackedMesh(MSH_O_WATER_CANNON_CANNON), NULL, NULL);
	Barrel->SetDynamicLighting(true);
	Barrel->SetCastDynamicShadow(true);
	Barrel->importance = GetImportance();
	LHMatrix matrix;
	GetWorldMatrix(&matrix);
	BarrelPos.Set(matrix * LHPoint(CANNON_BARREL_OFFSET, CANNON_BARREL_HEIGHT, 0.0f));
	float       scale = GetScale();
	float       yAngle = GetYAngle();
	LH3DObject* object = Barrel;
	LHPoint     point;
	GLandscape::ConvertAbsoluteMapCoordToLandscapePoint(BarrelPos, point);
	point.y += LH3DIsland::GetAltitudeAndSetColorSpecular(BarrelPos, &object->color, &object->specular);
	object->LH3DObject::SetPosition(point, yAngle, scale);
}

void Cannon::ToBeDeleted(bool32_t delete_now)
{
	Ammo.ToBeDeletedAll();
	MultiMapFixed::ToBeDeleted(delete_now);
}

uint32_t Cannon::Process()
{
	for (LHLinkedNode<MobileStatic*>* node = Ammo.GetStart(); node != NULL;)
	{
		LHLinkedNode<MobileStatic*>* nextNode = node->next.Get();
		if ((!(node->payload->GameThingWithPos::Flags & GAME_THING_WITH_POS_FLAG_IN_PHYSICS) ||
		     node->payload->Pos.Altitude() <= 0.0f) &&
		    Pos.GetDistance(node->payload->Pos) > CANNON_SHOT_MIN_DISTANCE && node->payload->IsAvailable())
		{
			node->payload->ToBeDeleted(false);
		}
		if (node->payload->IsAvailable() != true)
		{
			Ammo.Remove(node->payload);
		}
		node = nextNode;
	}
	return true;
}

void Cannon::Fire()
{
	if (GGame::g_game->data.GetGameTurn() - LastBurstTurn > ReloadTurns)
	{
		CannonAmmo* shot = CreateShot();
		Ammo.Add(shot);
		if (++ShotsFired >= ShotsPerBurst)
		{
			LastBurstTurn = GGame::g_game->data.GetGameTurn();
			ShotsFired = 0;
		}
		GGlobal::Global.audio->PlaySoundEffect(shot, LH_SAMPLE_FIREATDOLPHIN_01, LH_SAMPLE_PLAY_TYPE_RESTART, 0, false,
		                                       false, AUDIO_SFX_BANK_TYPE_IN_GAME);
	}
}

LHPoint Cannon::GetShotVelocity()
{
	static float speed = 80.0f;
	MapCoords    direction = GUtils::GetPosFromAngle(GetBarrelYAngle(), speed);
	LHPoint      velocity;
	velocity.x = direction.MetersX();
	velocity.z = direction.MetersZ();
	velocity.y = ShotPitchSpeed * BarrelPitch;
	return velocity;
}

CannonAmmo* Cannon::CreateShot()
{
	CannonAmmo*  shot = CannonAmmo::Create(GetBarrelPos(), AmmoInfo, -HALF_PI_F, CANNON_SHOT_SCALE);
	static float xAngle = HALF_PI_F;
	static float zAngle = 0.0f;
	static float yAngle = GetYAngle();
	shot->SetXYZAngles(xAngle, yAngle, zAngle);
	shot->Game3dObject->SetDisappear(false);
	LHPoint velocity = GetShotVelocity();
	LHPoint angularVelocity(0.0f, 0.0f, 0.0f);
	shot->InitialisePhysics(velocity, angularVelocity, NULL, true, NULL);
	return shot;
}

void Cannon::SetOrientation(float angle, float pitch)
{
	CLAMP(angle, 0.0f, 1.0f);
	CLAMP(pitch, 0.0f, 1.0f);
	BarrelAngle = 0.5f - angle;
	BarrelAngle *= 2.0f;
	BarrelPitch = 0.5f - pitch;
}

bool32_t Cannon::Load(GameOSFile& file)
{
	if (MultiMapFixed::Load(file))
	{
		file.ReadIt(BarrelAngle);
		file.ReadIt(BarrelPos);
		file.ReadIt(BarrelPitch);
		file.ReadInfo((const GBaseInfo**)&AmmoInfo);
		file.ReadSafe(Ammo);
		file.ReadIt(LastBurstTurn);
		file.ReadIt(ShotsFired);
		return true;
	}
	return false;
}

bool32_t Cannon::Save(GameOSFile& file)
{
	if (MultiMapFixed::Save(file))
	{
		file.WriteIt(BarrelAngle);
		file.WriteIt(BarrelPos);
		file.WriteIt(BarrelPitch);
		file.WriteInfo(AmmoInfo);
		file.WriteSafe(Ammo);
		file.WriteIt(LastBurstTurn);
		file.WriteIt(ShotsFired);
		return true;
	}
	return false;
}

void Cannon::ResolveLoad()
{
	MultiMapFixed::ResolveLoad();
	Target = NEW(201) CannonTarget;
}

void Cannon::DrawTargetCross(LHPoint& point)
{
	LHPoint other = point;
	point.y = LH3DIsland::GetAltitude(point);
	other.y = LH3DIsland::GetAltitude(other);
	point.x += CANNON_CROSS_RADIUS;
	point.z += CANNON_CROSS_RADIUS;
	other.x -= CANNON_CROSS_RADIUS;
	other.z -= CANNON_CROSS_RADIUS;
	LH3DLine::AddLine(point, other, &LH3DColor(LH3D_COLOR_CHANNEL_MAX, 0, 0, LH3D_COLOR_OPAQUE), NULL);
	point.y = LH3DIsland::GetAltitude(point);
	other.y = LH3DIsland::GetAltitude(other);
	point.x -= 2.0f * CANNON_CROSS_RADIUS;
	other.x += 2.0f * CANNON_CROSS_RADIUS;
	LH3DLine::AddLine(point, other, &LH3DColor(LH3D_COLOR_CHANNEL_MAX, 0, 0, LH3D_COLOR_OPAQUE), NULL);
}

void Cannon::Draw()
{
	float angle = GetBarrelYAngle();
	Game3dObject->SetPosition(Pos, GetXAngle(), GetYAngle() + HALF_PI_F, GetZAngle(), GetScale());
	Barrel->SetPosition(BarrelPos, -BarrelPitch, angle + HALF_PI_F, GetZAngle(), GetScale());
	Game3DObject* object = Barrel;
	LH3DIsland::GetColorAndSpecularWithFog(&object->matrix.GetPos(), &object->color, &object->specular);
	object->AddForDrawing(this);
	MultiMapFixed::Draw();

	float dt = LH3DTech::GetGameTimeInc() * 0.001f;
	for (int i = 0; i < WATER_DROP_COUNT; ++i)
	{
		if (WaterDrop::Getwd()[i].Life > 0.0f)
		{
			WaterDrop::Getwd()[i].Update(dt);
			WaterDrop::Getwd()[i].Draw();
		}
	}

	LHPoint velocity;
	velocity = GetShotVelocity();
	LHPoint start;
	GLandscape::ConvertMapCoordToLandscapePoint(GetBarrelPos(), start);
	float   lastCheck = SCRIPT_LANDING_FIRST_CHECK;
	LHPoint pos;
	pos = start;
	float maxSpeed = PhysOb::MaximumVelocity;
	float maxSpeedSquared = maxSpeed * maxSpeed;
	for (float time = 0.0f; time < SCRIPT_LANDING_MAX_TIME; time += SCRIPT_LANDING_STEP)
	{
		float speedSquared = velocity.GetNormeSq();
		if (speedSquared > maxSpeedSquared)
		{
			velocity *= maxSpeed / sqrt(speedSquared);
		}
		pos += velocity * SCRIPT_LANDING_STEP;
		velocity.y -= (OBJECT_GRAVITY * SCRIPT_LANDING_STEP);
		if (lastCheck + SCRIPT_LANDING_CHECK_INTERVAL < time)
		{
			lastCheck = time;
			if (LH3DIsland::GetAltitude(pos) > pos.y)
			{
				pos.y = LH3DIsland::GetAltitude(pos);
				break;
			}
		}
	}
	if (Target)
	{
		Target->Draw(pos);
	}
}

float Cannon::GetBarrelYAngle()
{
	return GetYAngle() + MaxBarrelAngle * BarrelAngle;
}

MapCoords Cannon::GetBarrelPos()
{
	MapCoords pos;
	Barrel->GetSpecialPos(0, pos);
	return pos;
}

CannonAmmo::CannonAmmo() : LastDrawTime(0) {}

CannonAmmo::CannonAmmo(const MapCoords& coords, const GMobileStaticInfo* info, float y_angle, float scale)
	: MobileStatic(coords, info, NULL, y_angle, scale)
{
	LastDrawTime = 0;
}

CannonAmmo* CannonAmmo::Create(const MapCoords& coords, const GMobileStaticInfo* info, float y_angle, float scale)
{
	CannonAmmo* shot = NEW(317) CannonAmmo(coords, info, y_angle, scale);
	shot->CallVirtualFunctionsForCreation(coords);
	return shot;
}

CannonAmmo::~CannonAmmo() {}

void CannonAmmo::ReactToPhysicsImpact(PhysicsObject* physics_object, bool transferred_damage)
{
	MobileStatic::ReactToPhysicsImpact(physics_object, false);
	if (physics_object && physics_object->WhoHitMe && physics_object->WhoHitMe->object->IsCannonAmmo())
	{
		return;
	}
	for (int i = 0; i < CANNON_AMMO_IMPACT_DROPS; ++i)
	{
		WaterDrop::Create(*(LHPoint*)&Game3dObject->matrix._41, LHPoint(0.0f, 1.0f, 0.0f), CANNON_AMMO_IMPACT_SPREAD,
		                  CANNON_AMMO_IMPACT_SIZE, CANNON_AMMO_IMPACT_LIFE, CANNON_AMMO_IMPACT_FRAME);
	}
	ToBeDeleted(false);
}

void WaterDrop::Create(LHPoint pos, LHPoint velocity, float spread, float size, float life, int type)
{
	int index;
	for (index = 0; index < WATER_DROP_COUNT; ++index)
	{
		if (Getwd()[index].Life <= 0.0f)
		{
			break;
		}
	}
	if (index == WATER_DROP_COUNT)
	{
		float shortest = life;
		float replace = 1.0f;
		for (int i = 0; i < WATER_DROP_COUNT; ++i)
		{
			if (Getwd()[i].Life < shortest)
			{
				shortest = Getwd()[i].Life;
				replace = i;
			}
		}
		index = replace;
	}
	Getwd()[index].Type = type;
	Getwd()[index].Life = life;
	Getwd()[index].Size = size;
	Getwd()[index].Pos = pos;
	Getwd()[index].Velocity =
		velocity + LHPoint(Random(-spread, spread), Random(-spread, spread), Random(-spread, spread));
}

PHYSICS_CONSTANTS_TYPE CannonAmmo::GetPhysicsConstantsType()
{
	return PHYSICS_CONSTANTS_TYPE_MARBLE;
}

void CannonAmmo::DrawOutOfMap(bool selectable)
{
	if (LastDrawTime)
	{
		float dt = (LH3DTech::g_current_time - LastDrawTime) * 0.001f;
		if (dt > 0.0f)
		{
			LHPoint delta = Game3dObject->matrix.GetPos() - LastDrawPos;
			LHPoint velocity = delta * (1.0f / dt);
			WaterDrop::Create(*(LHPoint*)&Game3dObject->matrix._41, velocity, CANNON_AMMO_TRAIL_SPREAD,
			                  CANNON_AMMO_TRAIL_SIZE, CANNON_AMMO_TRAIL_LIFE, CANNON_AMMO_TRAIL_FRAME);
			WaterDrop::Create(*(LHPoint*)&Game3dObject->matrix._41 - delta * 1.0f, velocity, CANNON_AMMO_TRAIL_SPREAD,
			                  CANNON_AMMO_TRAIL_SIZE, CANNON_AMMO_TRAIL_LIFE, CANNON_AMMO_TRAIL_FRAME);
			WaterDrop::Create(*(LHPoint*)&Game3dObject->matrix._41 - delta * 2.0f, velocity, CANNON_AMMO_TRAIL_SPREAD,
			                  CANNON_AMMO_TRAIL_SIZE, CANNON_AMMO_TRAIL_LIFE, CANNON_AMMO_TRAIL_FRAME);
		}
	}
	LastDrawTime = LH3DTech::g_current_time;
	LastDrawPos = Game3dObject->matrix.GetPos();
}

WaterDrop WaterDrop::Drops[WATER_DROP_COUNT];

WaterDrop::~WaterDrop()
{
	if (Sprite)
	{
		Sprite->Release();
	}
	Sprite = NULL;
}

void WaterDrop::Draw()
{
	if (Life < 0.0f)
	{
		return;
	}
	if (!Texture)
	{
		Texture =
			LH3DTexture::Create(WATER_DROP_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
		Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ, Texture);
		Material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;
	}
	if (!Sprite)
	{
		Sprite = LH3DSprite::Create(1, true);
		Sprite->SetMaterial(Material);
		Sprite->FramesPerRow = WATER_DROP_COLUMNS;
		Sprite->SetOffset(0);
	}
	Sprite->pos = Pos;
	Sprite->SetSize(CLAMPED(Life, 0.0f, 1.0f) * Size);
	LH3DColorWord color;
	LH3DColorWord specular;
	LH3DIsland::GetColorAndSpecular(&Pos, &color, &specular);
	int alpha = (int)(Life * WATER_DROP_ALPHA_RATE);
	alpha = CLAMPED(alpha, 0, LH3D_COLOR_CHANNEL_MAX);
	Sprite->SetOffset(Type);
	Sprite->colour = LH3DColor((color & LH3D_COLOR_RGB_MASK) + (alpha << 24));
	Sprite->AddDrawing();
}

void WaterDrop::Update(float time)
{
	if (Life > 0.0f)
	{
		Velocity.y -= WATER_DROP_GRAVITY * time;
		Pos += Velocity * time;
		float height = LH3DIsland::GetAltitude(Pos);
		if (height > Pos.y && Velocity.y < 0.0f)
		{
			Velocity.y *= WATER_DROP_BOUNCE;
			Pos.y = height;
		}
		Life -= time;
	}
}

#endif
