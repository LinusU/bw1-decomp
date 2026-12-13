// Native, non-matching implementations of the citadel glow code that upstream has not decompiled yet.
#include <Lionhead/LH3DLib/development/Glow.h>

#include <Lionhead/LH3DLib/development/LH3DAtmos.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DPrimitive.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSubMesh.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DVertex.h>
#include <Lionhead/LH3DLib/development/LH3DOrientSprite.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#define GLOW_SPRITE_FLAGS_CLEARED 0x29
#define GLOW_SPRITE_FLAGS_SET     0x16

// BW1W120 0083d750
GlowManager::GlowManager()
{
	Sprite = LH3DOrientSprite::Create(1, true);
	field_0x24 = 0;
	Sprite->specular = LH3DColor(0u);
	Sprite->material = LH3DAtmos::mat1;
	Sprite->Flags = (Sprite->Flags & ~GLOW_SPRITE_FLAGS_CLEARED) | GLOW_SPRITE_FLAGS_SET;
	Data = NULL;
	NumGlows = 0;
	Colours = LH3DAtmos::v_col;
	Points = LH3DAtmos::v_pnt;
	UVs = LH3DAtmos::v_uv;
	Indices = LH3DAtmos::v_idx;
}

// BW1W120 0083d7b0
GlowManager::~GlowManager()
{
	reinterpret_cast<LH3DSprite*>(Sprite)->Release();
	operator delete(Data);
}

// BW1W120 0083d7d0
void GlowManager::Load(char* file_name)
{
	uint32_t length;
	LHFileLength(file_name, &length);
	operator delete(Data);
	Data = static_cast<uint8_t*>(operator new(length));
	LHLoadData(file_name, Data, length, NULL);
	NumGlows = *reinterpret_cast<uint32_t*>(Data + length - sizeof(uint32_t));
}

#define VOL_LIGHT_EDGE_TABLE_SIZE       0x4000
#define VOL_LIGHT_EDGE_HASH_SHIFT_UP    9
#define VOL_LIGHT_EDGE_HASH_SHIFT_DN    5
#define VOL_LIGHT_QUADS_PER_BATCH       0x40
#define VOL_LIGHT_VERTICES_PER_QUAD     4
#define VOL_LIGHT_INDICES_PER_QUAD      6
#define VOL_LIGHT_COLOUR_RGB_MASK       0xfefefe
#define VOL_LIGHT_COLOUR_ALPHA          0xfe000001
#define VOL_LIGHT_BASE_COLOUR           0x80808080
#define VOL_LIGHT_RADIUS_SCALE          0.55f
#define SUB_MESH_NAME_FLAG_VOLUME_LIGHT 1

struct VolLightEdge
{
	int First;
	int Second;
};

// Remembers the edge between two vertices in the table of edges already seen and appends it to the list when it is
// new. The table is a hash of the edge, so edges that hash alike are taken for the same one.
static int AddVolLightEdge(uint8_t* seen, VolLightEdge* edges, int count, int first, int second)
{
	if (first == second)
	{
		return count;
	}
	if (first > second)
	{
		int swap = first;
		first = second;
		second = swap;
	}
	unsigned int difference = second - first;
	unsigned int hash =
		(((difference << VOL_LIGHT_EDGE_HASH_SHIFT_UP) | (difference >> VOL_LIGHT_EDGE_HASH_SHIFT_DN)) ^ first) &
		(VOL_LIGHT_EDGE_TABLE_SIZE - 1);
	if (seen[hash]++ != 0)
	{
		return count;
	}
	edges[count].First = first;
	edges[count].Second = second;
	return count + 1;
}

static LHPoint TransformVolLightPoint(const LHMatrix& matrix, const LHPoint& point)
{
	LHPoint result;
	result.x = point.z * matrix._31 + point.y * matrix._21 + point.x * matrix._11 + matrix._41;
	result.y = point.z * matrix._32 + point.y * matrix._22 + point.x * matrix._12 + matrix._42;
	result.z = point.z * matrix._33 + point.y * matrix._23 + point.x * matrix._13 + matrix._43;
	return result;
}

// BW1W120 0083d740
VolLight::VolLight()
{
	NumQuads = 0;
	Material = NULL;
	Colours = NULL;
	Points = NULL;
	Indices = NULL;
	UVs = NULL;
}

