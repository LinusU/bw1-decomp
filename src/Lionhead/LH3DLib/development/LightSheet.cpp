#include "LightSheet.h"

#include <math.h>   /* For cos, exp, sqrt */
#include <string.h> /* For memmove, memset */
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
#include <new> /* For placement new */

#include "Glow.h"             /* For GlowManager */
#include "LH3DBoundingBox.h"  /* For LH3DBoundingBox */
#include "LH3DColor.h"        /* For LH3D_SCALE_COLOR */
#include "LH3DGJAnimVolFX.h"  /* For LH3DGJAnimVolFX */
#include "LH3DMath.h"         /* For PI_F */
#include "LH3DMem.h"          /* For LH3DMem */
#include "LH3DMesh.h"         /* For LH3DMesh */
#include "LH3DObject.h"       /* For LH3DObject */
#include "LH3DOrientSprite.h" /* For LH3DOrientSprite */
#include "LH3DRender.h"       /* For LH3DRender */
#include "LH3DSprite.h"       /* For LH3DSprite */
#include "LH3DTech.h"         /* For LH3DTech */
#include "LH3DTechHelpers.h"  /* For SetClipFlags */
#include "LH3DZSorter.h"      /* For LH3DZSorter */
#include "LHMatrix.h"         /* For LHMatrix */

#include "Glow.h"
#include "LH3DSprite.h"

#include "LH3DMem.h"         /* For LH3DMem */
#include "LH3DRender.h"      /* For LH3DRender */
#include "LH3DTech.h"        /* For LH3DTech */
#include "LH3DTechHelpers.h" /* For SetClipFlags */
#include "LHMatrix.h"        /* For LHMatrix */

#define GLOW_SPRITE_FLAGS_CLEARED 0x29
#define GLOW_SPRITE_FLAGS_SET     0x16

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

void AEChurchLight::Build(LHMatrix* matrix, LH3DSubMesh* sub_mesh, unsigned long colour, LHPoint position, float radius)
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
	for (int q = 0; q < sub_mesh->NumPrimitives; q++)
	{
		LH3DPrimitive* primitive = sub_mesh->primitives_[q];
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

void AEChurchLight::SetShape(float radius, LHPoint* position)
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
		float    scale = Radius / sqrt(dx * dx + dy * dy + dz * dz);
		far_point->x = dx * scale + near_point->x;
		far_point->y = dy * scale + near_point->y;
		far_point->z = dz * scale + near_point->z;
	}
}

