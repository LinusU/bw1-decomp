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

#include <math.h>

#define GLOW_SPRITE_FLAGS_CLEARED 0x29
#define GLOW_SPRITE_FLAGS_SET     0x16

// BW1W120 0083d750
GlowManager::GlowManager()
{
	Sprite = LH3DOrientSprite::Create(1, true);
	Time = 0.0f;
	Sprite->specular = LH3DColor(0u);
	Sprite->material = LH3DAtmos::mat1;
	Sprite->Flags = (Sprite->Flags & ~GLOW_SPRITE_FLAGS_CLEARED) | GLOW_SPRITE_FLAGS_SET;
	Data = NULL;
	NumGlows = 0;
	Colours = LH3DAtmos::v_col[LH3D_ATMOS_BUFFER_SHARED];
	Points = LH3DAtmos::v_pnt[LH3D_ATMOS_BUFFER_SHARED];
	UVs = LH3DAtmos::v_uv[LH3D_ATMOS_BUFFER_SHARED];
	Indices = LH3DAtmos::v_idx[LH3D_ATMOS_BUFFER_SHARED];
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

#define GLOW_SHAFT_SEGMENTS             8
#define GLOW_SHAFT_VERTICES_PER_SEGMENT 2
#define GLOW_SHAFT_VERTICES             (GLOW_SHAFT_SEGMENTS * GLOW_SHAFT_VERTICES_PER_SEGMENT)
#define GLOW_SHAFT_INDICES_PER_SEGMENT  6
#define GLOW_SHAFT_INDICES              (GLOW_SHAFT_SEGMENTS * GLOW_SHAFT_INDICES_PER_SEGMENT)
#define GLOW_SHAFT_UV_TEXELS            4
#define GLOW_SHAFT_UV_FLOATS_PER_QUAD   4

#define GLOW_FLAG_VOLUMETRIC 0x1
#define GLOW_FLAG_ORIENTED   0x8
#define GLOW_TYPE_SPOT       1

#define GLOW_SIZE_SCALE            0.05f
#define GLOW_CORE_SIZE_FACTOR      2.0f
#define GLOW_HALO_SIZE_FACTOR      1.2f
#define GLOW_MIN_SIZE              0.0001f
#define GLOW_COLOUR_TO_BYTE        128.0f
#define GLOW_COLOUR_BYTE_MAX       255
#define GLOW_COLOUR_ALPHA          0xff000000
#define GLOW_COLOUR_HALF_MASK      0x7f7f7f
#define GLOW_COLOUR_HALO_BASE      0xff808080
#define GLOW_SHAFT_COLOUR_FACTOR   0.5f
#define GLOW_HALF_ANGLE_TO_RADIANS 0.0087266462f
#define GLOW_TIME_SCALE            0.001f
#define GLOW_PHASE_SCALE           0.1f
#define GLOW_SHAFT_ANGLE_STEP      0.7853982f
#define GLOW_SHAFT_NEAR_RADIUS     0.2f
#define GLOW_SHAFT_UV_AMPLITUDE    0.1f
#define GLOW_SHAFT_UV_U_CENTRE     0.625f
#define GLOW_SHAFT_UV_V_CENTRE     0.375f
#define GLOW_SHAFT_UV_OFFSET_A     23.0f
#define GLOW_SHAFT_UV_OFFSET_B     52.0f
#define GLOW_SHAFT_UV_OFFSET_C     63.0f
#define GLOW_SHAFT_UV_SCALE_UP     1.01f
#define GLOW_SHAFT_UV_SCALE_DOWN   0.99f
#define GLOW_FILLER_UV             0.0625f

// A record of the lights file: where the glow sits, what colour it has and, for the spot lights, how its shaft of
// light is shaped. Records follow each other, each starting with its own length.
struct GlowRecord
{
	uint32_t Size;
	uint32_t Type;
	float    Colour[3]; /* 0x8 */
	LHPoint  Position;  /* 0x14 */
	uint8_t  field_0x20[0x18];
	LHMatrix Orientation; /* 0x38 */
	float    ShaftLength; /* 0x68 */
	uint32_t Flags;
	float    ShaftAngle; /* 0x70 */
	uint8_t  field_0x74[0x4c];
	float    Intensity; /* 0xc0 */
};

// The brightness of one colour component as a byte, where a component of one is half of the range.
static uint32_t GlowColourComponent(float component)
{
	int value = static_cast<int>(component * GLOW_COLOUR_TO_BYTE);
	if (value > GLOW_COLOUR_BYTE_MAX)
	{
		return GLOW_COLOUR_BYTE_MAX;
	}
	return value < 0 ? 0 : value;
}

static uint32_t GlowColour(float red, float green, float blue)
{
	uint32_t colour = GLOW_COLOUR_ALPHA + (GlowColourComponent(red) << 16);
	colour += GlowColourComponent(green) << 8;
	return colour + GlowColourComponent(blue);
}

// BW1W120 0083d860 BW1M119 010cec40 (LHCombined Release)
void GlowManager::DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size)
{
	reinterpret_cast<LH3DSprite*>(Sprite)->SetSize(size * GLOW_CORE_SIZE_FACTOR);
	Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
	Sprite->colour = colour;
	Sprite->pos = point;
	Sprite->Draw();
}