// BW1W120 0083c8d0
VolLight::~VolLight()
{
	operator delete(Colours);
	operator delete(Points);
	operator delete(Indices);
	operator delete(UVs);
	if (Material != NULL)
	{
		LH3DMaterial::g_count--;
		Material->texture = NULL;
		operator delete(Material);
	}
}

// BW1W120 0083ce80
void VolLight::Build(LHMatrix* matrix, LH3DSubMesh* sub_mesh, unsigned long colour, LHPoint position, float radius)
{
	colour = ((colour & VOL_LIGHT_COLOUR_RGB_MASK) | VOL_LIGHT_COLOUR_ALPHA) >> 1;

	uint8_t* seen = static_cast<uint8_t*>(operator new(VOL_LIGHT_EDGE_TABLE_SIZE));
	memset(seen, 0, VOL_LIGHT_EDGE_TABLE_SIZE);

	int triangle_count = 0;
	for (int p = 0; p < sub_mesh->NumPrimitives; p++)
	{
		triangle_count += sub_mesh->primitives_[p]->NumTriangles;
	}
	VolLightEdge* edges = static_cast<VolLightEdge*>(operator new(triangle_count * 3 * sizeof(VolLightEdge)));

	int edge_count = 0;
	for (int p = 0; p < sub_mesh->NumPrimitives; p++)
	{
		LH3DPrimitive* primitive = sub_mesh->primitives_[p];
		for (int t = 0; t < primitive->NumTriangles; t++)
		{
			LH3DTriangle* triangle = &primitive->Triangles[t];
			edge_count = AddVolLightEdge(seen, edges, edge_count, triangle->GetA(), triangle->GetB());
			edge_count = AddVolLightEdge(seen, edges, edge_count, triangle->GetA(), triangle->GetC());
			edge_count = AddVolLightEdge(seen, edges, edge_count, triangle->GetC(), triangle->GetB());
		}
	}

	NumQuads = edge_count;
	NumVertices = edge_count * VOL_LIGHT_VERTICES_PER_QUAD;
	QuadsPerBatch = VOL_LIGHT_QUADS_PER_BATCH;
	NumIndices = VOL_LIGHT_QUADS_PER_BATCH * VOL_LIGHT_INDICES_PER_QUAD;
	Colours = static_cast<LH3DColor*>(operator new(NumVertices * sizeof(LH3DColor)));
	Points = static_cast<LHPoint*>(operator new(NumVertices * sizeof(LHPoint)));
	UVs = static_cast<float*>(operator new(NumVertices * 2 * sizeof(float)));
	Indices = static_cast<long*>(operator new(NumIndices * sizeof(long)));
	NumVertexPairs = NumVertices / 2;
	Material = LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ,
	                                      sub_mesh->primitives_[0]->Material.texture);
	Material->Flags |= LH3DMaterial::FLAG_DOUBLE_SIDED;

	// The edges name vertices of the sub mesh as if all of its primitives were one list.
	int            primitive_index = 0;
	LH3DPrimitive* primitive = sub_mesh->primitives_[0];
	int            base = 0;
	for (int e = 0; e < edge_count; e++)
	{
		int first = edges[e].First - base;
		int second = edges[e].Second - base;
		while (first > primitive->NumVertices)
		{
			base += primitive->NumVertices;
			primitive = sub_mesh->primitives_[++primitive_index];
			first = edges[e].First - base;
			second = edges[e].Second - base;
		}
		LH3DVertex* vertices = primitive->Vertices;
		LH3DVertex* first_vertex = &vertices[first];
		LH3DVertex* second_vertex = &vertices[second];

		int quad = e * VOL_LIGHT_VERTICES_PER_QUAD;
		Colours[quad + 0] = LH3DColor(static_cast<uint32_t>(colour));
		Colours[quad + 1] = LH3DColor(0u);
		Colours[quad + 2] = LH3DColor(static_cast<uint32_t>(colour));
		Colours[quad + 3] = LH3DColor(0u);

		UVs[quad * 2 + 0] = first_vertex->uv.x;
		UVs[quad * 2 + 1] = first_vertex->uv.y;
		UVs[quad * 2 + 2] = first_vertex->uv.x;
		UVs[quad * 2 + 3] = first_vertex->uv.y;
		UVs[quad * 2 + 4] = second_vertex->uv.x;
		UVs[quad * 2 + 5] = second_vertex->uv.y;
		UVs[quad * 2 + 6] = second_vertex->uv.x;
		UVs[quad * 2 + 7] = second_vertex->uv.y;

		Points[quad + 0] = TransformVolLightPoint(*matrix, first_vertex->position);
		Points[quad + 2] = TransformVolLightPoint(*matrix, second_vertex->position);
	}

	for (int quad = 0; quad < QuadsPerBatch; quad++)
	{
		long first = quad * VOL_LIGHT_VERTICES_PER_QUAD;
		Indices[quad * VOL_LIGHT_INDICES_PER_QUAD + 0] = first;
		Indices[quad * VOL_LIGHT_INDICES_PER_QUAD + 1] = first + 1;
		Indices[quad * VOL_LIGHT_INDICES_PER_QUAD + 2] = first + 3;
		Indices[quad * VOL_LIGHT_INDICES_PER_QUAD + 3] = first + 3;
		Indices[quad * VOL_LIGHT_INDICES_PER_QUAD + 4] = first + 2;
		Indices[quad * VOL_LIGHT_INDICES_PER_QUAD + 5] = first;
	}

	SetShape(radius, &position);
	operator delete(edges);
	operator delete(seen);
}