void AEChurchLight::Draw()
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
	for (uint32_t count_index = 0; count_index < names->Count; count_index++)
	{
		if (names->Names[count_index].Flags & SUB_MESH_NAME_FLAG_VOLUME_LIGHT)
		{
			NumLights++;
		}
	}
	Lights = static_cast<AEChurchLight*>(operator new(NumLights * sizeof(AEChurchLight)));
	for (int light_index = 0; light_index < NumLights; light_index++)
	{
		new (&Lights[light_index]) AEChurchLight();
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

AEChurchLight::AEChurchLight()
{
	NumQuads = 0;
	Material = NULL;
	Colours = NULL;
	Points = NULL;
	Indices = NULL;
	UVs = NULL;
}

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

GlowManager::~GlowManager()
{
	reinterpret_cast<LH3DSprite*>(Sprite)->Release();
	operator delete(Data);
}

void GlowManager::Load(char* file_name)
{
	uint32_t length;
	LHFileLength(file_name, &length);
	operator delete(Data);
	Data = static_cast<uint8_t*>(operator new(length));
	LHLoadData(file_name, Data, length, NULL);
	NumGlows = *reinterpret_cast<uint32_t*>(Data + length - sizeof(uint32_t));
}

#ifndef VERSION_BW1W100
inline void AllocateChurchLight()
{
	new AEChurchLight[1];
}

inline AEChurchLight::~AEChurchLight()
{
	operator delete(Colours);
	operator delete(Points);
	operator delete(Indices);
	operator delete(UVs);
	LH3DMaterial* material = Material;
	if (material != NULL)
	{
		LH3DMaterial::g_count--;
		material->texture = NULL;
		operator delete(material);
	}
}
#endif

LH3DOrientSprite* __fastcall LH3DOrientSprite::Create(long count, bool32_t use_material)
{
	LH3DOrientSprite* sprites = (LH3DOrientSprite*)LH3DMem::Alloc(count * sizeof(LH3DOrientSprite));
	for (long i = 0; i < count; i++)
	{
		sprites[i].pos.x = sprites[i].pos.y = sprites[i].pos.z = 0.0f;
		sprites[i].Size = sprites[i].Aspect = 1.0f;
		sprites[i].angle = 0.0f;
		sprites[i].colour = LH3DColor(LH3D_COLOR_WHITE);
		sprites[i].specular = LH3DColor(0);
		sprites[i].Flags = 0;
		sprites[i].FramesPerRow = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW;
		sprites[i].OffsetX = 0.0f;
		sprites[i].OffsetY = 0.0f;
		if (use_material)
		{
			sprites[i].Flags |= LH3D_ORIENT_SPRITE_FLAG_USE_MATERIAL;
		}
	}
	return sprites;
}

static inline void TransformOrientSpriteToClipping(Vertex3D* out, const LHPoint* in, const LHMatrix* matrix)
{
	out->x = in->x * matrix->_11 + (in->y * matrix->_21) + (in->z * matrix->_31) + matrix->_41;
	out->y = in->x * matrix->_12 + in->y * matrix->_22 + in->z * matrix->_32 + matrix->_42;
	out->rhw = in->x * matrix->_13 + in->y * matrix->_23 + in->z * matrix->_33 + matrix->_43;
}

void LH3DOrientSprite::Draw()
{
	if (!(Flags & LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX))
	{
		((LH3DSprite*)this)->Draw();
		return;
	}

	LH3DTech::g_local_to_clipping.Set(matrix);
	LH3DTech::g_local_to_clipping.PostMultiply(LH3DTech::g_world_to_clipping);

	float   height = Size * Aspect;
	LHPoint corners[LH3D_SPRITE_CORNER_COUNT];
	corners[0].x = corners[3].x = -Size - OffsetX;
	corners[1].x = corners[2].x = Size - OffsetX;
	if (!(Flags & LH3D_ORIENT_SPRITE_FLAG_VERTICAL))
	{
		corners[0].y = corners[1].y = corners[2].y = corners[3].y = 0.0f;
		corners[0].z = corners[1].z = -height - OffsetY;
		corners[2].z = corners[3].z = height - OffsetY;
	}
	else
	{
		corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0.0f;
		corners[0].y = corners[1].y = height - OffsetY;
		corners[2].y = corners[3].y = -height - OffsetY;
	}

	Vertex3D*      vertex = LH3DTech::g_cache_t_points;
	LHPoint*       corner = corners;
	unsigned long* clip = LH3DTech::g_cache_flags;
	float          framesPerRow = FramesPerRow;
	float          cornerScale = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW / framesPerRow;
	float          frameU = ((float)((Flags & LH3D_ORIENT_SPRITE_FLAG_FRAME_MASK) % FramesPerRow)) / framesPerRow;
	float          frameV = ((float)((Flags & LH3D_ORIENT_SPRITE_FLAG_FRAME_MASK) / FramesPerRow)) / framesPerRow;
	for (uint32_t i = 0; i < LH3D_SPRITE_CORNER_COUNT; i++)
	{
		TransformOrientSpriteToClipping(vertex, corner, &LH3DTech::g_local_to_clipping);
		SetClipFlags(clip, vertex);
		if (*clip == LH3DTech::CLIP_CODE_NONE)
		{
			vertex->rhw = 1.0f / vertex->rhw;
			vertex->x = (vertex->rhw * vertex->x + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
			vertex->y = (1.0f - vertex->rhw * vertex->y) * LH3DTech::g_info_transform.HalfRes.y;
			vertex->rhw = LH3DTech::g_info_transform.NearClip * vertex->rhw;
			vertex->z = 1.0f - vertex->rhw;
		}
		vertex->uv.x = utex[i] * cornerScale + frameU;
		vertex->uv.y = vtex[i] * cornerScale + frameV;
		vertex->color = colour.GetColor();
		vertex->specular = specular.GetColor();
		clip++;
		vertex++;
		corner++;
	}

	LH3DTech::g_index_count = 0;
	LH3DTech::g_points_count = LH3D_SPRITE_CORNER_COUNT;
	LH3DTech::g_clip_with_double_sided = true;
	if (LH3DTech::g_cache_flags[3] | LH3DTech::g_cache_flags[2] | LH3DTech::g_cache_flags[1] |
	    LH3DTech::g_cache_flags[0])
	{
		if (!(LH3DTech::g_cache_flags[3] & LH3DTech::g_cache_flags[2] & LH3DTech::g_cache_flags[1] &
		      LH3DTech::g_cache_flags[0]))
		{
			LH3DTech::ClipTriangle(0, 1, 2, LH3DTech::CLIP_CODE_NEAR);
			LH3DTech::ClipTriangle(0, 2, 3, LH3DTech::CLIP_CODE_NEAR);
		}
	}
	else
	{
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 0;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 1;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 2;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 0;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 2;
		LH3DTech::g_list_indices[LH3DTech::g_index_count++] = 3;
	}

	if (LH3DTech::g_index_count != 0)
	{
		if (Flags & LH3D_ORIENT_SPRITE_FLAG_USE_MATERIAL)
		{
			LH3DRender::SetMaterial(material, 0);
		}
		LH3DRender::DrawTriangle(LH3DTech::g_cache_t_points, LH3DTech::g_points_count, LH3DTech::g_list_indices,
		                         LH3DTech::g_index_count);
	}
}

void GlowManager::DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size)
{
	((LH3DSprite*)Sprite)->SetSize(size * GLOW_CORE_SIZE_FACTOR);
	Sprite->Flags &= ~LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX;
	Sprite->colour = colour;
	Sprite->pos = point;
	Sprite->Draw();
}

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
		const float size = sqrt(glow->Colour[2] * glow->Colour[2] + glow->Colour[1] * glow->Colour[1] +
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

			const float radius = tan(glow->ShaftAngle * GLOW_HALF_ANGLE_TO_RADIANS) * glow->ShaftLength;
			Time += static_cast<int>(LH3DTech::g_game_time_inc) * GLOW_TIME_SCALE;
			float phase = Time * GLOW_PHASE_SCALE;
			for (int segment = 0; segment < GLOW_SHAFT_SEGMENTS; segment++)
			{
				const float angle = segment * GLOW_SHAFT_ANGLE_STEP;
				const float s = sin(angle);
				const float c = cos(angle);

				LHPoint far_point(s * radius, c * radius, -glow->ShaftLength);
				LHMATRIX_TRANSFORM_POINT(*shaft_points, far_point, orientation);
				shaft_points++;
				LHPoint near_point(s * size * GLOW_SHAFT_NEAR_RADIUS, c * size * GLOW_SHAFT_NEAR_RADIUS, 0.0f);
				LHMATRIX_TRANSFORM_POINT(*shaft_points, near_point, orientation);
				shaft_points++;

				*shaft_colours++ = LH3DColor(GLOW_COLOUR_ALPHA);
				*shaft_colours++ = LH3DColor(shaft_colour);

				*shaft_uvs++ = sin(phase) * GLOW_SHAFT_UV_AMPLITUDE + GLOW_SHAFT_UV_U_CENTRE;
				*shaft_uvs++ = sin(GLOW_SHAFT_UV_OFFSET_A - s) * GLOW_SHAFT_UV_AMPLITUDE + GLOW_SHAFT_UV_V_CENTRE;
				*shaft_uvs++ = sin(GLOW_SHAFT_UV_OFFSET_B - s * GLOW_SHAFT_UV_SCALE_UP) * GLOW_SHAFT_UV_AMPLITUDE +
				               GLOW_SHAFT_UV_U_CENTRE;
				*shaft_uvs++ = sin(s * GLOW_SHAFT_UV_SCALE_DOWN + GLOW_SHAFT_UV_OFFSET_C) * GLOW_SHAFT_UV_AMPLITUDE +
				               GLOW_SHAFT_UV_V_CENTRE;
				phase += GLOW_SHAFT_ANGLE_STEP;
			}

			LH3DTech::Draw3DWorldTriangle(NumVertices, Points, Colours, UVs, NumIndices / 3, Indices, LH3DAtmos::mat1,
			                              false);
		}

		glow = reinterpret_cast<GlowRecord*>(reinterpret_cast<uint8_t*>(glow) + glow->Size);
	}
}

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
		float inverse_length = 1.0f / sqrt(dy * dy + direction_x * direction_x + dz * dz);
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
			*glow_uvs++ = sin(phase) * WHITE_GLOW_UV_AMPLITUDE + WHITE_GLOW_UV_U_CENTRE;
			*glow_uvs++ = sin(WHITE_GLOW_UV_OFFSET_B - phase * WHITE_GLOW_UV_SCALE_UP) * WHITE_GLOW_UV_AMPLITUDE +
			              WHITE_GLOW_UV_V_CENTRE;
			*glow_uvs++ = sin(WHITE_GLOW_UV_OFFSET_A - phase) * WHITE_GLOW_UV_AMPLITUDE + WHITE_GLOW_UV_U_CENTRE;
			*glow_uvs++ = sin(phase * WHITE_GLOW_UV_SCALE_DOWN + WHITE_GLOW_UV_OFFSET_C) * WHITE_GLOW_UV_AMPLITUDE +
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

