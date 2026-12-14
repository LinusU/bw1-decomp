// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/SpellIconInfo.h>

// BW1W120 00d9d3e8
GSpellIconInfo GSpellIconInfo::Infos[SPELL_ICON_INFO_LAST];

#include <Black/Game.h>
#include <Black/Game3DObject.h>
#include <Black/GameOSFile.h>
#include <Black/GJUtils.h>
#include <Black/Landscape.h>
#include <Black/MagicFlockFlyingInfo.h>
#include <Black/MagicInfo.h>
#include <Black/Player.h>
#include <Black/SpellIcon.h>
#include <Black/SpellSeed.h>
#include <Black/SpellSeedGraphic.h>
#include <Black/SpellSeedInfo.h>

#include <Black/PSysInterface.h>
#include <Black/PSysProcessInfo.h>

#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h> /* For struct MaterialProperties */
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DMeshVertices.h> /* For LH3DMesh::GetVerticesCount */
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

#define SPELL_SEED_GRAPHIC_MESH_UPDATE_INTERVAL 30
#define SPELL_SEED_GRAPHIC_DEFAULT_BAND_ALPHA   60
#define SPELL_SEED_GRAPHIC_PSYS_LIFT            1.0f
#define SPELL_SEED_GRAPHIC_BAND_MESH            ".\\data\\spells\\meshes\\Power_Up_Band.L3d"

// BW1W120 00d9d3d0
SpellSeedGraphic* SpellSeedGraphic::First;
// BW1W120 00d9d3d4
uint32_t SpellSeedGraphic::Count;

// BW1W120 00726f10 BW1M119 inlined
static void SetGraphicToZero(SpellSeedGraphic* graphic)
{
	graphic->next = NULL;
	graphic->Game3dObject = NULL;
	graphic->PUBand = NULL;
	graphic->UVFrame = 0.0f;
	graphic->PulsePhase = 0.0f;
	graphic->YAngle = 0.0f;
	graphic->BandSpinAngle = 0.0f;
	graphic->BandAngle = 0.0f;
	graphic->SeedType = SPELL_SEED_TYPE_NONE;
	graphic->Player = NULL;
	graphic->PSys = NULL;
	graphic->Size = 1.0f;
	graphic->BandScale = 1.0f;
	graphic->InterpolateParticles = true;
	graphic->power_up_type = POWER_UP_TYPE_NONE;
	graphic->BandPos = LHPoint(0.0f, 0.0f, 0.0f);
	graphic->BandAlpha = SPELL_SEED_GRAPHIC_DEFAULT_BAND_ALPHA;
}

// BW1W120 00726dc0 BW1M119 0152af50
SpellSeedGraphic::SpellSeedGraphic()
{
	SetGraphicToZero(this);
	next = First;
	First = this;
	Count++;
}

// BW1W120 00726e70 BW1M119 inlined
SpellSeedGraphic::SpellSeedGraphic(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                   POWER_UP_TYPE effect)
{
	SetGraphicToZero(this);
	SeedType = type;
	power_up_type = effect;
	next = First;
	First = this;
	Count++;
	Player = player;
	Size = size;
	PSys = NULL;
	Pos = coords;
}

// BW1W120 00725ea0 BW1M119 0110bb30
void* SpellSeedGraphic::operator new(size_t size, const char* file_name, uint32_t line)
{
	return ::operator new(size);
}

// BW1W120 005f8870 BW1M119 0110bac0
void SpellSeedGraphic::operator delete(void* ptr, size_t size)
{
	::operator delete(ptr);
}

// BW1W120 00726e50 BW1M119 01528be0
SpellSeedGraphic::~SpellSeedGraphic() {}

// BW1W120 00726f60 BW1M119 0152ac10
SpellSeedGraphic* SpellSeedGraphic::Create(const MapCoords& coords, SPELL_SEED_TYPE type, GPlayer* player, float size,
                                           POWER_UP_TYPE effect)
{
	SpellSeedGraphic* graphic = NEW(623) SpellSeedGraphic(coords, type, player, size, effect);
	if (graphic != NULL)
	{
		graphic->CreateGraphic();
	}
	return graphic;
}

