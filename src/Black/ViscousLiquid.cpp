#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#include <Lionhead/LH3DLib/development/LH3DFragMesh.h>
#include "Fragment.h"

#include <windows.h> /* For min, max */

#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include "GameOSFile.h"
#include "Landscape.h"
#include "Game.h"
#include "Game3DObject.h"
#include "MobileStaticInfo.h"

#if defined(VERSION_BW1WCI)
#undef ORIGINAL_LINE
#define ORIGINAL_LINE(line) ((line) + ((line) < 813 ? 1 : 7))
#endif
#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DSky.h>
#include <Lionhead/LH3DLib/development/PhysOb.h>
#include <Lionhead/LH3DLib/development/SnowCover.h>
#include "Abode.h"
#include "EditorPhysics.h"
#include "LiquidParticle.h"
#include "PhysicsObject.h"
#include "Rand.h"
#include "Reaction.h"

bool FragMesh::GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float))
{
	if (NumPrimitives == 0)
	{
		return false;
	}
	int index = (int)rand_func((float)NumPrimitives);
	index = max(NumPrimitives - 1, index);
	index = min(0, index);
	return Primitives[index]->GetRandomSurfacePos(pos, rand_func);
}

FragMesh::FragMesh(GameOSFile& file, LH3DMesh* mesh)
{
	LastHitter = NULL;
	file.ReadSafe(NumPrimitives);
	file.ReadSafe(NumTriangles);
	file.ReadSafe(Color);
	file.ReadSafe(Specular);
	Primitives = NEW(54) FragPrimitive* [NumPrimitives];
	for (int i = 0; i < NumPrimitives; i++)
	{
		Primitives[i] = NEW(60) FragPrimitive(file, mesh);
	}
}

FragPrimitive::FragPrimitive(GameOSFile& file, LH3DMesh* mesh)
{
	file.ReadSafe(NumTriangles);
	file.ReadSafe(SubMesh);
	file.ReadSafe(Primitive);
	Material = mesh->submeshes[SubMesh]->primitives_[Primitive]->GetMaterial();
	Triangles = NEW(91) FragTriangle[NumTriangles];
	file.ReadArray(Triangles);
}

void FragPrimitive::WriteToFile(GameOSFile& file)
{
	file.WriteSafe(NumTriangles);
	file.WriteSafe(SubMesh);
	file.WriteSafe(Primitive);
	file.WriteArray(Triangles, NumTriangles);
}

bool FragPrimitive::GetRandomSurfacePos(LHPoint* pos, float (*rand_func)(float))
{
	if (NumTriangles == 0)
	{
		return false;
	}
	int index = (int)rand_func((float)NumTriangles);
	index = min(NumTriangles - 1, index);
	index = max(0, index);
	FragTriangle& triangle = Triangles[index];
	LHPoint&      pos0 = triangle.Vertices[0].Pos;
	LHPoint&      pos1 = triangle.Vertices[1].Pos;
	LHPoint&      pos2 = triangle.Vertices[2].Pos;
	float         rand1 = rand_func(1.0f);
	float         rand2 = rand_func(1.0f);
	if (rand1 + rand2 > 1.0f)
	{
		rand1 = 1.0f - rand1;
		rand2 = 1.0f - rand2;
	}
	*pos = pos0 + (pos1 - pos0) * rand1 + (pos2 - pos0) * rand2;
	return true;
}

void FragMesh::WriteToFile(GameOSFile& file)
{
	file.WriteSafe(NumPrimitives);
	file.WriteSafe(NumTriangles);
	file.WriteSafe(Color);
	file.WriteSafe(Specular);
	for (int i = 0; i < NumPrimitives; i++)
	{
		Primitives[i]->WriteToFile(file);
	}
}

char* Fragment::GetDebugText()
{
	return "Fragment:";
}

void Fragment::ProcessTimer()
{
	if (Owner != NULL && !Owner->IsAvailable())
	{
		Owner = NULL;
	}
	if (--TimeToLive == 0)
	{
		ToBeDeleted(false);
	}
}

