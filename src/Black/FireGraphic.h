#ifndef BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H
#define BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H

#include <assert.h> /* For static_assert */
#include <stdint.h> /* For uint32_t */

#include <Lionhead/LH3DLib/development/LHMatrix.h> /* For struct LHMatrix */
#include <Lionhead/LH3DLib/development/LHPoint.h>  /* For struct LHPoint */

#include "GJBaseUtils.h"  /* For class GJDoubleLinkList */
#include "GJBitmap.h"     /* For class GJBitmap */
#include "PSysBase.h"     /* For struct PSysBase */
#include "PSysLightMap.h" /* For class PSysLightMap */

// Forward Declares

class Base;
class FireEffect;
class GameOSFile;
class GameThing;
struct LH3DMaterial;
struct LH3DSprite;

// The flames, steam and smoke of one burning object. Each of the three is a list of sprites that grow, move and fade
// with their age, and the burning object also lights the landscape under it.
class FireGraphic : public PSysBase
{
public:
	class SpritePos : public PSysBase
	{
	public:
		SpritePos* Previous; /* 0x14 */
		SpritePos* Next;
		LHPoint    Position;
		float      Scale;
		float      Age;
		uint8_t    Alpha;
		int        Seed;
		LHPoint    Velocity;
		float      BaseScale;

		// BW1W120 inlined BW1M119 inlined
		SpritePos(const LHPoint& position, int seed)
			: Previous(NULL), Next(NULL), Position(position), Scale(1.0f), Age(0.0f), Alpha(0xff), Seed(seed),
			  Velocity(0.0f, 0.0f, 0.0f), BaseScale(0.0f)
		{
		}

		// BW1W120 00731a90 BW1M119 01158ae0
		virtual ~SpritePos();
	};

	// BW1W120 00da0960
	static GJBitmap Bitmap;
	// BW1W120 00da09e8
	static LH3DSprite* Sprite;
	// BW1W120 00da09ec
	static LH3DMaterial* FlameMaterial;
	// BW1W120 00da09f0
	static LH3DMaterial* SteamMaterial;
	// BW1W120 00da09f4
	static LH3DMaterial* SmokeMaterial;

	PSysLightMap LightMap; /* 0x14 */
	FireEffect*  Fire;     /* 0x34 */
	float        FlameSpawn;
	int          FlamesSpawned;
	float        SteamSpawn;
	int          SteamSpawned;
	uint32_t     SteamStartTurn;
	float        SteamStartTemperature;
	float        SmokeSpawn;
	int          SmokeSpawned;
	uint32_t     SmokeStartTurn;
	LHPoint      SmokeLocalPos;
	int          SmokeFlameIndex;
	int          MaxFlames;
	float        FlameScale;
	LHMatrix     FlameMatrix; /* 0x74 */
	float        DrawScale;
	bool         FlamesStarted;
	uint32_t     LastUpdateTurn;
	float        LastFireFraction;
	uint8_t      field_0xb4;
	union {
		uint8_t Flags; /* 0xb5 */
		struct
		{
			uint8_t IsRock : 1;
			uint8_t HasFlames : 1;
			uint8_t HasSmoke : 1;
			uint8_t HasSteam : 1;
			uint8_t HasLight : 1;
		};
	};
	GJDoubleLinkList<SpritePos> FlameSprites; /* 0xb8 */
	GJDoubleLinkList<SpritePos> SteamSprites;
	GJDoubleLinkList<SpritePos> SmokeSprites;

	// Override methods

	// BW1W120 00731390 BW1M119 01153890
	virtual ~FireGraphic();

	// Constructors

	// BW1W120 007311a0 BW1M119 01153970
	FireGraphic(FireEffect* fire);

	// Non-virtual methods

	// BW1W120 00731160 BW1M119 inlined
	static FireGraphic* Create(FireEffect* fire);
	// BW1W120 00731460 BW1M119 01153770
	void SetToZero();
	// BW1W120 007314e0 BW1M119 011536a0
	void PlaySteamSound();
	// BW1W120 00731560 BW1M119 01153390
	void Update(FireEffect* fire, float dt);
	// BW1W120 007317f0 BW1M119 01153020
	void UpdateFlames(FireEffect* fire, float dt);
	// BW1W120 00731ab0 BW1M119 01152b50
	void UpdateSteam(FireEffect* fire, float dt);
	// BW1W120 00731e50 BW1M119 01152570
	void UpdateSmoke(FireEffect* fire, float dt);
	// BW1W120 007321b0 BW1M119 011524e0
	int FireGetOffsetFromAge(float age);
	// BW1W120 007321e0 BW1M119 01152460
	int SteamGetOffsetFromAge(float age);
	// BW1W120 00732200 BW1M119 011523f0
	void Draw();
	// BW1W120 00732220 BW1M119 01152110
	void DrawFlames();
	// BW1W120 007323f0 BW1M119 01151f10
	void DrawSteam();
	// BW1W120 007324e0 BW1M119 01151bc0
	void DrawSmoke();
	// BW1W120 007325d0 BW1M119 01151ad0
	void AddDrawing();
};

#endif /* BW1_DECOMP_FIRE_GRAPHIC_INCLUDED_H */
