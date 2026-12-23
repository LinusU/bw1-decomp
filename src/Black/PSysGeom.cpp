#include "PSysGeom.h"
#include <math.h>
#include <string>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include "GJPrimitive.h"
#ifndef VERSION_BW1WCI
#include "ParticleConstants.h"
#include "GameTimeConstants.h"
#include "HalfLifeConstants.h"
#endif
#include <Lionhead/LH3DLib/development/LH3DBoundingBox.h>
#include <Lionhead/LH3DLib/development/LH3DIsland.h>
#include <Lionhead/LH3DLib/development/LH3DMapCoords.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LHPlane.h>
#include "GJMesh.h"
#include "GJUtils.h"
#include "PSysAtomCore.h"
#include "PSysManager.h"
#include "PSysPCreator.h"
#include "PSysRules.h"
#include "PSysGesture.h"
#include "Player.h"
#include "DisplayGesture.h" /* For DisplayGestures */

float DisplayGestures::Fade = 1.0f;
float DisplayGestures::FadeInSpeed = 2.0f;
float DisplayGestures::FadeOutSpeed = 2.0f;

#define RING_SPIN_PERCENT_SCALE 0.01f
#define RING_SPIN_TWO_PI        6.2831855f

#define SURF_REVOL_TWO_PI            6.2831855f
#define SURF_REVOL_TEXTURE_UNIT      0.00390625f
#define SURF_REVOL_COLOUR_SCALE      255.0f
#define SURF_REVOL_CELL_SIZE         10.0f
#define SURF_REVOL_CELL_SCALE        -0.1f
#define SURF_REVOL_FUNNEL_SCALE      3.0f
#define SURF_REVOL_SPOUT_WIDTH_SCALE 1.5f

void TestDisk::Eval(float value, float* x, float* y) const
{
	*x = value;
	*y = 0.0f;
}

void CreateSurfaceRevolution(GJMesh* mesh, long num_u, long num_v, const FuncT& profile, bool fade_alphas,
                             float fade_in, float fade_out, bool change_spec_colour, const LH3DColor& colour)
{
	float v_step = 1.0f / ((float)num_v - 1.0f);
	float u_step = 1.0f / ((float)num_u - 1.0f);

	mesh->SubMeshes.SetSize(1);
	GJSubMesh* sub_mesh = &mesh->SubMeshes[0];
	sub_mesh->Primitives.SetSize(1);
	GJPrimitive* primitive = &sub_mesh->Primitives[0];

	long vertex_count = num_u * num_v;
	primitive->Positions.SetSize(vertex_count);
	primitive->UVs.SetSize(vertex_count);
	primitive->Colours.SetSize(vertex_count);
	primitive->Speculars.SetSize(vertex_count);

	long row;
	long column;
	long index = 0;
	for (row = 0; row < num_v; row++)
	{
		float   v = (float)row * v_step;
		LHPoint profile_point;
		profile_point.z = 0.0f;
		profile.Eval(v, &profile_point.x, &profile_point.y);

		uint32_t row_colour = LH3D_COLOR_WHITE;
		uint32_t row_specular = 0;
		if (fade_alphas)
		{
			float brightness = 1.0f;
			float alpha = 1.0f;
			if (v < fade_in)
			{
				alpha = 1.0f;
				if (v < 0.0f)
				{
					brightness = 0.0f;
				}
				else
				{
					brightness = v / fade_in;
				}
			}
			else
			{
				float fade_start = 1.0f - fade_out;
				if (v > fade_start)
				{
					if (v < fade_start)
					{
						alpha = 1.0f;
					}
					else if (v <= 1.0f)
					{
						alpha = 1.0f - (v - fade_start) / (1.0f - fade_start);
					}
					else
					{
						alpha = 0.0f;
					}
					brightness = 1.0f;
				}
			}
			uint8_t grey = (uint8_t)(long)(brightness * SURF_REVOL_COLOUR_SCALE);
			uint8_t alpha_byte = (uint8_t)(long)(alpha * SURF_REVOL_COLOUR_SCALE);
			row_colour = LH3DColor(grey, grey, grey, alpha_byte).GetColor();
			uint8_t darkness = (uint8_t)(long)((1.0f - brightness) * SURF_REVOL_COLOUR_SCALE);
			if (change_spec_colour)
			{
				uint32_t base = *(const uint32_t*)&colour;
				row_specular = (((base & 0xff0000) * darkness & 0xff0000ff) | ((base & 0xff00) * darkness & 0xff0000) |
				                ((base & 0xff) * darkness & 0xff00)) >>
				                   8 |
				               (base & 0xff000000);
			}
		}

		for (column = 0; column < num_u; column++)
		{
			float    u = (float)column * u_step;
			LHMatrix matrix;
			matrix.SetRotationY(u * SURF_REVOL_TWO_PI);
			LHPoint position;
			LHMATRIX_TRANSFORM_POINT(position, profile_point, matrix);
			primitive->Positions[index] = position;
			primitive->UVs[index].U = u;
			primitive->UVs[index].V = v;
			primitive->Colours[index] = LH3DColor(row_colour);
			primitive->Speculars[index] = LH3DColor(row_specular);
			index++;
		}
	}

	long rows = num_v - 1;
	primitive->Triangles.SetSize((num_u + num_u - 2) * rows);
	long triangle = 0;
	for (row = 0; row < rows; row++)
	{
		for (column = 0; column < num_u - 1; column++)
		{
			long corner = row * num_u + column;
			primitive->Triangles[triangle].A = corner + num_u;
			primitive->Triangles[triangle].B = corner;
			primitive->Triangles[triangle].C = corner + num_u + 1;
			triangle++;
			primitive->Triangles[triangle].A = corner + num_u + 1;
			primitive->Triangles[triangle].B = corner;
			primitive->Triangles[triangle].C = corner + 1;
			triangle++;
		}
	}
}