// BW1W120 0083d8d0 BW1M119 010cd9d0 (LHCombined Release)
void GlowManager::Draw(LH3DObject* object, float scale, bool volumetric)
{
	GlowRecord* glow = reinterpret_cast<GlowRecord*>(Data);
	if (glow == NULL)
	{
		return;
	}

	NumVertices = GLOW_SHAFT_VERTICES;
	NumIndices = GLOW_SHAFT_INDICES;
	for (long segment = 0; segment < GLOW_SHAFT_SEGMENTS; segment++)
	{
		long  first = segment * GLOW_SHAFT_VERTICES_PER_SEGMENT;
		long  next = ((segment + 1) % GLOW_SHAFT_SEGMENTS) * GLOW_SHAFT_VERTICES_PER_SEGMENT;
		long* indices = Indices + segment * GLOW_SHAFT_INDICES_PER_SEGMENT;
		indices[0] = first;
		indices[1] = first + 1;
		indices[2] = next + 1;
		indices[3] = next + 1;
		indices[4] = next;
		indices[5] = first;
		for (long i = 0; i < GLOW_SHAFT_UV_FLOATS_PER_QUAD; i++)
		{
			UVs[segment * GLOW_SHAFT_UV_FLOATS_PER_QUAD + i] = GLOW_FILLER_UV;
		}
	}

	for (uint32_t i = 0; i < NumGlows; i++)
	{
		const float size = sqrtf(glow->Colour[2] * glow->Colour[2] + glow->Colour[1] * glow->Colour[1] +
		                         glow->Colour[0] * glow->Colour[0]) *
		                   glow->Intensity * scale * GLOW_SIZE_SCALE;

		LHMATRIX_TRANSFORM_POINT(Sprite->pos, glow->Position, object->matrix);
		reinterpret_cast<LH3DSprite*>(Sprite)->SetSize(size * GLOW_CORE_SIZE_FACTOR);

		if (glow->Flags & GLOW_FLAG_ORIENTED)
		{
			Sprite->Flags |= LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
			LHMatrix orientation = glow->Orientation;
			orientation.PostMultiply(object->matrix);
			Sprite->matrix = orientation;
		}
		else
		{
			Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
		}

		uint32_t colour = GlowColour(glow->Colour[0], glow->Colour[1], glow->Colour[2]);
		Sprite->colour = LH3DColor(colour);
		Sprite->Draw();

		colour = ((colour >> 1) & GLOW_COLOUR_HALF_MASK) + GLOW_COLOUR_HALO_BASE;
		Sprite->colour = LH3DColor(colour);
		reinterpret_cast<LH3DSprite*>(Sprite)->SetSize(size * GLOW_HALO_SIZE_FACTOR);
		Sprite->Draw();

		if (glow->Type == GLOW_TYPE_SPOT && volumetric && (glow->Flags & GLOW_FLAG_VOLUMETRIC))
		{
			uint32_t shaft_colour =
				GlowColour(glow->Colour[0] * GLOW_SHAFT_COLOUR_FACTOR, glow->Colour[1] * GLOW_SHAFT_COLOUR_FACTOR,
				           glow->Colour[2] * GLOW_SHAFT_COLOUR_FACTOR);
			LH3DColor* shaft_colours = Colours;
			LHPoint*   shaft_points = Points;
			float*     shaft_uvs = UVs;

			LHMatrix orientation = glow->Orientation;
			orientation.PostMultiply(object->matrix);

			const float radius = tanf(glow->ShaftAngle * GLOW_HALF_ANGLE_TO_RADIANS) * glow->ShaftLength;
			Time += static_cast<int>(LH3DTech::g_game_time_inc) * GLOW_TIME_SCALE;
			float phase = Time * GLOW_PHASE_SCALE;
			for (int segment = 0; segment < GLOW_SHAFT_SEGMENTS; segment++)
			{
				const float angle = segment * GLOW_SHAFT_ANGLE_STEP;
				const float s = sinf(angle);
				const float c = cosf(angle);

				LHPoint far_point(s * radius, c * radius, -glow->ShaftLength);
				LHMATRIX_TRANSFORM_POINT(*shaft_points, far_point, orientation);
				shaft_points++;
				LHPoint near_point(s * size * GLOW_SHAFT_NEAR_RADIUS, c * size * GLOW_SHAFT_NEAR_RADIUS, 0.0f);
				LHMATRIX_TRANSFORM_POINT(*shaft_points, near_point, orientation);
				shaft_points++;

				*shaft_colours++ = LH3DColor(GLOW_COLOUR_ALPHA);
				*shaft_colours++ = LH3DColor(shaft_colour);

				*shaft_uvs++ = sinf(phase) * GLOW_SHAFT_UV_AMPLITUDE + GLOW_SHAFT_UV_U_CENTRE;
				*shaft_uvs++ = sinf(GLOW_SHAFT_UV_OFFSET_A - s) * GLOW_SHAFT_UV_AMPLITUDE + GLOW_SHAFT_UV_V_CENTRE;
				*shaft_uvs++ = sinf(GLOW_SHAFT_UV_OFFSET_B - s * GLOW_SHAFT_UV_SCALE_UP) * GLOW_SHAFT_UV_AMPLITUDE +
				               GLOW_SHAFT_UV_U_CENTRE;
				*shaft_uvs++ = sinf(s * GLOW_SHAFT_UV_SCALE_DOWN + GLOW_SHAFT_UV_OFFSET_C) * GLOW_SHAFT_UV_AMPLITUDE +
				               GLOW_SHAFT_UV_V_CENTRE;
				phase += GLOW_SHAFT_ANGLE_STEP;
			}

			LH3DTech::Draw3DWorldTriangle(NumVertices, Points, Colours, UVs, NumIndices / 3, Indices, LH3DAtmos::mat1,
			                              false);
		}

		glow = reinterpret_cast<GlowRecord*>(reinterpret_cast<uint8_t*>(glow) + glow->Size);
	}
}