void LightSheet::Update(float time)
{
	WavePhase += time;
	SampleTimer += time;
	ScrollOffset -= time * ScrollSpeed;
	if (!ForceFieldMode)
	{
		while (SampleTimer > SampleInterval)
		{
			SampleTimer -= SampleInterval;
			memmove(Intensity + 1, Intensity, (NumPoints - 1) * sizeof(float));
			Intensity[0] = PulseLevel;
		}
		for (int i = 0; i < NumPoints; i++)
		{
			Heights[i] = (cos((float)i * (PI_F * 6) / (NumPoints - 1) - WavePhase * 3.0f) * 0.3f + 0.8f) * WaveHeight;
		}
	}
	else
	{
		float rate = 1.0f - (float)exp(time * -1.0f);
		for (int i = 0; i < NumPoints; i++)
		{
			Intensity[i] += (PulseTarget - Intensity[i]) * rate;
		}
	}
}

void LightSheet::PulseForceField(LHPoint position, float radius)
{
	if (radius > 0.0f && ForceFieldMode)
	{
		for (int i = 0; i < NumPoints; i++)
		{
			float distance = sqrt((Points[i].z - position.z) * (Points[i].z - position.z) +
			                      (Points[i].x - position.x) * (Points[i].x - position.x));
			if (distance < radius)
			{
				Intensity[i] += 1.0f - distance / radius;
			}
		}
	}
}