void Fragment::Draw()
{
	LHMatrix matrix;
	GetWorldMatrix(&matrix);
	if (frag_mesh != NULL)
	{
		frag_mesh->Draw(&matrix, matrix.GetPos());
	}
}

bool32_t Fragment::CreatureMustAvoid(Creature* creature)
{
	if (creature == NULL)
	{
		return false;
	}
	return IsOnFire();
}

bool32_t Fragment::Save(GameOSFile& file)
{
	if (Rock::Save(file))
	{
		file.WriteSafe(TimeToLive);
		file.WriteSafe(MeshId);
		file.WritePtr(Owner);
		frag_mesh->WriteToFile(file);
		return true;
	}
	return false;
}

bool32_t Fragment::Load(GameOSFile& file)
{
	if (Rock::Load(file))
	{
		file.ReadSafe(TimeToLive);
		file.ReadSafe(MeshId);
		file.ReadPtr((GameThing**)&Owner);
		LH3DMesh* mesh = LH3DMesh::GetPackedMesh(MeshId);
		frag_mesh = NEW(813) FragMesh(file, mesh);
		return true;
	}
	return false;
}

Object* Fragment::EndPhysics(PhysicsObject* physics_object, bool insert_back_into_map)
{
	Reaction::RemoveAllReactionsOfTypeInitiatedByObject(this, REACTION_REACT_TO_FLYING_OBJECT);
	Object* result = Fixed::EndPhysics(physics_object, insert_back_into_map);
	if (frag_mesh != NULL)
	{
		Abode* owner = (Abode*)Owner;
		if (Area > FRAGMENT_MERGE_MIN_AREA && owner != NULL && owner->IsAvailable() && owner->DestructionMesh != NULL)
		{
			FragMesh* mesh = owner->DestructionMesh;
			int       count = mesh->NumPrimitives;
			mesh->NumPrimitives = count + 1;
			FragPrimitive** primitives = NEW(754) FragPrimitive * [count + 1];
			FragPrimitive*  primitive = frag_mesh->Primitives[0];
			primitives[count] = primitive;
			LHMatrix& matrix = physics_object->Physics.Matrix;
			for (int i = 0; i < primitive->NumTriangles; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					LHPoint& pos = primitive->Triangles[i].Vertices[j].Pos;
					float    x = pos.x;
					float    y = pos.y;
					float    z = pos.z;
					pos.x = x * matrix._11 + z * matrix._31 + y * matrix._21 + matrix._41;
					pos.y = z * matrix._32 + y * matrix._22 + x * matrix._12 + matrix._42;
					pos.z = x * matrix._13 + z * matrix._33 + y * matrix._23 + matrix._43;
				}
			}
			memcpy(primitives, mesh->Primitives, count * sizeof(FragPrimitive*));
			delete mesh->Primitives;
			mesh->Primitives = primitives;
			frag_mesh->NumPrimitives = 0;
			ToBeDeleted(false);
			return result;
		}
		Owner = NULL;
		frag_mesh->KeepSnowLevel = false;
	}
	return result;
}

uint32_t Fragment::GetSaveType()
{
	return GAME_THING_TYPE_FRAGMENT;
}

SOUND_COLLISION_TYPE Fragment::GetCollideSoundType()
{
	return SOUND_COLLISION_TYPE_BUSH;
}

Fragment::Fragment() : frag_mesh(NULL), TimeToLive(0), Area(0.0f), Owner(NULL) {}

Fragment::Fragment(const MapCoords& coords, FragMesh* frag_mesh, GPlayer* player)
	: Rock(coords, &GMobileStaticInfo::Infos[MOBILE_STATIC_INFO_ROCK], NULL, player, 0.0f, 1.0f)
{
	TimeToLive = frag_mesh->Primitives[0]->NumTriangles * FRAGMENT_TIME_TO_LIVE_PER_TRIANGLE;
	this->frag_mesh = frag_mesh;
	Pos = coords;
	SetScale(1.0f);
	GGame::g_game->GameLists.fragments.Add(this);
}

