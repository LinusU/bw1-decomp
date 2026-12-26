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

// BW1W120 inlined BW1M119 inlined
static inline void CentreVertices(FragPrimitive* primitive, LHPoint& centre);

static inline void CentreVertices(FragPrimitive* primitive, LHPoint& centre)
{
	centre.Set(0.0f, 0.0f, 0.0f);
	int i;
	for (i = 0; i < primitive->NumTriangles; i++)
	{
		for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++)
		{
			const LHPoint& vertex = primitive->Triangles[i].Vertices[j].Pos;
			centre.x += vertex.x;
			centre.y += vertex.y;
			centre.z += vertex.z;
		}
	}
	float weight = 1.0f / (primitive->NumTriangles * FRAG_TRIANGLE_VERTICES);
	centre.x *= weight;
	centre.y *= weight;
	centre.z *= weight;
	for (i = 0; i < primitive->NumTriangles; i++)
	{
		for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++)
		{
			LHPoint& vertex = primitive->Triangles[i].Vertices[j].Pos;
			vertex.x -= centre.x;
			vertex.y -= centre.y;
			vertex.z -= centre.z;
		}
	}
}

void FragMesh::SplitUnconnectedGroups(bool split, Object* object, LHPoint& offset)
{
	FragTriangle triangles[FRAG_MAX_SORTED_TRIANGLES];
	int          counts[FRAGMENT_MAX_GROUPS];
	bool         attached[FRAGMENT_MAX_GROUPS];
	int          i, j;
	for (i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (j = 0; j < primitive->NumTriangles; j++, triangle++)
		{
			triangle->Group = FRAG_TRIANGLE_NONE;
		}
	}

	long group = 0;
	int  numGroups = 0;
	counts[0] = 0;
	for (i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (j = 0; j < primitive->NumTriangles; j++)
		{
			if (numGroups == FRAGMENT_MAX_GROUPS)
			{
				continue;
			}
			if (triangle->Group == FRAG_TRIANGLE_NONE)
			{
				triangle->Group = group;
				numGroups++;
				counts[group] = 1;
				MarkTrianglesNeighbours(triangle, group, counts);
				group++;
			}
			triangle++;
		}
	}

	if (split)
	{
		for (i = 0; i < numGroups; i++)
		{
			attached[i] = false;
		}
		for (i = 0; i < NumPrimitives; i++)
		{
			FragPrimitive* primitive = Primitives[i];
			FragTriangle*  triangle = primitive->Triangles;
			for (j = 0; j < primitive->NumTriangles; j++, triangle++)
			{
				for (int k = 0; k < FRAG_TRIANGLE_VERTICES; k++)
				{
					const LHPoint& point = triangle->Vertices[k].Pos;
					if (point.y < LH3DIsland::GetAltitude(point) + FRAGMENT_GROUND_TOLERANCE)
					{
						attached[triangle->Group] = true;
					}
				}
			}
		}
	}
	else
	{
		for (i = 0; i < numGroups; i++)
		{
			attached[i] = i == 0;
		}
	}

	for (group = 0; group < numGroups; group++)
	{
		if (attached[group] || counts[group] == 1)
		{
			continue;
		}
		for (i = 0; i < NumPrimitives; i++)
		{
			FragPrimitive* primitive = Primitives[i];
			FragTriangle*  triangle = primitive->Triangles;
			int            count = 0;
			for (j = 0; j < primitive->NumTriangles; j++, triangle++)
			{
				if (triangle->Group == group)
				{
					triangle->StartLevel = triangle->Level + 1;
					triangles[count++] = *triangle;
				}
			}
			if (count == 0)
			{
				continue;
			}

			FragMesh*      mesh = NEW(269) FragMesh;
			FragPrimitive* piece =
				NEW(270) FragPrimitive(triangles, count, primitive->Material, primitive->SubMesh, primitive->Primitive);
			mesh->NumPrimitives = 1;
			mesh->Primitives = NEW(273) FragPrimitive* [1];
			mesh->Primitives[0] = piece;

			LHPoint centre;
			CentreVertices(piece, centre);
			centre += offset;
			piece->FixAttachedEdges();

			MapCoords coords;
			GLandscape::ConvertLandscapePointToMapCoord(centre, coords);
			coords.SetAltitude(centre.y - LH3DIsland::GetAltitude(centre));
			Fragment* fragment = Fragment::Create(coords, mesh, NULL, object);
			mesh->SnowLevel = SnowLevel;
			mesh->KeepSnowLevel = true;

			LHPoint velocity(0.0f, 0.0f, 0.0f);
#if defined(BW1_NATIVE)
			// The original evaluates arguments from right to left.
			float   spinZ = ((int)GAME_RAND(310, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_SPLIT_SPIN;
			float   spinY = ((int)GAME_RAND(310, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_SPLIT_SPIN;
			float   spinX = ((int)GAME_RAND(310, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_SPLIT_SPIN;
			LHPoint spin(spinX, spinY, spinZ);
#else
			LHPoint spin(((int)GAME_RAND(310, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_SPLIT_SPIN,
			             ((int)GAME_RAND(310, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_SPLIT_SPIN,
			             ((int)GAME_RAND(310, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_SPLIT_SPIN);
#endif
			PhysicsObject* physics = fragment->InitialisePhysics(velocity, spin, object, true, NULL).Physics;
			if (physics != NULL)
			{
				physics->SkipVertexChecks = true;
			}
		}
	}

	for (i = 0; i < NumPrimitives; i++)
	{
		FragPrimitive* primitive = Primitives[i];
		FragTriangle*  triangle = primitive->Triangles;
		for (j = 0; j < primitive->NumTriangles;)
		{
			if (!attached[triangle->Group])
			{
				for (int k = j; k < primitive->NumTriangles - 1; k++)
				{
					primitive->Triangles[k] = primitive->Triangles[k + 1];
				}
				primitive->NumTriangles--;
			}
			else
			{
				j++;
				triangle++;
			}
		}
		primitive->FixAttachedEdges();
	}
}

int FragPrimitive::Impact(LHPoint* pos, LHPoint* velocity, float radius, FragPrimitive** pieces, Object* object)
{
	FragTriangle oldTriangles[FRAG_MAX_SORTED_TRIANGLES];
	FragTriangle newTriangles[FRAG_MAX_SORTED_TRIANGLES];
	num_in_old_primitive = num_in_new_primitive = 0;
	FragTriangle* triangle = Triangles;
	for (int i = 0; i < NumTriangles; triangle++, i++)
	{
		triangle->OriginalIndex = i;
		triangle->AddToPrimitive(pos, velocity, radius, 0, oldTriangles, newTriangles);
	}

	int count = 0;
	if (num_in_old_primitive != 0)
	{
		pieces[count++] = NEW(383) FragPrimitive(oldTriangles, num_in_old_primitive, Material, SubMesh, Primitive);
	}
	if (num_in_new_primitive != 0)
	{
		FragMesh*      mesh = NEW(390) FragMesh;
		FragPrimitive* piece = NEW(391) FragPrimitive(newTriangles, num_in_new_primitive, Material, SubMesh, Primitive);
		mesh->NumPrimitives = 1;
		mesh->Primitives = NEW(394) FragPrimitive* [1];
		mesh->Primitives[0] = piece;
		mesh->SnowLevel = 0;
		if (object != NULL)
		{
			Abode* abode = dynamic_cast<Abode*>(object);
			if (abode != NULL && abode->DestructionMesh != NULL)
			{
				mesh->SnowLevel = abode->DestructionMesh->SnowLevel;
			}
		}
		mesh->KeepSnowLevel = true;

		LHPoint centre;
		CentreVertices(piece, centre);
		piece->FixAttachedEdges();
		MapCoords coords;
		GLandscape::ConvertLandscapePointToMapCoord(centre, coords);
		coords.SetAltitude(centre.y - LH3DIsland::GetAltitude(centre));
		Fragment* fragment = Fragment::Create(coords, mesh, NULL, object);

		LHPoint origin = centre;
		CentreVertices(piece, centre);
		centre += origin;
		MapCoords newPos;
		GLandscape::ConvertLandscapePointToMapCoord(centre, newPos);
		newPos.SetAltitude(centre.y - LH3DIsland::GetAltitude(centre));
		fragment->ActualMoveMapObject(newPos);

#if defined(BW1_NATIVE)
		// The original evaluates arguments from right to left.
		float speedZ = ((int)GAME_RAND(468, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SCATTER;
		float speedY = ((int)GAME_RAND(468, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SCATTER;
		float speedX = ((int)GAME_RAND(468, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SCATTER;
		LHPoint speed = LHPoint(speedX, speedY, speedZ) + *velocity;
#else
		LHPoint speed =
			LHPoint(((int)GAME_RAND(468, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SCATTER,
		            ((int)GAME_RAND(468, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SCATTER,
		            ((int)GAME_RAND(468, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SCATTER) +
			*velocity;
#endif
#if defined(BW1_NATIVE)
		// The original evaluates arguments from right to left.
		float   spinZ = ((int)GAME_RAND(470, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SPIN;
		float   spinY = ((int)GAME_RAND(470, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SPIN;
		float   spinX = ((int)GAME_RAND(470, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SPIN;
		LHPoint spin(spinX, spinY, spinZ);
#else
		LHPoint spin(((int)GAME_RAND(470, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SPIN,
		             ((int)GAME_RAND(470, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SPIN,
		             ((int)GAME_RAND(470, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) * FRAGMENT_IMPACT_SPIN);
#endif
		PhysicsObject* physics = fragment->InitialisePhysics(speed, spin, object, true, NULL).Physics;
		if (physics != NULL)
		{
			physics->SkipVertexChecks = true;
		}
	}
	return count;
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

Fragment* Fragment::Create(const MapCoords& coords, FragMesh* frag_mesh, GPlayer* player, Object* object)
{
	Fragment* fragment = NEW(527) Fragment(coords, frag_mesh, player);
	fragment->CallVirtualFunctionsForCreation(coords);
	LHPoint origin;
	GLandscape::ConvertMapCoordToLandscapePoint(coords, origin);
	fragment->Owner = object;
	fragment->MeshId = object->info->GetMesh();
	fragment->frag_mesh->SplitUnconnectedGroups(false, object, origin);
	fragment->Game3dObject->SetShadowOnTexture(false);
	if (object != NULL && object->Game3dObject != NULL && fragment->frag_mesh != NULL)
	{
		fragment->frag_mesh->SnowLevel = object->Game3dObject->SnowLevel;
	}
	return fragment;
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
		if (Area > FRAGMENT_MERGE_MIN_AREA && Owner != NULL && Owner->IsAvailable() &&
		    ((Abode*)Owner)->DestructionMesh != NULL)
		{
			FragMesh*       mesh = ((Abode*)Owner)->DestructionMesh;
			int             count = mesh->NumPrimitives++;
			FragPrimitive** primitives = NEW(754) FragPrimitive * [mesh->NumPrimitives];
			primitives[count] = frag_mesh->Primitives[0];
			FragTriangle* triangle = primitives[count]->Triangles;
			for (int i = 0; i < primitives[count]->NumTriangles; triangle++, i++)
			{
				for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++)
				{
					physics_object->Physics.Matrix.TransformPoint(triangle->Vertices[j].Pos);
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
		if (frag_mesh != NULL)
		{
			frag_mesh->KeepSnowLevel = false;
		}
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
	int            numPoints = 0;
	LHPoint        origin;
	GLandscape::ConvertMapCoordToLandscapePoint(Pos, origin);
	FragTriangle* triangle = primitive->Triangles;
	Area = 0.0f;
	for (int i = 0; i < primitive->NumTriangles; triangle++, i++)
	{
		LHPoint edge1 = triangle->Vertices[1].Pos - triangle->Vertices[0].Pos;
		LHPoint edge2 = triangle->Vertices[2].Pos - triangle->Vertices[0].Pos;
		LHPoint normal = edge1 ^ edge2;
		Area += normal.Normalize() * 0.5f;
		for (int j = 0; j < FRAG_TRIANGLE_VERTICES; j++)
		{
			LHPoint& vertex = triangle->Vertices[j].Pos;
			if (numPoints == 0)
			{
				points[0] = vertex;
				normals[0] = normal;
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
			points[numPoints] = vertex;
			normals[numPoints] = normal;
			numPoints++;
			float   size = FRAGMENT_PARTICLE_DEFAULT_SIZE;
			LHPoint pos = origin + points[numPoints - 1];
#if defined(BW1_NATIVE)
			// The original evaluates arguments from right to left.
			float   z = ((int)GAME_RAND(637, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) *
			            FRAGMENT_PARTICLE_VELOCITY_SCALE;
			float   y = ((int)GAME_RAND(637, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) *
			            FRAGMENT_PARTICLE_VELOCITY_SCALE;
			float   x = ((int)GAME_RAND(637, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) *
			            FRAGMENT_PARTICLE_VELOCITY_SCALE;
			LHPoint velocity(x, y, z);
#else
			LHPoint velocity(((int)GAME_RAND(637, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) *
			                     FRAGMENT_PARTICLE_VELOCITY_SCALE,
			                 ((int)GAME_RAND(637, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) *
			                     FRAGMENT_PARTICLE_VELOCITY_SCALE,
			                 ((int)GAME_RAND(637, FRAGMENT_RANDOM_RANGE) - FRAGMENT_RANDOM_CENTRE) *
			                     FRAGMENT_PARTICLE_VELOCITY_SCALE);
#endif
			uint32_t colour = FRAGMENT_PARTICLE_DEFAULT_COLOR;
			if (LH3DAtmos::scv != NULL)
			{
				int snow = (int)LH3DAtmos::scv->GetDepth(pos);
				snow = CLAMPED(snow, 0, LH3D_COLOR_CHANNEL_MAX);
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
	phys_ob->CentreOfMass.Set(0.0f, 0.0f, 0.0f);
	phys_ob->Radius = 0.0f;
	IPoint* vertex = phys_ob->Vertices;
	for (int n = 0; n < numPoints; n++)
	{
		vertex->Clear();
		vertex->Pos = points[n];
		phys_ob->Radius = max(phys_ob->Radius, vertex->Pos.GetNorme());
		vertex++;
		vertex->Clear();
		vertex->Pos = points[n] - normals[n] * FRAGMENT_INNER_VERTEX_DEPTH;
		phys_ob->Radius = max(phys_ob->Radius, vertex->Pos.GetNorme());
		vertex++;
	}
	float diameter = phys_ob->Radius * 2.0f;
	if (Area / diameter < diameter * FRAGMENT_THIN_RADIUS_SCALE)
	{
		ToBeDeleted(false);
	}
	phys_ob->NumFaces = 0;
	phys_ob->Faces = NULL;
	phys_ob->SetUpMoi();
	phys_ob->WindResist *= 2.0f;
	GetWorldMatrix(&phys_ob->Matrix);
	phys_ob->OldMatrix = phys_ob->Matrix;
	vertex = phys_ob->Vertices;
	for (int m = 0; m < phys_ob->NumVertices; vertex++, m++)
	{
		phys_ob->Matrix.TransformPoint(vertex->WorldPos, vertex->Pos);
		vertex->Contact = vertex->WorldPos;
		vertex->LastCompression = 0.0f;
		vertex->Compression = 0.0f;
	}
	phys_ob->CollideBoxes = NULL;
}