void ScaleUVs(GJVector<UVCoord>* uvs, float scale_u, float scale_v)
{
	for (long i = 0; i < uvs->Size; i++)
	{
		uvs->Data[i].U = scale_u * uvs->Data[i].U;
		uvs->Data[i].V = scale_v * uvs->Data[i].V;
	}
}

void ZR_SurfRevol::OffsetUVs(const GJVector<UVCoord>& base_uvs, long num_u, long num_v, GJVector<UVCoord>* uvs,
                             float phase) const
{
	long row;
	long column;
	long index = 0;
	for (row = 0; row < num_v; row++)
	{
		float remaining = 1.0f - (float)row / ((float)num_v - 1.0f);
		float shift = remaining * remaining;
		for (column = 0; column < num_u; column++)
		{
			uvs->Data[index].U = shift * MaxUVChange * phase + base_uvs.Data[index].U;
			index++;
		}
	}
}

void ZR_SurfRevol::OffsetVertices(const GJVector<LHPoint>& base, long num_u, long num_v, GJVector<LHPoint>* positions,
                                  float phase) const
{
	long row;
	long column;
	long index = 0;
	for (row = 0; row < num_v; row++)
	{
		float angle = (float)row / ((float)num_v - 1.0f) * MaxVertexChange * phase;
		float cosine = (float)cos(angle);
		float sine = (float)sin(angle);
		for (column = 0; column < num_u; column++)
		{
			LHPoint& position = positions->Data[index];
			position = base.Data[index];
			float x = position.x;
			float z = position.z;
			position.x = cosine * x - sine * z;
			position.z = sine * x + cosine * z;
			index++;
		}
	}
}

ZR_SurfRevol::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	Material = NULL;
	Particle = NULL;
	NumV = 0;
	NumU = 0;
	field_0x5c = 0;
	FirstUpdate = true;
}

ZR_SurfRevol::CollectionData::~CollectionData()
{
	if (Material != NULL)
	{
		Material->Release();
	}
}

