// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet, and of the unit's functions that upstream has not recovered.
#include <Black/Intro.h>
#include <Black/PlayerSymbol.h>
#include <Lionhead/LH3DLib/development/CheveauxDeFeu.h>
#include <Lionhead/LH3DLib/development/LH3DAnim.h>
#include <Lionhead/LH3DLib/development/LH3DMaterial.h>
#include <Lionhead/LH3DLib/development/LH3DMesh.h>
#include <Lionhead/LH3DLib/development/LH3DObject.h>
#include <Lionhead/LH3DLib/development/LH3DTech.h>

// BW1W120 00d19cb4 BW1M119 null
PetitNavire* PetitNavire::Current;

// BW1W120 00d19c38
LH3DTexture* PlayerSymbol::TattooTexture;
// BW1W120 00d19c3c
LH3DTexture* PlayerSymbol::SymbolsTexture;

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

namespace
{
enum
{
	INTRO_STATE_NONE = -1,
};

// BW1W120 00d19c88
CheveauxDeFeu* IntroFireBall;
// BW1W120 00d19c8c
LH3DMaterial* IntroFireBallMaterial;
// BW1W120 00d19c98
LH3DObject* IntroHandObject;
// BW1W120 00d19c9c
LH3DMesh* IntroHandMesh;
// BW1W120 00d19ca0
LH3DAnim* IntroHandAnim;
// BW1W120 00d19ca4
PetitNavire* IntroBoat;
// BW1W120 00bf2afc
long IntroState = INTRO_STATE_NONE;
} // namespace

// BW1W120 005dfc40 BW1M119 013796a0
void Intro::ReleaseAll()
{
	if (IntroFireBall != NULL)
	{
		delete IntroFireBall;
		IntroFireBall = NULL;
	}
	if (IntroHandObject != NULL)
	{
		IntroHandObject->Release();
		IntroHandObject = NULL;
	}
	if (IntroHandMesh != NULL)
	{
		IntroHandMesh->Release();
		IntroHandMesh = NULL;
	}
	if (IntroHandAnim != NULL)
	{
		IntroHandAnim->Release();
		IntroHandAnim = NULL;
	}
	if (IntroFireBallMaterial != NULL)
	{
		delete IntroFireBallMaterial;
		IntroFireBallMaterial = NULL;
	}
	IntroBoat = NULL;
	g_b_grosse_merde = GROSSE_MERDE_OFF;
	IntroState = INTRO_STATE_NONE;
}

// Only the case without the intro hand is native so far; placing the kiddos on the intro hand traps.
// BW1W120 005dfce0 BW1M119 01091e20
void Intro::SetPosKiddos(LHPoint* pos)
{
	if (IntroHandObject != NULL && IntroBoat != NULL)
	{
		bw1_trap_missing_function("Intro::SetPosKiddos placing the kiddos on the intro hand [BW1W120 005dfce0]");
	}
}

// Only the case without a running intro is native so far; running the intro scenes traps.
// BW1W120 005df640 BW1M119 01018e00
void Intro::Process()
{
	if (IntroState != INTRO_STATE_NONE)
	{
		bw1_trap_missing_function("Intro::Process running the intro scenes [BW1W120 005df640]");
	}
}
