#include <stdint.h> /* For uint32_t */

#include "CellSize.h"

inline float GetOneEighth()
{
	return 0.125f;
}

static float OneEighth = GetOneEighth();

#include <Lionhead/LH3DLib/development/LH3DMathConstants.h>
#if defined(VERSION_BW1W120) || defined(VERSION_BW1W130)
#include <string>
#endif

// BW1W120 00da0820 BW1M119 null
static uint32_t UnusedStatic[2] = {0};

#ifndef VERSION_BW1W100

#include "SpinningSprite.h"

#include <Lionhead/LH3DLib/development/LH3DMath.h>
#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DSprite.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <mmsystem.h>

#ifdef VERSION_BW1W130
#include <P5/P5dll.h>
#include <P5/P5Bend.h>
#include "HalfLifeConstants.h"
#include "Game.h"
#include "Player.h"
#endif

SpinningSprite::SpinningSprite()
{
	StartTime = 0.0f;
	TurnLength = 1.0f;
	Texture = NULL;
#ifdef VERSION_BW1W130
	Fingers[P5_THUMB] = NULL;
	Fingers[P5_INDEX] = NULL;
	Fingers[P5_MIDDLE] = NULL;
	Fingers[P5_RING] = NULL;
	Fingers[P5_PINKY] = NULL;
#else
	Sprite = NULL;
#endif
	Material = NULL;
	Angle = 0.0f;
	Active = false;
}

SpinningSprite::~SpinningSprite()
{
	Close();
	if (Texture)
	{
		Texture->Release();
	}
#ifdef VERSION_BW1W130
	Fingers[P5_THUMB] = NULL;
	Fingers[P5_INDEX] = NULL;
	Fingers[P5_MIDDLE] = NULL;
	Fingers[P5_RING] = NULL;
	Fingers[P5_PINKY] = NULL;
#else
	Sprite = NULL;
#endif
	Material = NULL;
}

inline float SpinningSprite::GetTurns()
{
	return TurnLength == 0.0f ? 0.0f
	                          : (timeGetTime() / SPINNING_SPRITE_MILLISECONDS_PER_SECOND - StartTime) / TurnLength;
}

#ifdef VERSION_BW1W130
inline void SpinningSprite::CreateFinger(int finger)
{
	Fingers[finger] = LH3DSprite::Create(1, true);
	Fingers[finger]->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Fingers[finger]->SetMaterial(Material);
	Fingers[finger]->SetFrame(SPINNING_SPRITE_FRAME);
}

inline void SpinningSprite::ReleaseFinger(int finger)
{
	if (Fingers[finger])
	{
		Fingers[finger]->Release();
		Fingers[finger] = NULL;
	}
}
#endif

void SpinningSprite::Draw()
{
#ifdef VERSION_BW1W130
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, false);
	LH3DRender::SetMaterial(Material, 0);
#define SET_FINGER_FRAME(finger)                                                                                       \
	do                                                                                                                 \
	{                                                                                                                  \
		if (bP5ClickLevel[finger])                                                                                     \
		{                                                                                                              \
			Fingers[finger]->SetFrame(1);                                                                              \
		}                                                                                                              \
		if (!bP5ClickLevel[finger])                                                                                    \
		{                                                                                                              \
			Fingers[finger]->SetFrame(0);                                                                              \
		}                                                                                                              \
	} while (0)
	SET_FINGER_FRAME(P5_THUMB);
	SET_FINGER_FRAME(P5_INDEX);
	SET_FINGER_FRAME(P5_MIDDLE);
	SET_FINGER_FRAME(P5_RING);
	SET_FINGER_FRAME(P5_PINKY);
#undef SET_FINGER_FRAME
	CameraPosition.Set(LH3DTech::GetCameraPosition());
	CameraFocus.Set(LH3DTech::GetCameraTarget());
	float y = LHSys.screen.Height() - SPINNING_SPRITE_FINGER_MARGIN;
#define DRAW_FINGER(finger)                                                                                            \
	do                                                                                                                 \
	{                                                                                                                  \
		LHCoord screen((finger + 1) * SPINNING_SPRITE_FINGER_SPACING, y);                                              \
		LH3DTech::Get3DPointFromScreen(screen, Fingers[finger]->pos, SPINNING_SPRITE_DEPTH);                           \
		Fingers[finger]->Size = SPINNING_SPRITE_FINGER_SIZE;                                                           \
		Fingers[finger]->Draw();                                                                                       \
	} while (0)
	DRAW_FINGER(P5_THUMB);
	DRAW_FINGER(P5_INDEX);
	DRAW_FINGER(P5_MIDDLE);
	DRAW_FINGER(P5_RING);
	DRAW_FINGER(P5_PINKY);