void Fragment::ToBeDeleted(bool32_t delete_now)
{
	GGame::g_game->GameLists.fragments.Remove(this);
	if (frag_mesh != NULL)
	{
		delete frag_mesh;
	}
	frag_mesh = NULL;
	MobileStatic::ToBeDeleted(delete_now);
}

bool32_t Fragment::CanBePickedUpByCreature(Creature* creature)
{
	return false;
}

bool32_t Fragment::ValidForPlaceInHand(GInterfaceStatus* status)
{
	return false;
}

bool32_t Fragment::CanBeThrownByPlayer()
{
	return false;
}

bool Fragment::InteractsWithPhysicsObjects()
{
	return false;
}

bool32_t Fragment::ShouldFootpathsGoRound()
{
	return false;
}

uint32_t Fragment::InterfaceValidToTap(GInterfaceStatus*)
{
	return 0;
}

IMMERSION_EFFECT_TYPE Fragment::GetInHandImmersionTexture()
{
	return Object::GetInHandImmersionTexture();
}

void Fragment::ResolveLoad()
{
	Object::ResolveLoad();
}

SCRIPT_OBJECT_TYPE Fragment::GetScriptObjectType()
{
	return MobileStatic::GetScriptObjectType();
}

void Fragment::ReactToPhysicsImpact(PhysicsObject*, bool) {}

