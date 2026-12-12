// Native definitions of statics whose storage the original linked into this unit and that upstream has not
// defined yet.
#include <Black/SpellIconInfo.h>

// BW1W120 00d9d3e8
GSpellIconInfo GSpellIconInfo::Infos[SPELL_ICON_INFO_LAST];

#include <Black/Game.h>
#include <Black/SpellSeedGraphic.h>

#include <Black/PSysInterface.h>
#include <Black/PSysProcessInfo.h>

#define SPELL_SEED_GRAPHIC_MESH_UPDATE_INTERVAL 30

extern "C" [[noreturn]] void bw1_trap_missing_function(const char* description);

// BW1W120 00d9d3d0
SpellSeedGraphic* SpellSeedGraphic::First;
// BW1W120 00d9d3d4
uint32_t SpellSeedGraphic::Count;

// BW1W120 007273a0 BW1M119 inlined
static void ProcessParticles(SpellSeedGraphic* graphic)
{
	if (graphic->InterpolateParticles && graphic->PSys != NULL)
	{
		PSysProcessInfo info;
		graphic->PSys->Process(info);
	}
}

// BW1W120 00727440 BW1M119 inlined
static void UpdateFlockMesh(SpellSeedGraphic* graphic)
{
	if (graphic->Game3dObject != NULL && graphic->SeedType == SPELL_SEED_TYPE_FLOCK_FLYING)
	{
		bw1_trap_missing_function("SpellSeedGraphic flock mesh update [BW1W120 00727440]");
	}
}

// BW1W120 00727350 BW1M119 01084060
void SpellSeedGraphic::ProcessSpellSeedGraphics()
{
	for (SpellSeedGraphic* graphic = First; graphic != NULL; graphic = graphic->next)
	{
		ProcessParticles(graphic);
	}
	if (GGame::g_game->data.GameTurn % SPELL_SEED_GRAPHIC_MESH_UPDATE_INTERVAL == 0)
	{
		for (SpellSeedGraphic* graphic = First; graphic != NULL; graphic = graphic->next)
		{
			UpdateFlockMesh(graphic);
		}
	}
}

// BW1W120 00725fe0 BW1M119 010179f0
void SpellIcon::UpdateChargingData() {}