ZR_SurfRevol::ZR_SurfRevol(PersistentOwner* owner) : AtomCreateRule(owner)
{
	UseAdditiveAlpha = false;
	MaterialUpdateZBuffer = false;
	MaterialSetDoubleSided = true;
	field_0x3f = 1;
	MaterialUseTextureAlpha = true;
	ColorB = 255;
	ColorG = 255;
	ColorR = 255;
	ColorA = 255;
	TextureHeight = 256;
	TextureWidth = 256;
	SpeedU = 0.1f;
	SpeedV = 0.1f;
	UseLighting = true;
	NumU = 10;
	NumV = 10;
	UseSphere = true;
	ChangeSpecColor = true;
	FunctionIndex = 0;
	SpecColorB = 0;
	SpecColorG = 0;
	SpecColorR = 0;
	FadeAlphas = false;
	ClampToLandscape = false;
	DoRaiseAboveLandscape = false;
	HeightAboveLandscape = 0.0f;
	RaiseAboveLandscapeRadius = 0.0f;
	MaxUVChange = 1.0f;
	MaxVertexChange = 1.0f;
	field_0x68 = 1.0f;
	AlphaFadeIn = 0.4f;
	AlphaFadeOut = 0.4f;
	field_0x80 = 10.0f;
	Scale = 1.0f;
}

ZR_SurfRevol::~ZR_SurfRevol() {}

bool ZR_SurfRevol::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	if (data->FirstUpdate)
	{
		data->NumU = NumU;
		data->NumV = NumV;
		data->Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_NZ,
		                                            GJUtils::CreateSharedTexture(TextureFileName.c_str()));
		GJUtils::SetMaterialProperties(data->Material, *(const MaterialProperties*)&UseAdditiveAlpha);

		AtomCore*                       atom = AtomCore::Create();
		RenderParticleGJMeshRotatingUV* particle = NEW(776) RenderParticleGJMeshRotatingUV;
		particle->FollowLandscape = ClampToLandscape;
		data->Particle = particle;
		atom->Particle = particle;
		collection->InitNewAtom(atom, NextGroups);

		atom->BaseScale = atom->BaseScale * Scale;
		atom->Colour = LH3DColor((uint8_t)ColorR, (uint8_t)ColorG, (uint8_t)ColorB, (uint8_t)ColorA);
		atom->Specular = (((SpecColorR << 8) | SpecColorG) << 8) | SpecColorB;

		FuncT* profile;
		switch (FunctionIndex)
		{
		case 0:
			profile = NEW(793) TestDisk;
			break;
		case 1:
			profile = NEW(796) TestFunnel;
			break;
		case 2:
			profile = NEW(799) TestFunnelSpout;
			break;
		case 3:
			profile = NEW(802) TestFunnelParab;
			break;
		default:
			profile = NEW(806) TestDisk;
			break;
		}

		LH3DColor colour(255, 255, 255, 255);
		if (ChangeSpecColor)
		{
			GPlayer* player = collection->Manager->GetPlayer();
			if (player != NULL)
			{
				colour = player->GetPlayer3DColor();
			}
		}
		CreateSurfaceRevolution(&particle->Mesh, data->NumU, data->NumV, *profile, FadeAlphas, AlphaFadeIn,
		                        AlphaFadeOut, ChangeSpecColor, colour);
		if (UseLighting)
		{
			particle->Mesh.ComputeNormalsFromTriangles();
		}

		GJPrimitive* primitive = particle->Mesh.SubMeshes.Data->Primitives.Data;
		primitive->Material = data->Material;
		ScaleUVs(&primitive->UVs, (float)TextureHeight * SURF_REVOL_TEXTURE_UNIT,
		         (float)TextureWidth * SURF_REVOL_TEXTURE_UNIT);
		data->BaseUVs = primitive->UVs;
		data->BasePositions = primitive->Positions;
		particle->WrapU = (float)TextureWidth * SURF_REVOL_TEXTURE_UNIT;
		particle->WrapV = (float)TextureHeight * SURF_REVOL_TEXTURE_UNIT;
		data->field_0x5c = 0;

		if (DoRaiseAboveLandscape)
		{
			if (MaxVertexChange != 0.0f)
			{
				OffsetVertices(data->BasePositions, data->NumU, data->NumV,
				               &particle->Mesh.SubMeshes.Data->Primitives.Data->Positions, 1.0f);
			}
			if (MaxUVChange != 0.0f)
			{
				OffsetUVs(data->BaseUVs, data->NumU, data->NumV, &particle->Mesh.SubMeshes.Data->Primitives.Data->UVs,
				          1.0f);
			}
			LHMatrix matrix;
			atom->CalculateGlobalPos(&matrix);
			SplitTrianglesByLandscapeTriangles(matrix, &particle->Mesh);
		}
	}

	if (!DoRaiseAboveLandscape)
	{
		float phase = (float)sin(fmod(collection->GetAge() * field_0x68, SURF_REVOL_TWO_PI));
		if (MaxVertexChange != 0.0f)
		{
			OffsetVertices(data->BasePositions, data->NumU, data->NumV,
			               &data->Particle->Mesh.SubMeshes.Data->Primitives.Data->Positions, phase);
		}
		if (MaxUVChange != 0.0f)
		{
			OffsetUVs(data->BaseUVs, data->NumU, data->NumV, &data->Particle->Mesh.SubMeshes.Data->Primitives.Data->UVs,
			          phase);
		}
	}

	data->Particle->NextU = PSysManager::TimeStep * SpeedU + data->Particle->NextU;
	data->Particle->NextV = PSysManager::TimeStep * SpeedV + data->Particle->NextV;
	data->FirstUpdate = false;
	return true;
}