#define WHITE_GLOW_SEGMENTS             8
#define WHITE_GLOW_VERTICES_PER_SEGMENT 4
#define WHITE_GLOW_VERTICES             (WHITE_GLOW_SEGMENTS * WHITE_GLOW_VERTICES_PER_SEGMENT)
#define WHITE_GLOW_INDICES              0x66
#define WHITE_GLOW_CENTRE_SEGMENT       4.0f
#define WHITE_GLOW_SEGMENT_SPACING      0.25f
#define WHITE_GLOW_HALF                 0.5f
#define WHITE_GLOW_PHASE_STEP           0.7853982f
#define WHITE_GLOW_BRIDGES              3
#define WHITE_GLOW_BRIDGE_FIRST_START   1
#define WHITE_GLOW_BRIDGE_FIRST_END     31
#define WHITE_GLOW_BRIDGE_STEP          4
#define WHITE_GLOW_UV_AMPLITUDE         0.1f
#define WHITE_GLOW_UV_U_CENTRE          0.625f
#define WHITE_GLOW_UV_V_CENTRE          0.375f
#define WHITE_GLOW_UV_OFFSET_A          23.0f
#define WHITE_GLOW_UV_OFFSET_B          52.0f
#define WHITE_GLOW_UV_OFFSET_C          63.0f
#define WHITE_GLOW_UV_SCALE_UP          1.01f
#define WHITE_GLOW_UV_SCALE_DOWN        0.99f