void Fragment::SetUpPhysOb(PhysOb* phys_ob)
{
	LHPoint        points[FRAGMENT_MAX_POINTS];
	LHPoint        normals[FRAGMENT_MAX_POINTS];
	FragPrimitive* primitive = frag_mesh->Primitives[0];
	LHPoint        origin;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, origin);
	int numPoints = 0;
	Area = 0.0f;
	for (int i = 0; i < primitive->NumTriangles; i++)
	{
		FragTriangle* triangle = &primitive->Triangles[i];
		LHPoint&      v0 = triangle->Vertices[0].Pos;
		LHPoint&      v1 = triangle->Vertices[1].Pos;
		LHPoint&      v2 = triangle->Vertices[2].Pos;
		LHPoint       edge1(v1.x - v0.x, v1.y - v0.y, v1.z - v0.z);
		LHPoint       edge2(v2.x - v0.x, v2.y - v0.y, v2.z - v0.z);
		LHPoint       normal;
		normal.CrossProduct(edge1, edge2);
		Area += normal.Normalize() * 0.5f;
		for (int j = 0; j < 3; j++)
		{
			LHPoint& vertex = triangle->Vertices[j].Pos;
			if (numPoints == 0)
			{
				points[0].Set(vertex);
				normals[0].Set(normal);
				numPoints = 1;
				continue;
			}
			bool found = false;
			for (int k = 0; k < numPoints && !found; k++)
			{
				if (vertex == points[k])
				{
					found = true;
				}
			}
			if (found)
			{
				continue;
			}
			points[numPoints].Set(vertex);
			normals[numPoints].Set(normal);
			numPoints++;
			LHPoint pos(origin.x + vertex.x, origin.y + vertex.y, origin.z + vertex.z);
#if defined(BW1_NATIVE)
			// The original evaluates arguments from right to left.
			float   z = ((long)GAME_RAND(637, 201) - 100) * FRAGMENT_PARTICLE_VELOCITY_SCALE;
			float   y = ((long)GAME_RAND(637, 201) - 100) * FRAGMENT_PARTICLE_VELOCITY_SCALE;
			float   x = ((long)GAME_RAND(637, 201) - 100) * FRAGMENT_PARTICLE_VELOCITY_SCALE;
			LHPoint velocity(x, y, z);
#else
			LHPoint velocity(((long)GAME_RAND(637, 201) - 100) * FRAGMENT_PARTICLE_VELOCITY_SCALE,
			                 ((long)GAME_RAND(637, 201) - 100) * FRAGMENT_PARTICLE_VELOCITY_SCALE,
			                 ((long)GAME_RAND(637, 201) - 100) * FRAGMENT_PARTICLE_VELOCITY_SCALE);
#endif
			uint32_t colour = FRAGMENT_PARTICLE_DEFAULT_COLOR;
			float    size = FRAGMENT_PARTICLE_DEFAULT_SIZE;
			if (LH3DAtmos::scv != NULL)
			{
				int snow = (int)LH3DAtmos::scv->GetDepth(pos);
				if (snow <= 0)
				{
					snow = 0;
				}
				else if (snow >= 255)
				{
					snow = 255;
				}
				uint32_t sky = (LH3DSky::topcol.GetColor() & 0xffffff) | 0x80000000;
				size = ((float)snow * (1.0f / 255.0f) + 1.0f) * 2.0f;
				uint32_t green = (((sky & 0xff00) - 0x6000) * snow >> 8) + 0x6000;
				uint32_t red = (((sky & 0xff0000) - 0x700000) * snow >> 8) + 0x700000;
				uint32_t blue = (((sky & 0xff) - 0x50) * snow >> 8) + 0x50;
				colour = (green & 0xff00) | (red & 0xff0000) | (blue & 0xff) | (sky & 0xff000000);
			}
			AddLiquidParticle(pos, velocity, colour, size, FRAGMENT_PARTICLE_TYPE);
		}
	}
	float mass = Area * FRAGMENT_MASS_PER_AREA;
	if (mass < FRAGMENT_MIN_MASS)
	{
		mass = FRAGMENT_MIN_MASS;
	}
	phys_ob->obj = NULL;
	phys_ob->SetUpConstants(mass, &EditorPhysics::PhysicsConstants[PHYSICS_CONSTANTS_TYPE_FRAGMENT], true);
	phys_ob->NumVertices = numPoints * 2;
	phys_ob->Vertices = NEW(676) IPoint[phys_ob->NumVertices];
	phys_ob->CentreOfMass.SetNull();
	phys_ob->Radius = 0.0f;
	for (int n = 0; n < numPoints; n++)
	{
		IPoint* outer = &phys_ob->Vertices[n * 2];
		IPoint* inner = &phys_ob->Vertices[n * 2 + 1];
		outer->Clear();
		outer->Pos.Set(points[n]);
		phys_ob->Radius = max(phys_ob->Radius, (float)sqrt(outer->Pos.GetNorm()));
		inner->Clear();
		LHPoint depth = normals[n] * FRAGMENT_INNER_VERTEX_DEPTH;
		inner->Pos.Set(points[n].x - depth.x, points[n].y - depth.y, points[n].z - depth.z);
		phys_ob->Radius = max(phys_ob->Radius, (float)sqrt(inner->Pos.GetNorm()));
	}
	float diameter = phys_ob->Radius + phys_ob->Radius;
	if (diameter * FRAGMENT_THIN_RADIUS_SCALE > Area / diameter)
	{
		ToBeDeleted(false);
	}
	phys_ob->NumFaces = 0;
	phys_ob->Faces = NULL;
	phys_ob->SetUpMoi();
	phys_ob->WindResist *= 2.0f;
	GetWorldMatrix(&phys_ob->Matrix);
	phys_ob->OldMatrix = phys_ob->Matrix;
	LHMatrix& matrix = phys_ob->Matrix;
	for (int m = 0; m < phys_ob->NumVertices; m++)
	{
		IPoint* vertex = &phys_ob->Vertices[m];
		vertex->WorldPos.x =
			vertex->Pos.y * matrix._21 + vertex->Pos.x * matrix._11 + vertex->Pos.z * matrix._31 + matrix._41;
		vertex->WorldPos.y =
			matrix._32 * vertex->Pos.z + matrix._22 * vertex->Pos.y + matrix._12 * vertex->Pos.x + matrix._42;
		vertex->WorldPos.z =
			matrix._33 * vertex->Pos.z + matrix._23 * vertex->Pos.y + matrix._13 * vertex->Pos.x + matrix._43;
		vertex->Contact.Set(vertex->WorldPos);
		vertex->LastCompression = 0.0f;
		vertex->Compression = 0.0f;
	}
	phys_ob->CollideBoxes = NULL;
}