void TestFunnel::Eval(float value, float* x, float* y) const
{
	*x = value;
	*y = (float)sqrt(value) - 1.0f;
	*y *= SURF_REVOL_FUNNEL_SCALE;
}

void TestFunnelParab::Eval(float value, float* x, float* y) const
{
	*x = value;
	*y = value * value - 1.0f;
	*y *= SURF_REVOL_FUNNEL_SCALE;
}

void TestFunnelSpout::Eval(float value, float* x, float* y) const
{
	*x = SURF_REVOL_SPOUT_WIDTH_SCALE * value;
	*y = (float)sqrt(2.0f * value) - 1.0f;
	*y *= SURF_REVOL_FUNNEL_SCALE;
}

void SplitTrianglesByLandscapeTriangles(const LHMatrix& matrix, GJMesh* mesh)
{
	mesh->TransformAllPoints(matrix);
	if (mesh->SubMeshes.Size > 0)
	{
		LH3DBoundingBox box;
		mesh->GetBoundingBox(&box);
		GJSubMesh* sub_mesh = mesh->SubMeshes.Data;
		if (sub_mesh->Primitives.Size > 0)
		{
			GJPrimitive* primitive = sub_mesh->Primitives.Data;
			float        min_x = box.centre.x - box.size.x;
			float        min_z = box.centre.z - box.size.z;
			float        max_x = box.size.x + box.centre.x;
			float        max_z = box.centre.z + box.size.z;
			long         first_x = -1 - (long)(min_x * SURF_REVOL_CELL_SCALE);
			long         last_x = 1 - (long)(max_x * SURF_REVOL_CELL_SCALE);
			long         first_z = -1 - (long)(min_z * SURF_REVOL_CELL_SCALE);
			long         last_z = 1 - (long)(max_z * SURF_REVOL_CELL_SCALE);

			long i;
			for (i = first_x; i <= last_x; i++)
			{
				LHPoint normal(1.0f, 0.0f, 0.0f);
				LHPoint point((float)i * SURF_REVOL_CELL_SIZE, 0.0f, 0.0f);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}
			for (i = first_z; i <= last_z; i++)
			{
				LHPoint normal(0.0f, 0.0f, 1.0f);
				LHPoint point(0.0f, 0.0f, (float)i * SURF_REVOL_CELL_SIZE);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}

			long  cells_z = last_z - first_z;
			float diagonal = (float)(1.0f / sqrt(2.0));
			for (i = first_x - cells_z; i <= last_x; i++)
			{
				LHPoint normal(diagonal, 0.0f, diagonal);
				LHPoint point((float)i * SURF_REVOL_CELL_SIZE, 0.0f, (float)last_z * SURF_REVOL_CELL_SIZE);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}
			for (i = first_x; i <= last_x + cells_z; i++)
			{
				LHPoint normal(diagonal, 0.0f, diagonal * -1.0f);
				LHPoint point((float)i * SURF_REVOL_CELL_SIZE, 0.0f, (float)last_z * SURF_REVOL_CELL_SIZE);
				LHPlane plane(normal, -normal.DotProduct(point));
				SplitByPlane(primitive, plane);
			}

			LH3DMapCoords origin(matrix.m[9], matrix.m[11]);
			float         origin_altitude = LH3DIsland::GetAltitude(origin);
			for (i = 0; i < primitive->Positions.Size; i++)
			{
				LHPoint* position = &primitive->Positions.Data[i];
				position->y = (LH3DIsland::GetAltitude(*position) - origin_altitude) + position->y;
			}
		}
	}

	LHMatrix inverse;
	inverse.SetInverse(matrix);
	mesh->TransformAllPoints(inverse);
}