// BW1W120 00726fe0 BW1M119 0152a830
void SpellSeedGraphic::ToBeDeleted(bool32_t delete_now)
{
	if (First == this)
	{
		First = next;
		Count--;
		next = NULL;
	}
	else
	{
		for (SpellSeedGraphic* graphic = First; graphic != NULL; graphic = graphic->next)
		{
			if (graphic->next == this)
			{
				graphic->next = next;
				Count--;
				next = NULL;
				break;
			}
		}
	}
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	if (PUBand != NULL)
	{
		PUBand->Release();
		PUBand = NULL;
	}
	if (PSys != NULL)
	{
		delete PSys;
		PSys = NULL;
	}
	GameThingWithPos::ToBeDeleted(false);
}

// BW1W120 007276a0 BW1M119 01529ba0
GPlayer* SpellSeedGraphic::GetPlayer()
{
	return Player;
}

// BW1W120 007276b0 BW1M119 01529af0
void SpellSeedGraphic::SetPlayer(GPlayer* player)
{
	GameThing::SetPlayer(player);
	Player = player;
	if (PSys != NULL)
	{
		PSys->SetPlayer(player);
	}
}

// BW1W120 00727340 BW1M119 0152a280
float SpellSeedGraphic::GetScale()
{
	return Size;
}

// BW1W120 00727700 BW1M119 015299f0
GSpellSeedInfo* SpellSeedGraphic::GetSpellSeedInfo() const
{
	return GSpellSeedInfo::GetInfo() + SeedType;
}

// BW1W120 007276e0 BW1M119 01529a70
PARTICLE_TYPE SpellSeedGraphic::GetParticleType()
{
	return GetSpellSeedInfo()->ParticleType;
}

// BW1W120 00727690 BW1M119 01529be0
bool32_t SpellSeedGraphic::IsSpellG3DObjectDrawn()
{
	return GetSpellSeedInfo()->DrawsMesh;
}