// BW1W120 0083dfe0 BW1M119 010cdc10 (LHCombined Release)
void GlowManager::DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
                                float end_radius, unsigned long colour)
{
	LH3DColor* glow_colours = Colours;
	LHPoint*   glow_points = Points;
	long*      glow_indices = Indices;
	float*     glow_uvs = UVs;
	float      phase = Time * WHITE_GLOW_UV_AMPLITUDE;

	NumVertices = WHITE_GLOW_VERTICES;
	NumIndices = WHITE_GLOW_INDICES;

	float dx = end.x - start.x;
	float dy = end.y - start.y;
	float dz = end.z - start.z;
	float direction_x = -dx;
	if (dz != 0.0f || dy != 0.0f || direction_x != 0.0f)
	{
		float inverse_length = 1.0f / sqrtf(dy * dy + direction_x * direction_x + dz * dz);
		dz *= inverse_length;
		dy *= inverse_length;
		direction_x *= inverse_length;
	}

	const float start_z_offset = dz * start_radius;
	const float start_y_offset = dy * start_radius;
	const float start_x_offset = direction_x * start_radius;
	const float end_z_offset = dz * end_radius;
	const float end_y_offset = dy * end_radius;
	const float end_x_offset = direction_x * end_radius;
	const float half_height_change = (end_height - start_height) * WHITE_GLOW_HALF;

	for (int segment = 0; segment < WHITE_GLOW_SEGMENTS; segment++)
	{
		const long  last = segment * WHITE_GLOW_VERTICES_PER_SEGMENT + WHITE_GLOW_VERTICES_PER_SEGMENT - 1;
		const float across = (segment - WHITE_GLOW_CENTRE_SEGMENT) * WHITE_GLOW_SEGMENT_SPACING;

		*glow_indices++ = last - 3;
		*glow_indices++ = last - 2;
		*glow_indices++ = last;
		*glow_indices++ = last;
		*glow_indices++ = last - 1;
		*glow_indices++ = last - 3;

		*glow_colours++ = LH3DColor(static_cast<uint32_t>(colour));
		*glow_colours++ = LH3DColor(static_cast<uint32_t>(colour));
		*glow_colours++ = LH3DColor(0u);
		*glow_colours++ = LH3DColor(0u);

		for (int corner = 0; corner < 2; corner++)
		{
			*glow_uvs++ = sinf(phase) * WHITE_GLOW_UV_AMPLITUDE + WHITE_GLOW_UV_U_CENTRE;
			*glow_uvs++ = sinf(WHITE_GLOW_UV_OFFSET_B - phase * WHITE_GLOW_UV_SCALE_UP) * WHITE_GLOW_UV_AMPLITUDE +
			              WHITE_GLOW_UV_V_CENTRE;
			*glow_uvs++ = sinf(WHITE_GLOW_UV_OFFSET_A - phase) * WHITE_GLOW_UV_AMPLITUDE + WHITE_GLOW_UV_U_CENTRE;
			*glow_uvs++ = sinf(phase * WHITE_GLOW_UV_SCALE_DOWN + WHITE_GLOW_UV_OFFSET_C) * WHITE_GLOW_UV_AMPLITUDE +
			              WHITE_GLOW_UV_V_CENTRE;
			phase += WHITE_GLOW_PHASE_STEP;
		}

		const float start_x = start_z_offset * across + start.x;
		const float start_y = start_y_offset * across + start.y;
		const float start_z = start_x_offset * across + start.z;
		glow_points[0] = LHPoint(start_x, start_y, start_z);
		glow_points[1] = LHPoint(start_x, start_y + start_height, start_z);

		const float end_x = end_z_offset * across + end.x;
		const float end_y = end_y_offset * across + end.y;
		const float end_z = end_x_offset * across + end.z;
		const float lower_y = end_y - half_height_change;
		glow_points[2] = LHPoint(end_x, lower_y, end_z);
		glow_points[3] = LHPoint(end_x, lower_y + end_height, end_z);
		glow_points += WHITE_GLOW_VERTICES_PER_SEGMENT;
	}

	long near_vertex = WHITE_GLOW_BRIDGE_FIRST_START;
	long far_vertex = WHITE_GLOW_BRIDGE_FIRST_END;
	for (int bridge = 0; bridge < WHITE_GLOW_BRIDGES; bridge++)
	{
		*glow_indices++ = near_vertex - 1;
		*glow_indices++ = far_vertex - 3;
		*glow_indices++ = far_vertex - 1;
		*glow_indices++ = far_vertex - 1;
		*glow_indices++ = near_vertex + 1;
		*glow_indices++ = near_vertex - 1;
		*glow_indices++ = near_vertex;
		*glow_indices++ = far_vertex - 2;
		*glow_indices++ = far_vertex;
		*glow_indices++ = far_vertex;
		*glow_indices++ = near_vertex + 2;
		*glow_indices++ = near_vertex;
		*glow_indices++ = near_vertex - 1;
		*glow_indices++ = near_vertex;
		*glow_indices++ = far_vertex - 2;
		*glow_indices++ = far_vertex - 2;
		*glow_indices++ = far_vertex - 3;
		*glow_indices++ = near_vertex - 1;
		far_vertex -= WHITE_GLOW_BRIDGE_STEP;
		near_vertex += WHITE_GLOW_BRIDGE_STEP;
	}

	LH3DTech::Draw3DWorldTriangle(NumVertices, Points, Colours, UVs, NumIndices / 3, Indices, LH3DAtmos::mat1, false);
}