static uint32_t InterpolateColour(uint32_t from, uint32_t to, uint32_t amount)
{
	return (((from & 0xffff0000) + ((((to & 0xff0000) - (from & 0xff0000)) * amount) >> 8)) & 0xff0000) |
	       (((from & 0xffffff00) + ((((to & 0xff00) - (from & 0xff00)) * amount) >> 8)) & 0xff00) |
	       (((from + ((((to & 0xff) - (from & 0xff)) * amount) >> 8)) & 0xff)) |
	       (((((to >> 24) - (from >> 24)) * amount << 16) + (from & 0xff000000)) & 0xff000000);
}

void SplitByPlane(GJPrimitive* primitive, LHPlane& plane)
{
	bool has_normals = primitive->Normals.Size == primitive->Positions.Size;
	bool has_colours = primitive->Colours.Size == primitive->Positions.Size;
	bool has_speculars = primitive->Speculars.Size == primitive->Positions.Size;

	static GJVector<float> distances;
	distances.SetSize(primitive->Positions.Size);
	long i;
	for (i = 0; i < primitive->Positions.Size; i++)
	{
		const LHPoint& position = primitive->Positions.Data[i];
		distances.Data[i] =
			position.y * plane.Normal.y + position.z * plane.Normal.z + position.x * plane.Normal.x + plane.Distance;
	}

	long triangle_count = primitive->Triangles.Size;
	for (long t = 0; t < triangle_count; t++)
	{
		SLONGTriangle* triangle = &primitive->Triangles.Data[t];
		long           corner[3];
		corner[0] = triangle->A;
		corner[1] = triangle->B;
		corner[2] = triangle->C;

		bool in_front_0 = distances.Data[corner[0]] > 0.0f;
		bool in_front_1 = distances.Data[corner[1]] > 0.0f;
		if (in_front_0 == in_front_1)
		{
			bool in_front_1_again = distances.Data[corner[1]] > 0.0f;
			bool in_front_2 = distances.Data[corner[2]] > 0.0f;
			if (in_front_1_again == in_front_2)
			{
				continue;
			}
		}

		long sign[3];
		for (i = 0; i < 3; i++)
		{
			sign[i] = distances.Data[corner[i]] > 0.0f ? 1 : -1;
		}
		long product = 1;
		for (i = 0; i < 3; i++)
		{
			product *= sign[i];
		}
		long alone = 0;
		for (i = 0; i < 3; i++)
		{
			if (sign[i] == product)
			{
				alone = i;
				break;
			}
		}

		LHPoint  new_positions[2];
		UVCoord  new_uvs[2];
		LHPoint  new_normals[2];
		uint32_t new_colours[2];
		uint32_t new_speculars[2];
		new_colours[0] = new_colours[1] = 0;
		new_speculars[0] = new_speculars[1] = 0;
		for (long j = 0; j < 2; j++)
		{
			long  from = corner[alone];
			long  to = corner[(alone + 1 + j) % 3];
			float from_distance = distances.Data[from];
			float fraction = -from_distance / (distances.Data[to] - from_distance);

			const LHPoint& from_position = primitive->Positions.Data[from];
			const LHPoint& to_position = primitive->Positions.Data[to];
			LHPoint        offset = to_position - from_position;
			new_positions[j] = from_position + LHPoint(offset.x * fraction, offset.y * fraction, offset.z * fraction);

			const UVCoord& from_uv = primitive->UVs.Data[from];
			const UVCoord& to_uv = primitive->UVs.Data[to];
			new_uvs[j].U = from_uv.U + (to_uv.U - from_uv.U) * fraction;
			new_uvs[j].V = from_uv.V + (to_uv.V - from_uv.V) * fraction;

			if (has_normals)
			{
				const LHPoint& from_normal = primitive->Normals.Data[from];
				const LHPoint& to_normal = primitive->Normals.Data[to];
				LHPoint        normal_offset(to_normal.x - from_normal.x, to_normal.y - from_normal.y,
				                             to_normal.z - from_normal.z);
				new_normals[j] = from_normal + normal_offset * fraction;
			}
			if (has_colours)
			{
				uint8_t amount = (uint8_t)(long)(fraction * SURF_REVOL_COLOUR_SCALE);
				new_colours[j] = InterpolateColour(primitive->Colours.Data[from].GetColor(),
				                                   primitive->Colours.Data[to].GetColor(), amount);
			}
			if (has_speculars)
			{
				uint8_t amount = (uint8_t)(long)(fraction * SURF_REVOL_COLOUR_SCALE);
				new_speculars[j] = InterpolateColour(primitive->Speculars.Data[from].GetColor(),
				                                     primitive->Speculars.Data[to].GetColor(), amount);
			}
		}

		long first_new = primitive->Positions.Size;
		long second_new = first_new + 1;
		long second = corner[(alone + 1) % 3];
		long third = corner[(alone + 2) % 3];
		triangle->A = corner[alone];
		triangle->B = first_new;
		triangle->C = second_new;
		SLONGTriangle quad_first;
		quad_first.A = second;
		quad_first.B = third;
		quad_first.C = second_new;
		primitive->Triangles.PushBack(quad_first);
		SLONGTriangle quad_second;
		quad_second.A = second;
		quad_second.B = second_new;
		quad_second.C = first_new;
		primitive->Triangles.PushBack(quad_second);

		primitive->Positions.PushBack(new_positions[0]);
		primitive->Positions.PushBack(new_positions[1]);
		primitive->UVs.PushBack(new_uvs[0]);
		primitive->UVs.PushBack(new_uvs[1]);
		if (has_normals)
		{
			primitive->Normals.PushBack(new_normals[0]);
			primitive->Normals.PushBack(new_normals[1]);
		}
		if (has_colours)
		{
			primitive->Colours.PushBack(LH3DColor(new_colours[0]));
			primitive->Colours.PushBack(LH3DColor(new_colours[1]));
		}
		if (has_speculars)
		{
			primitive->Speculars.PushBack(LH3DColor(new_speculars[0]));
			primitive->Speculars.PushBack(LH3DColor(new_speculars[1]));
		}
	}
}