// Places the light and pushes the far end of every quad out from it by the radius.
// BW1W120 0083d3c0
void VolLight::SetShape(float radius, LHPoint* position)
{
	if (position != NULL)
	{
		Position = *position;
	}
	if (radius != 0.0f)
	{
		Radius = radius;
	}
	for (int i = 0; i < NumVertexPairs; i++)
	{
		LHPoint* near_point = &Points[i * 2];
		LHPoint* far_point = &Points[i * 2 + 1];
		float    dx = near_point->x - Position.x;
		float    dy = near_point->y - Position.y;
		float    dz = near_point->z - Position.z;
		float    scale = Radius / sqrtf(dx * dx + dy * dy + dz * dz);
		far_point->x = dx * scale + near_point->x;
		far_point->y = dy * scale + near_point->y;
		far_point->z = dz * scale + near_point->z;
	}
}

// BW1W120 0083d4b0
void VolLight::Draw()
{
	int remaining = NumVertices / VOL_LIGHT_VERTICES_PER_QUAD;
	int done = 0;
	while (remaining != 0)
	{
		int batch = remaining < QuadsPerBatch ? remaining : QuadsPerBatch;
		LH3DTech::Draw3DWorldTriangle(batch * VOL_LIGHT_VERTICES_PER_QUAD, Points + done * VOL_LIGHT_VERTICES_PER_QUAD,
		                              Colours + done * VOL_LIGHT_VERTICES_PER_QUAD,
		                              UVs + done * VOL_LIGHT_VERTICES_PER_QUAD * 2, batch * 2, Indices, Material,
		                              false);
		done += batch;
		remaining -= batch;
	}
}

// BW1W120 0083d520
void VolLightManager::Init(LH3DObject* object, float scale)
{
	NumLights = 0;
	Lights = NULL;
	if (object == NULL)
	{
		return;
	}
	LH3DMesh* mesh = object->GetMesh();
	if (mesh == NULL || !mesh->IsContainsNameData())
	{
		return;
	}
	SubmeshNameData* names = (SubmeshNameData*)mesh->GetNameData();
	for (uint32_t i = 0; i < names->Count; i++)
	{
		if (names->Names[i].Flags & SUB_MESH_NAME_FLAG_VOLUME_LIGHT)
		{
			NumLights++;
		}
	}
	Lights = static_cast<VolLight*>(operator new(NumLights * sizeof(VolLight)));
	for (int i = 0; i < NumLights; i++)
	{
		new (&Lights[i]) VolLight();
	}
	int light = 0;
	for (uint32_t i = 0; i < names->Count; i++)
	{
		SubmeshName& name = names->Names[i];
		if (name.Flags & SUB_MESH_NAME_FLAG_VOLUME_LIGHT)
		{
			LHPoint position = TransformVolLightPoint(object->matrix, name.LightPosition);
			float   radius = scale * name.LightRadius * VOL_LIGHT_RADIUS_SCALE;
			Lights[light].Build(&object->matrix, mesh->submeshes[i], VOL_LIGHT_BASE_COLOUR, position, radius);
			light++;
		}
	}
}

void VolLightManager::Draw()
{
	for (int i = 0; i < NumLights; i++)
	{
		Lights[i].Draw();
	}
}