LightSheet::LightSheet()
{
	Points = NULL;
	Intensity = NULL;
	Heights = NULL;
	Colours = NULL;
	Positions = NULL;
	Indices = NULL;
	UVs = NULL;
}

void LightSheet::Close()
{
	delete[] Points;
	Points = NULL;
	delete[] Intensity;
	Intensity = NULL;
	delete[] Heights;
	Heights = NULL;
	delete[] Colours;
	Colours = NULL;
	delete[] Positions;
	Positions = NULL;
	delete[] Indices;
	Indices = NULL;
	delete[] UVs;
	UVs = NULL;
}

void LightSheet::Init(int num_points)
{
	ScrollOffset = 0.0f;
	SampleTimer = 0.0f;
	PulseLevel = 0.0f;
	WavePhase = 0.0f;
	NumPoints = num_points;
	Points = new LHPoint[num_points];
	Intensity = new float[NumPoints];
	Heights = new float[NumPoints];
	memset(Intensity, 0, NumPoints * sizeof(float));
	memset(Heights, 0, NumPoints * sizeof(float));
	memset(Points, 0, NumPoints * sizeof(LHPoint));
	NumVertices = num_points * LIGHT_SHEET_VERTICES_PER_POINT;
	NumIndices = (num_points - 1) * LIGHT_SHEET_INDICES_PER_SEGMENT;
	UVs = new float[NumVertices * 2];
	Indices = new long[NumIndices];
	Positions = new LHPoint[NumVertices];
	Colours = new LH3DColor[NumVertices * 2];
	long* index = Indices;
	for (int i = 0; i < NumPoints - 1; i++)
	{
		int vertex = i * LIGHT_SHEET_VERTICES_PER_POINT;
		*index++ = vertex;
		*index++ = vertex + 1;
		*index++ = vertex + 3;
		*index++ = vertex + 1;
		*index++ = vertex + 4;
		*index++ = vertex + 3;
		*index++ = vertex + 1;
		*index++ = vertex + 2;
		*index++ = vertex + 4;
		*index++ = vertex + 2;
		*index++ = vertex + 5;
		*index++ = vertex + 4;
	}
	ForceFieldMode = false;
	AnimationTime = 0.0f;
	ScaleFac = 1.1f;
	WaveHeight = 10.0f;
	SampleInterval = 0.03f;
	ScrollSpeed = 1.0f;
}