#undef DRAW_FINGER
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	LH3DRender::SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, true);
#else
	Angle = max(SPINNING_SPRITE_MIN_TURN, GetTurns()) * TWO_PI;
	LH3DRender::SetMaterial(Material, 0);
	LH3DTech::UpdateCamera(LHPoint(0.0f, 0.0f, -SPINNING_SPRITE_DEPTH), LHPoint(0.0f, 0.0f, SPINNING_SPRITE_DEPTH));
	Sprite->SetRotation(Angle);
	Sprite->Draw();
#endif
}

void SpinningSprite::Init()
{
	if (Active)
	{
		Close();
	}
	Texture =
		LH3DTexture::Create(SPINNING_SPRITE_TEXTURE_PATH, LH3D_TEXTURE_TYPE_FILE | LH3D_TEXTURE_FLAGS_ALPHA, 0, NULL);
	Material =
		LH3DRender::CreateMaterial(LH3DMaterial::LH3D_MATERIAL_RENDER_MODE_ALPHA_TEXTURED_ALPHA_ADDITIF_NZ, Texture);
	Material->texture = Texture;
#ifdef VERSION_BW1W130
	CreateFinger(P5_THUMB);
	CreateFinger(P5_INDEX);
	CreateFinger(P5_MIDDLE);
	CreateFinger(P5_RING);
	CreateFinger(P5_PINKY);
	unsigned long colour = GGame::g_game->MyPlayer()->GetPlayerColour();
	Fingers[P5_THUMB]->colour = colour;
	Fingers[P5_INDEX]->colour = colour;
	Fingers[P5_MIDDLE]->colour = colour;
	Fingers[P5_RING]->colour = colour;
	Fingers[P5_PINKY]->colour = colour;
	Fingers[P5_THUMB]->pos.x = -2.0f;
	Fingers[P5_THUMB]->pos.y = 0.0f;
	Fingers[P5_THUMB]->pos.z = -11.0f;
	Fingers[P5_INDEX]->pos.x = -12.7f;
	Fingers[P5_INDEX]->pos.y = -9.0f;
	Fingers[P5_INDEX]->pos.z = SPINNING_SPRITE_DEPTH;
	Fingers[P5_MIDDLE]->pos.x = -12.4f;
	Fingers[P5_MIDDLE]->pos.y = -9.0f;
	Fingers[P5_MIDDLE]->pos.z = SPINNING_SPRITE_DEPTH;
	Fingers[P5_RING]->pos.x = -12.1f;
	Fingers[P5_RING]->pos.y = -9.0f;
	Fingers[P5_RING]->pos.z = SPINNING_SPRITE_DEPTH;
	Fingers[P5_PINKY]->pos.x = -11.8f;
	Fingers[P5_PINKY]->pos.y = -9.0f;
	Fingers[P5_PINKY]->pos.z = SPINNING_SPRITE_DEPTH;
#else
	Sprite = LH3DSprite::Create(1, true);
	Sprite->FramesPerRow = SPINNING_SPRITE_FRAMES_PER_ROW;
	Sprite->SetMaterial(Material);
	Sprite->SetFrame(SPINNING_SPRITE_FRAME);
	StartTime = timeGetTime() / SPINNING_SPRITE_MILLISECONDS_PER_SECOND;
	Sprite->pos.x = -10.0f;
	Sprite->pos.y = -9.0f;
	Sprite->pos.z = SPINNING_SPRITE_DEPTH;
#endif
}

void SpinningSprite::Close()
{
#ifdef VERSION_BW1W130
	ReleaseFinger(P5_THUMB);
	ReleaseFinger(P5_INDEX);
	ReleaseFinger(P5_MIDDLE);
	ReleaseFinger(P5_RING);
	ReleaseFinger(P5_PINKY);
#else
	if (Sprite)
	{
		Sprite->Release();
		Sprite = NULL;
	}
#endif
	if (Material)
	{
		Material->texture = NULL;
		Material = NULL;
	}
	if (Texture)
	{
		Texture->Release();
		Texture = NULL;
	}
}

#endif
