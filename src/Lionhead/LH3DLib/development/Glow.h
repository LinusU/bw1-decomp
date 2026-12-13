#ifndef BW1_DECOMP_GLOW_INCLUDED_H
#define BW1_DECOMP_GLOW_INCLUDED_H

#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint */

// Forward Declares

class LH3DObject;
struct LH3DMaterial;
struct LH3DOrientSprite;
struct SubmeshName;

// The glow sprites of a citadel room: a list of positions loaded from the room's lights file, drawn as one batch of
// orient sprites.
class GlowManager
{
public:
	LH3DColor**       Colours; /* 0x0 */
	LHPoint**         Points;
	long**            Indices;
	float**           UVs;
	uint8_t           field_0x10[0x8];
	LH3DOrientSprite* Sprite; /* 0x18 */
	uint32_t          NumGlows;
	uint8_t*          Data;
	uint32_t          field_0x24;

	// Constructors

	// BW1W120 0083d750
	GlowManager();
	// BW1W120 0083d7b0
	~GlowManager();

	// Non-virtual methods

	// BW1W120 0083d7d0
	void Load(char* file_name);
	// BW1W120 0083d8d0
	void Draw(LH3DObject* object, float scale, bool volumetric);
	// BW1W120 0083d860 BW1M119 010cec40 (LHCombined Release)
	void DrawGlowAtPoint(LHPoint& point, LH3DColor& colour, float size);
	// BW1W120 0083dfe0 BW1M119 010cdc10 (LHCombined Release)
	void DrawWhiteGlow(LHPoint start, LHPoint end, float start_height, float end_height, float start_radius,
	                   float end_radius, unsigned long colour);
};

// One volumetric light shaft of a citadel room (the original's AEChurchLight).
struct VolLight
{
	uint32_t      field_0x0[5];
	LH3DMaterial* Material; /* 0x14 */
	uint32_t      field_0x18;
	void*         Buffers[4]; /* 0x1c */
	uint32_t      field_0x2c[3];

	// BW1W120 0083d4b0
	void Draw();
};

// The light shafts of a citadel room, one per flagged sub mesh of its mesh.
class VolLightManager
{
public:
	int       NumLights;
	VolLight* Lights;

	// Non-virtual methods

	// BW1W120 0083d520
	void Init(LH3DObject* object, float scale);
	// BW1W120 0083ce80
	void BuildLight(SubmeshName& sub_mesh, float scale);
	void Draw();
};

#endif /* BW1_DECOMP_GLOW_INCLUDED_H */