void LightSheet::DoTheDrawing(LH3DMaterial* material)
{
	NumVertices = NumPoints * LIGHT_SHEET_VERTICES_PER_POINT;
	NumIndices = (NumPoints - 1) * LIGHT_SHEET_INDICES_PER_SEGMENT;
	if (NumPoints < 2)
	{
		return;
	}
	Centre = LHPoint(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < NumPoints; i++)
	{
		Centre += Points[i];
	}
	Centre *= 1.0f / NumPoints;
	if (ForceFieldMode)
	{
		ScrollOffset *= 0.2f;
	}
	ScrollOffset = ScrollOffset - (float)(int)ScrollOffset;
	float time = LH3DTech::g_delta_time * 0.0003f + AnimationTime;
	if (ForceFieldMode)
	{
		bool32_t active = false;
		for (int i = 0; i < NumPoints; i++)
		{
			if (Intensity[i] > 0.02f)
			{
				active = true;
			}
		}
		if (!active)
		{
			return;
		}
	}
	for (int pass = 0; pass < (ForceFieldMode != 0) + 1; pass++)
	{
		float     direction = 1.0f;
		float     distance = 0.0f;
		LHPoint*  position = Positions;
		uint32_t* colour = (uint32_t*)Colours;
		float*    uv = UVs;
		for (int i = 0; i < NumPoints; i++)
		{
			if (ForceFieldMode)
			{
				position[0] = Points[i];
				position[2] = (Points[i] - Centre) * ScaleFac + Centre;
				position[2].y += Heights[i];
				position[1] = position[0] + (position[2] - position[0]) * 0.5f;
				int alpha = (int)(Intensity[i] * LH3D_COLOR_CHANNEL_MAX);
				if (alpha > LH3D_COLOR_CHANNEL_MAX)
				{
					alpha = LH3D_COLOR_CHANNEL_MAX;
				}
				if (alpha < 0)
				{
					alpha = 0;
				}
				uint32_t color = (Colour & LH3D_COLOR_RGB_MASK) + (alpha << 24);
				*colour++ = color;
				*colour++ = 0;
				*colour++ = color;
				*colour++ = LH3D_HALF_COLOR(color);
				*colour++ = color & LH3D_COLOR_RGB_MASK;
				*colour++ = 0;
				if (pass)
				{
					*uv++ = distance * 0.1f - ScrollOffset;
					*uv++ = 0.0f;
					*uv++ = distance * 0.1f - ScrollOffset;
					*uv++ = 0.5f;
					*uv++ = distance * 0.1f - ScrollOffset;
					*uv++ = 1.0f;
				}
				else
				{
					*uv++ = distance * 0.1f + ScrollOffset;
					*uv++ = 0.0f;
					*uv++ = distance * 0.1f + ScrollOffset;
					*uv++ = 0.5f;
					*uv++ = distance * 0.1f + ScrollOffset;
					*uv++ = 1.0f;
				}
				position += LIGHT_SHEET_VERTICES_PER_POINT;
			}
			else
			{
				position[0] = Points[i];
				position[2] = (Points[i] - Centre) * ScaleFac + Centre;
				float height = Heights[i] * Intensity[i];
				position[2].y += height;
				position[1] = position[0] + (position[2] - position[0]) * 0.25f;
				uint32_t alpha = (long)(height * 50.0f);
				if (alpha > LH3D_COLOR_CHANNEL_MAX)
				{
					alpha = LH3D_COLOR_CHANNEL_MAX;
				}
				uint32_t color = LH3D_SCALE_COLOR(Colour, alpha);
				*colour++ = 0xff000000;
				*colour++ = 0;
				*colour++ = color | 0xff000000;
				*colour++ = LH3D_HALF_COLOR(color);
				*colour++ = 0xff000000;
				*colour++ = 0;
				*uv++ = distance;
				*uv++ = 1.0f - ScrollOffset;
				*uv++ = distance;
				*uv++ = 0.75f - ScrollOffset;
				*uv++ = distance;
				*uv++ = -ScrollOffset;
				position += LIGHT_SHEET_VERTICES_PER_POINT;
			}
			distance += (Points[i] - Points[(i + 1) % NumPoints]).GetNormSq() * direction * 0.1f;
			if (distance < 0.0f && direction < 0.0f)
			{
				direction = 1.0f;
			}
			if (distance > 1.0f && direction > 1.0f)
			{
				direction = -1.0f;
			}
		}
		AnimationTime = time;
		LH3DTech::Draw3DWorldTriangleSpecular(NumVertices, Positions, Colours, UVs, NumIndices / 3, Indices, material);
	}
}

