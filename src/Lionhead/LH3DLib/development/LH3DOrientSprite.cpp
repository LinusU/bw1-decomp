#include <Lionhead/LH3DLib/development/LH3DOrientSprite.h>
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
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>
#include <math.h>
#include <re_common.h> /* For CLAMP */
#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DTechHelpers.h>

void VolLightManager::Draw()
{
	for (int i = 0; i < NumLights; i++)
	{
		Lights[i].Draw();
	}
}

#define LH3D_ORIENT_SPRITE_FLAG_UPRIGHT      0x40
#define LH3D_ORIENT_SPRITE_FLAG_USE_MATERIAL 0x80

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

LH3DOrientSprite* __fastcall LH3DOrientSprite::Create(long count, bool32_t use_material)
{
	LH3DOrientSprite* sprites = static_cast<LH3DOrientSprite*>(LH3DMem::Alloc(count * sizeof(LH3DOrientSprite)));
	for (long i = 0; i < count; i++)
	{
		LH3DOrientSprite& sprite = sprites[i];
		sprite.pos = LHPoint(0.0f, 0.0f, 0.0f);
		sprite.Size = 1.0f;
		sprite.Aspect = 1.0f;
		sprite.angle = 0.0f;
		sprite.OffsetX = 0.0f;
		sprite.OffsetY = 0.0f;
		sprite.colour = LH3DColor(0xffffffffu);
		sprite.specular = LH3DColor(0u);
		sprite.Flags = 0;
		sprite.FramesPerRow = LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW;
		if (use_material)
		{
			sprite.Flags |= LH3D_ORIENT_SPRITE_FLAG_USE_MATERIAL;
		}
	}
	return sprites;
}

void LH3DOrientSprite::Draw()
{
	if (!(Flags & LH3D_ORIENT_SPRITE_FLAG_USE_MATRIX))
	{
		reinterpret_cast<LH3DSprite*>(this)->Draw();
		return;
	}

	LH3DTech::g_local_to_clipping = matrix;
	LH3DTech::g_local_to_clipping.PostMultiply(LH3DTech::g_world_to_clipping);

	float   height = Size * Aspect;
	LHPoint corners[LH3D_SPRITE_CORNER_COUNT];
	corners[0].x = corners[3].x = -Size - OffsetX;
	corners[1].x = corners[2].x = Size - OffsetX;
	if (Flags & LH3D_ORIENT_SPRITE_FLAG_UPRIGHT)
	{
		corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0.0f;
		corners[0].y = corners[1].y = height - OffsetY;
		corners[2].y = corners[3].y = -height - OffsetY;
	}
	else
	{
		corners[0].y = corners[1].y = corners[2].y = corners[3].y = 0.0f;
		corners[0].z = corners[1].z = -height - OffsetY;
		corners[2].z = corners[3].z = height - OffsetY;
	}

	Vertex3D*      vertex = LH3DTech::g_cache_t_points;
	LHPoint*       corner = corners;
	unsigned long* clip = LH3DTech::g_cache_flags;
	uint32_t       frame = Flags & LH3D_ORIENT_SPRITE_FLAG_FRAME_MASK;
	float          frame_size = 1.0f / FramesPerRow;
	float          corner_scale = frame_size * LH3D_SPRITE_DEFAULT_FRAMES_PER_ROW;
	float          frame_u = (frame % FramesPerRow) * frame_size;
	float          frame_v = (frame / FramesPerRow) * frame_size;
	for (uint32_t i = 0; i < LH3D_SPRITE_CORNER_COUNT; i++)
	{
		TransformToClipping(vertex, corner, &LH3DTech::g_local_to_clipping);
		SetClipFlags(clip, vertex);
		if (*clip == LH3DTech::CLIP_CODE_NONE)
		{
			vertex->rhw = 1.0f / vertex->rhw;
			vertex->x = (vertex->rhw * vertex->x + 1.0f) * LH3DTech::g_info_transform.HalfRes.x;
			CLAMP(vertex->x, 0.0f, LH3DTech::g_max_screen[0]);
			vertex->y =
				LH3DTech::g_info_transform.HalfRes.y - vertex->rhw * vertex->y * LH3DTech::g_info_transform.HalfRes.y;
			CLAMP(vertex->y, 0.0f, LH3DTech::g_max_screen[1]);
			vertex->rhw = LH3DTech::g_info_transform.NearClip * vertex->rhw;
			vertex->z = 1.0f - vertex->rhw;
		}
		vertex->uv.x = utex[i] * corner_scale + frame_u;
		vertex->uv.y = vtex[i] * corner_scale + frame_v;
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