// BW1W120 00727060 BW1M119 0152a7b0
void SpellSeedGraphic::SetPowerUpType(POWER_UP_TYPE type)
{
	power_up_type = type;
	if (type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

// BW1W120 00727080 BW1M119 0152a6d0
void SpellSeedGraphic::CreatePUBand()
{
	if (PUBand == NULL)
	{
		PUBand = Game3DObject::Create(LH3DObject::STATIC);
		MaterialProperties props = {true, false, true, true, true};
		PUBand->SetMesh(GJUtils::GetSharedMesh(SPELL_SEED_GRAPHIC_BAND_MESH, props), NULL, NULL);
	}
}

// BW1W120 00727680 BW1M119 01529c60
void SpellSeedGraphic::SetAutoUpdate(bool auto_update)
{
	InterpolateParticles = auto_update;
}

// BW1W120 007270e0 BW1M119 0152a530
void SpellSeedGraphic::ConvertFromCentrePos(const MapCoords& centre, MapCoords* coords, LHPoint* point)
{
	BandPos = centre.GetLHPoint();
	*coords = centre;
	GLandscape::ConvertMapCoordToLandscapePoint(centre, *point);
	GSpellSeedInfo* info = GetSpellSeedInfo();
	coords->altitude += info->MapHeightOffset * Size;
	point->y += info->LandscapeHeightOffset * Size;
}

// BW1W120 00727190 BW1M119 0152a2c0
void SpellSeedGraphic::CreateGraphic()
{
	if (!IsAvailable())
	{
		return;
	}
	if (Game3dObject != NULL)
	{
		Game3dObject->Release();
		Game3dObject = NULL;
	}
	LHPoint   point;
	MapCoords centre = Pos;
	ConvertFromCentrePos(centre, &Pos, &point);
	MESH_LIST mesh = GetSpellSeedInfo()->Mesh;
	Game3dObject = Game3DObject::Create(Pos, Object::Get3DType(mesh), mesh, 0.0f, 1.0f);
	if (Game3dObject != NULL)
	{
		SpellSeed::ReplaceMeshGivenSeedType(SeedType, Game3dObject, GetPlayer());
		Game3dObject->SetDynamicLighting(true);
		Game3dObject->SetCastDynamicShadow(true);
		LHPoint position;
		GLandscape::ConvertMapCoordToLandscapePoint(Pos, position);
		if (Size != 1.0f)
		{
			Game3dObject->matrix.SetScale(Size);
			Game3dObject->matrix.PostTranslation(position);
		}
		else
		{
			Game3dObject->matrix.Translation(position);
		}
		Game3dObject->scale = Size;
		Game3dObject->y_angle = 0.0f;
	}
	PARTICLE_TYPE particleType = GetParticleType();
	if (particleType != PARTICLE_TYPE_NONE)
	{
		PSys = PSysInterface::Create(NULL, particleType, point, LHPoint(0.0f, 0.0f, 0.0f), Size,
		                             PSysInterface::NET_GAME_TYPE_LOCAL);
		if (PSys != NULL)
		{
			PSys->AddTarget(this);
			PSys->SetPlayer(GetPlayer());
		}
	}
	if (power_up_type != POWER_UP_TYPE_NONE)
	{
		CreatePUBand();
	}
}

// BW1W120 00727e30 BW1M119 01528d50
void SpellSeedGraphic::ResolveLoad()
{
	CreateGraphic();
}

// BW1W120 007274d0 BW1M119 01529e80
void SpellSeedGraphic::Update(const LHPoint& point, float scale, long time)
{
	if (PSys != NULL)
	{
		PSys->SetOrigin(point);
		PSys->SetMagnitude(scale);
		PSysProcessInfo info;
		PSys->Process(info, time);
	}
}

// BW1W120 00727590 BW1M119 01529d70
void SpellSeedGraphic::UpdateOnly(long time)
{
	if (PSys != NULL)
	{
		PSysProcessInfo info;
		PSys->Process(info, time);
	}
}

// BW1W120 00727630 BW1M119 01529cb0
void SpellSeedGraphic::DrawUpdateAtPos(const LHMatrix& matrix, float scale)
{
	Size = scale;
	LHPoint point;
	ConvertFromCentrePos(MapCoords(matrix.GetPos()), &Pos, &point);
	Update(point, scale, LH3DTech::g_game_time_inc);
}

// BW1W120 00727720 BW1M119 01529850
void SpellSeedGraphic::MoveMapObject(const MapCoords& coords)
{
	Pos = coords;
	if (PSys != NULL)
	{
		MapCoords lifted = coords;
		lifted.altitude += SPELL_SEED_GRAPHIC_PSYS_LIFT;
		LHPoint point;
		GLandscape::ConvertMapCoordToLandscapePoint(lifted, point);
		PSys->SetOriginAndMoveAllAtoms(point);
	}
}

// BW1W120 007277b0 BW1M119 01529770
int SpellSeedGraphic::ForDrawFXGetNumVertices()
{
	if (Game3dObject != NULL)
	{
		return Game3dObject->GetMesh()->GetVerticesCount();
	}
	return 0;
}

// BW1W120 00727800 BW1M119 01529580
bool SpellSeedGraphic::ForDrawFXGetVertexPos(int index, LHPoint* pos)
{
	if (Game3dObject != NULL)
	{
		LH3DMesh* mesh = Game3dObject->GetMesh();
		if (mesh != NULL)
		{
			if (index > mesh->GetVerticesCount())
			{
				return false;
			}
			LH3DSubMesh** submesh = mesh->GetListPtrSubmesh();
			LH3DSubMesh** submeshEnd = submesh + mesh->GetSubmeshCount();
			for (; submesh < submeshEnd; submesh++)
			{
				LH3DPrimitive** primitive = (*submesh)->GetListPtrPrimitive();
				LH3DPrimitive** primitiveEnd = primitive + (*submesh)->GetPrimitiveCount();
				for (; primitive < primitiveEnd; primitive++)
				{
					int count = (*primitive)->GetVerticesCount();
					if (index < count)
					{
						LH3DVertex* vertex = (*primitive)->GetListVertex() + index;
						pos->Set(vertex->position);
						Game3dObject->matrix.TransformPoint(*pos);
						return true;
					}
					index -= count;
				}
			}
		}
	}
	return false;
}

// BW1W120 00727ac0 BW1M119 01529070
bool32_t SpellSeedGraphic::Load(GameOSFile& file)
{
	if (!GameThingWithPos::Load(file))
	{
		return false;
	}
	file.ReadIt(BandAlpha);
	file.ReadIt(BandScale);
	file.ReadIt(BandPos);
	file.ReadIt(InterpolateParticles);
	file.ReadIt(SeedType);
	file.ReadPtr((GameThing**)&Player);
	file.ReadIt(Size);
	file.ReadIt(power_up_type);
	return true;
}

// BW1W120 00727c70 BW1M119 01528db0
bool32_t SpellSeedGraphic::Save(GameOSFile& file)
{
	if (!GameThingWithPos::Save(file))
	{
		return false;
	}
	file.WriteIt(BandAlpha);
	file.WriteIt(BandScale);
	file.WriteIt(BandPos);
	file.WriteIt(InterpolateParticles);
	file.WriteIt(SeedType);
	file.WritePtr(Player);
	file.WriteIt(Size);
	file.WriteIt(power_up_type);
	return true;
}

// BW1W120 007273a0 BW1M119 inlined
static void ProcessParticles(SpellSeedGraphic* graphic)
{
	if (graphic->InterpolateParticles && graphic->PSys != NULL)
	{
		PSysProcessInfo info;
		graphic->PSys->Process(info);
	}
}

// BW1W120 00727440 BW1M119 01529fd0
void SpellSeedGraphic::ChangeMeshIfNeeded()
{
	if (Game3dObject != NULL && SeedType == SPELL_SEED_TYPE_FLOCK_FLYING)
	{
		SpellSeed::ReplaceMeshGivenSeedType(SeedType, Game3dObject, GetPlayer());
	}
}

// BW1W120 00727350 BW1M119 01084060
void SpellSeedGraphic::ProcessSpellSeedGraphics()
{
	for (SpellSeedGraphic* graphic = First; graphic != NULL; graphic = graphic->next)
	{
		ProcessParticles(graphic);
	}
	if (GGame::g_game->data.GameTurn % SPELL_SEED_GRAPHIC_MESH_UPDATE_INTERVAL == 0)
	{
		for (SpellSeedGraphic* graphic = First; graphic != NULL; graphic = graphic->next)
		{
			graphic->ChangeMeshIfNeeded();
		}
	}
}

// BW1W120 00726d30 BW1M119 0152b050
void SpellIcon::DrawSpellSeedGraphic(uint8_t alpha)
{
	if (graphic.Get() != NULL && IsDrawSeedGraphic())
	{
		graphic.Get()->UpdateOnly(LH3DTech::g_game_time_inc);
		graphic.Get()->DrawSpellGraphic(this, false, true, alpha);
	}
}

// BW1W120 00725fe0 BW1M119 010179f0
void SpellIcon::UpdateChargingData() {}

// BW1W120 00727a00 BW1M119 01529310
bool32_t SpellIcon::Load(GameOSFile& file)
{
	if (!MultiMapFixed::Load(file))
	{
		return false;
	}
	file.ReadInfo((const GBaseInfo**)&seed_info);
	file.ReadIt(SpellCoords);
	file.ReadIt(SpecularColor);
	return true;
}

// BW1W120 00727940 BW1M119 01529440
bool32_t SpellIcon::Save(GameOSFile& file)
{
	if (!MultiMapFixed::Save(file))
	{
		return false;
	}
	file.WriteInfo((const GBaseInfo*)seed_info.Get());
	file.WriteIt(SpellCoords);
	file.WriteIt(SpecularColor);
	return true;
}

// BW1W120 007260a0 BW1M119 0152cbe0
void SpellIcon::ToBeDeleted(int delete_now)
{
	if (IsObjectInMap())
	{
		RemoveMapObject();
	}
	if (graphic.Get() != NULL)
	{
		graphic.Get()->ToBeDeleted(0);
		graphic.Clear();
	}
	MultiMapFixed::ToBeDeleted(delete_now);
}