#define LH3D_GJ_ANIM_VOL_FX_DISAPPEAR_DISTANCE 300.0f

bool    LH3DGJAnimVolFX::g_vol_fx_anim_uv = true;
float   LH3DGJAnimVolFX::g_vol_fx_texture_frac_u = 1.0f;
float   LH3DGJAnimVolFX::g_vol_fx_texture_frac_v = 0.2f;
float   LH3DGJAnimVolFX::g_vol_fx_xy_for_color_0 = 0.57f;
float   LH3DGJAnimVolFX::g_vol_fx_xy_for_color_255 = 2.0f;
float   LH3DGJAnimVolFX::g_vol_fx_zoom = 1.0f;
uint8_t LH3DGJAnimVolFX::g_vol_fx_go_by_norm = LH3D_GJ_ANIM_VOL_FX_U_BY_NORMAL_Y;

static float g_default_intensity = 0.5f;
static float g_default_u_speed = 0.2f;
static float g_default_v_speed = 0.5f;
static float g_default_texture_frac_u = 0.5f;
static float g_default_texture_frac_v = 0.2f;

float LH3DGJAnimVolFX::g_vol_fx_offset_u;
float LH3DGJAnimVolFX::g_vol_fx_offset_v;
float LH3DGJAnimVolFX::g_vol_fx_normal_offset_x;
float LH3DGJAnimVolFX::g_vol_fx_normal_offset_z;

LH3DGJAnimVolFX* LH3DGJAnimVolFX::Create(LH3DObject* object, LH3DMaterial* material)
{
	return new LH3DGJAnimVolFX(object, material);
}

void LH3DGJAnimVolFX::Release()
{
	delete this;
}

LH3DGJAnimVolFX::LH3DGJAnimVolFX(LH3DObject* object, LH3DMaterial* material)
{
	Color = 0xffffffff;
	Specular = 0;
	Object = object;
	Material = material;
	Intensity = g_default_intensity;
	USpeed = g_default_u_speed;
	VSpeed = g_default_v_speed;
	TextureFracU = g_default_texture_frac_u;
	TextureFracV = g_default_texture_frac_v;
	U = 0.0f;
	V = 0.0f;
}

LH3DGJAnimVolFX::~LH3DGJAnimVolFX() {}

void LH3DGJAnimVolFX::SetColorSpecular(unsigned long color, unsigned long specular)
{
	Color = color;
	Specular = specular;
}

void LH3DGJAnimVolFX::AddDrawing()
{
	if (!Object->GetMesh()->GetBoundingBox().CheckRegionOnScreen(Object))
	{
		return;
	}
	if (Object->IsDisappear())
	{
		LHPoint pos = Object->matrix.GetPos();
		float   distanceSq = (pos - LH3DTech::g_camera.pos).GetNormeSq();
		if (distanceSq > Object->GetMesh()->BoundingBox.DiagonalLength * Object->scale *
		                     LH3D_GJ_ANIM_VOL_FX_DISAPPEAR_DISTANCE *
		                     (Object->GetMesh()->BoundingBox.DiagonalLength * Object->scale *
		                      LH3D_GJ_ANIM_VOL_FX_DISAPPEAR_DISTANCE))
		{
			return;
		}
	}
	LH3DRender::g_zsorter->NewZObject(this, (LH3DZSorter::DrawCallback)&LH3DGJAnimVolFX::Draw,
	                                  LH3DTech::GetValueForZSorter(Object->matrix.GetPos()), 0);
}

void LH3DGJAnimVolFX::Draw()
{
	g_vol_fx_offset_u = U;
	g_vol_fx_offset_v = V;
	g_vol_fx_texture_frac_u = TextureFracU;
	g_vol_fx_texture_frac_v = TextureFracV;
	g_vol_fx_zoom = Object->GetMesh()->BoundingBox.DiagonalLength * Intensity;
	Object->DrawVolLightGJ(Color, Specular, Material);
}

void LH3DGJAnimVolFX::Update(float delta_time)
{
	U = (float)fmod(delta_time * USpeed + U, 1.0);
	V = (float)fmod(delta_time * VSpeed + V, 1.0);
}