bool UR_RingSpin::ModifyAtomCollection(AtomCollection* collection) const
{
	CollectionData* data;
	collection->GetModifierData(this, data);

	long count = collection->Atoms.Count;
	if (data->FirstUpdate)
	{
		float step = 1.0f / (float)count;
		data->FirstUpdate = false;
		long index = 0;
		for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
		{
			LHMatrix matrix;
			matrix.SetIdentity();
			matrix.RotateY((float)index * step * 3.14159265f);
			atom->SetRotationMatrix(matrix);
			index++;
		}
	}

	float indexScale = 1.0f / (float)(count - 1);
	float period = (float)NRevols * AngularVelocity;
	float phase = (float)fmod(collection->GetAge(), period);
	float used = PercentToUse * RING_SPIN_PERCENT_SCALE;
	if (used <= 0.0f)
	{
		used = 0.0f;
	}
	else if (used >= 1.0f)
	{
		used = 1.0f;
	}
	phase /= period;

	long index = 0;
	for (AtomCore* atom = collection->Atoms.First; atom != NULL; atom = atom->Next)
	{
		LHMatrix matrix;
		matrix.SetIdentity();
		float bend = ((float)index * used * indexScale + 1.0f) * 0.5f;
		float eased;
		if (phase < 0.5f)
		{
			float exponent = (float)log(1.0f - bend) * OneOverLogHalf;
			eased = (float)pow(phase * 2.0f, exponent) * 0.5f;
		}
		else
		{
			float exponent = (float)log(1.0f - bend) * OneOverLogHalf;
			eased = 1.0f - (float)pow((1.0f - phase) * 2.0f, exponent) * 0.5f;
		}
		matrix.PostRotateY((float)NRevols * eased * RING_SPIN_TWO_PI);
		atom->SetRotationMatrix(matrix);
		index++;
	}
	return true;
}

UR_RingSpin::CollectionData::CollectionData(const AtomCollectionModifier* modifier)
	: BaseCollectionModifierData(modifier)
{
	FirstUpdate = true;
}
