#ifndef BW1_DECOMP_GLOW_INCLUDED_H
#define BW1_DECOMP_GLOW_INCLUDED_H

#include <stdint.h> /* For uint32_t, uint8_t */

#include "LH3DColor.h" /* For struct LH3DColor */
#include "LHPoint.h"   /* For struct LHPoint */

// Forward Declares

class LH3DObject;
struct LH3DMaterial;
struct LH3DSubMesh;
struct LHMatrix;
struct LH3DOrientSprite;
struct SubmeshName;

// The glow sprites of a citadel room: a list of positions loaded from the room's lights file, drawn as one batch of
// orient sprites.
class GlowManager
{
public:
	LH3DColor*        Colours; /* 0x0 */
	LHPoint*          Points;
	long*             Indices;
	float*            UVs;
	long              NumVertices; /* 0x10 */
	long              NumIndices;
	LH3DOrientSprite* Sprite; /* 0x18 */
	uint32_t          NumGlows;
	uint8_t*          Data;
	float             Time;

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

// One volumetric light shaft of a citadel room (the original's AEChurchLight): every edge of a sub mesh becomes a
// quad that fades out away from the light.
struct VolLight
{
	int           NumQuads; /* 0x0 */
	LHPoint       Position;
	float         Radius;
	LH3DMaterial* Material; /* 0x14 */
	int           QuadsPerBatch;
	LH3DColor*    Colours; /* 0x1c */
	LHPoint*      Points;
	long*         Indices;
	float*        UVs;
	int           NumVertices; /* 0x2c */
	int           NumIndices;
	int           NumVertexPairs;

	// Constructors

	// BW1W120 0083d740
	VolLight();
	// BW1W120 0083c8d0
	~VolLight();

	// Non-virtual methods

	// BW1W120 0083ce80
	void Build(LHMatrix* matrix, LH3DSubMesh* sub_mesh, unsigned long colour, LHPoint position, float radius);
	// BW1W120 0083d3c0
	void SetShape(float radius, LHPoint* position);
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
	void Draw();
};

#endif /* BW1_DECOMP_GLOW_INCLUDED_H */
