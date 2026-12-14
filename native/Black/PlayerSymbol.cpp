// Native, non-matching implementations of the player symbol (tattoo) textures that upstream has not
// decompiled yet: OpenOnce, Open, Close and CloseOnce. LoadBMPSymbol, which converts a symbol bitmap through
// GDI, is not provided.
#include <Black/PlayerSymbol.h>

#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LHMultiplayer/ver4.0/LHSession.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <Black/Creature.h>
#include <Black/Game.h>
#include <Black/Interface.h>
#include <Black/JCMisc.h>
#include <Black/Network.h>
#include <Black/InterfaceStatus.h>
#include <Black/Player.h>
#include <Black/PlayerProfile.h>
#include <Lionhead/LH3DLib/development/LH3DVRAMTex.h>

#define PLAYER_SYMBOL_USER_DATA_FLAG          2
#define PLAYER_SYMBOL_HALF_SIZE               (PLAYER_SYMBOL_SIZE / 2)
#define PLAYER_SYMBOL_ALPHA_BITS_MASK         0xf0
#define PLAYER_SYMBOL_NIBBLE_REPEAT           0x1111
#define PLAYER_SYMBOLS_PER_ROW                4
#define PLAYER_SYMBOL_SIZE                    64
#define PLAYER_SYMBOL_PIXELS                  (PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE)
#define PLAYER_SYMBOL_ATLAS_SIZE              256
#define PLAYER_SYMBOL_ATLAS_PIXELS            (PLAYER_SYMBOL_ATLAS_SIZE * PLAYER_SYMBOL_ATLAS_SIZE)
#define PLAYER_SYMBOL_MIN_FILE_SIZE           0x1000
#define PLAYER_SYMBOL_TEXTURE_FLAGS           0x41
#define PLAYER_SYMBOL_FILE_FORMAT             "\\Symbol%d.bmp"
#define PLAYER_SYMBOLS_PATH                   "Data\\Textures\\PlayersSymbols.raw"
#define PLAYER_SYMBOLS_ALPHA_PATH             "Data\\Textures\\PlayersSymbolsa.raw"
#define PLAYER_SYMBOLS_CHOOSE_PATH            "Data\\Textures\\ChooseSymbol.raw"
#define PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH      "Data\\Textures\\ChooseSymbola.raw"
#define PLAYER_SYMBOLS_ORIGINAL_PATH          "Data\\Textures\\OriginalChooseSymbol.raw"
#define PLAYER_SYMBOLS_ORIGINAL_ALPHA_PATH    "Data\\Textures\\OriginalChooseSymbola.raw"
#define PLAYER_SYMBOL_ALPHA_SHIFT             12
#define PLAYER_SYMBOL_BYTE_NIBBLE_REPEAT      0x11
#define PLAYER_SYMBOL_COMPUTER_FILE_COUNT     3
#define PLAYER_SYMBOL_COMPUTER_HALF_SIZE      (PLAYER_SYMBOL_SIZE / 2)
#define PLAYER_SYMBOL_TEMP_PATH_LENGTH        0xef
#define PLAYER_SYMBOL_USER_LOGO_FILE          "userlogo.raw"
#define PLAYER_SYMBOL_PROFILE_SYMBOL_BYTES    0x800
#define PLAYER_SYMBOL_PROFILE_ALLOCATION_LINE 158
#define PLAYER_SYMBOL_PLAYER_COUNT            8
#define PLAYER_SYMBOL_LAND_TWO_NUMBER         3
#define PLAYER_SYMBOL_LAND_FOUR_NUMBER        5
#define PLAYER_SYMBOL_SECOND_PLAYER           1
#define PLAYER_SYMBOL_EMPTY_BYTE              0xff
#define PLAYER_SYMBOL_TATTOO_DATA_OFFSETS_START 8
#define PLAYER_SYMBOL_TATTOO_DATA_USED_OFFSET   5

static const char* const ComputerSymbolFiles[PLAYER_SYMBOL_COMPUTER_FILE_COUNT] = {
	"Data\\Textures\\Lethis.cps",
	"Data\\Textures\\Kazarr.cps",
	"Data\\Textures\\nemesis.cps",
};
static const char* const ComputerSymbolLowResFiles[PLAYER_SYMBOL_COMPUTER_FILE_COUNT] = {
	"Data\\Textures\\LethisL.cps",
	"Data\\Textures\\KazarrL.cps",
	"Data\\Textures\\nemesisL.cps",
};

void LoadBMPSymbol(HBITMAP__* bitmap, unsigned char* pixels);

static LH3DTexture* OriginalSymbolTexture = NULL;
static int          OpenSymbolCount = 0;

static void* AllocZeroed(long size)
{
	void* data = LH3DMem::Alloc(size);
	if (data != NULL)
		memset(data, 0, size);
	return data;
}

static void SaveZeroedFile(char* path, long size)
{
	void* data = AllocZeroed(size);
	LHSaveData(path, data, size, NULL);
	LH3DMem::Free(data);
}

unsigned char* PlayerSymbol::SymbolPixels[PLAYER_SYMBOL_COUNT];

// BW1W120 005de8c0
void PlayerSymbol::CompressSymbol(unsigned char* data, int symbol)
{
	unsigned char* source = SymbolPixels[symbol];
	if (source == NULL)
		return;
	for (int i = 0; i < PLAYER_SYMBOL_COMPRESSED_SIZE; i++)
	{
		*data++ = (source[1] & 0xf0) | (source[0] >> 4);
		source += 2;
	}
}

// BW1W120 005de2f0 BW1M119 0137c120
void PlayerSymbol::OpenOnce()
{
	if (SymbolsTexture != NULL)
		return;
	SaveZeroedFile(PLAYER_SYMBOLS_PATH, PLAYER_SYMBOL_ATLAS_PIXELS * 3);
	SaveZeroedFile(PLAYER_SYMBOLS_ALPHA_PATH, PLAYER_SYMBOL_ATLAS_PIXELS);

	void* colour = AllocZeroed(PLAYER_SYMBOL_ATLAS_PIXELS * 3);
	LHLoadData(PLAYER_SYMBOLS_ORIGINAL_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
	LHSaveData(PLAYER_SYMBOLS_CHOOSE_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
	LH3DMem::Free(colour);

	void* alpha = AllocZeroed(PLAYER_SYMBOL_ATLAS_PIXELS);
	LHLoadData(PLAYER_SYMBOLS_ORIGINAL_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
	LHSaveData(PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
	LH3DMem::Free(alpha);

	OpenSymbolCount = 0;
	SymbolsTexture = LH3DTexture::Create((void*)PLAYER_SYMBOLS_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
	TattooTexture = LH3DTexture::Create((void*)PLAYER_SYMBOLS_CHOOSE_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
	OriginalSymbolTexture =
		LH3DTexture::Create((void*)PLAYER_SYMBOLS_ORIGINAL_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
	Open();
}

// BW1W120 005de5e0 BW1M119 0137b600
void PlayerSymbol::Open()
{
	Close();
	OpenSymbolCount = 0;
	for (int symbol = 0; symbol < PLAYER_SYMBOL_COUNT; symbol++)
	{
		char path[MAX_PATH];
		char file[MAX_PATH];
		GGame::g_game->path_creator.GetCurrentUserPath(path);
		sprintf(file, PLAYER_SYMBOL_FILE_FORMAT, symbol + 1);
		strcat(path, file);

		uint32_t length;
		if (LHFileLength(path, &length) != LH_FILE_RESULT_OK || length < PLAYER_SYMBOL_MIN_FILE_SIZE)
			continue;
		HBITMAP bitmap = (HBITMAP)LoadImageA(NULL, path, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
		if (bitmap == NULL)
			continue;
		if (SymbolPixels[symbol] == NULL)
			SymbolPixels[symbol] = (unsigned char*)AllocZeroed(length);
		LoadBMPSymbol(bitmap, SymbolPixels[symbol]);
		DeleteObject(bitmap);

		int left = (symbol % PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;
		int top = (symbol / PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;

		unsigned char* alpha = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS);
		LHLoadData(PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
		unsigned char* source = SymbolPixels[symbol];
		for (int row = 0; row < PLAYER_SYMBOL_SIZE; row++)
		{
			for (int column = 0; column < PLAYER_SYMBOL_SIZE; column++)
				alpha[(top + row) * PLAYER_SYMBOL_ATLAS_SIZE + left + column] = *source++;
		}
		LHSaveData(PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
		LH3DMem::Free(alpha);

		unsigned char* colour = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS * 3);
		LHLoadData(PLAYER_SYMBOLS_CHOOSE_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
		source = SymbolPixels[symbol];
		for (int row = 0; row < PLAYER_SYMBOL_SIZE; row++)
		{
			unsigned char* destination = colour + ((top + row) * PLAYER_SYMBOL_ATLAS_SIZE + left) * 3;
			for (int column = 0; column < PLAYER_SYMBOL_SIZE; column++)
			{
				destination[0] = *source;
				destination[1] = *source;
				destination[2] = *source;
				destination += 3;
				source++;
			}
		}
		LHSaveData(PLAYER_SYMBOLS_CHOOSE_PATH, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
		LH3DMem::Free(colour);
		OpenSymbolCount++;
	}
}

// BW1W120 005de8b0 BW1M119 0137b500
void PlayerSymbol::Close() {}

// BW1W120 005de860 BW1M119 0137b530
void PlayerSymbol::CloseOnce()
{
	if (SymbolsTexture != NULL)
	{
		SymbolsTexture->Release();
		SymbolsTexture = NULL;
	}
	if (TattooTexture != NULL)
	{
		TattooTexture->Release();
		TattooTexture = NULL;
	}
	if (OriginalSymbolTexture != NULL)
	{
		OriginalSymbolTexture->Release();
		OriginalSymbolTexture = NULL;
	}
}

// BW1W120 005de900 BW1M119 0137b2a0
void PlayerSymbol::UncompressBlock(LH3DSurfDesc* surface, long block, unsigned char* data)
{
	uint16_t* pixels = (uint16_t*)surface->Surface;
	int       row = (block / PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;
	int       column = (block % PLAYER_SYMBOLS_PER_ROW) * PLAYER_SYMBOL_SIZE;
	for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
	{
		uint16_t* dest = pixels + (row + y) * PLAYER_SYMBOL_ATLAS_SIZE + column;
		for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
		{
			unsigned int level;
			if (x & 1)
			{
				level = *data++ >> 4;
			}
			else
			{
				level = *data & 0xf;
			}
			dest[x] = (uint16_t)(level * PLAYER_SYMBOL_NIBBLE_REPEAT);
		}
	}
}

// BW1W120 005de980
void PlayerSymbol::CopySymbol(LH3DSurfDesc* destination, LH3DSurfDesc* source, int symbol, int player)
{
	int       size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_HALF_SIZE : PLAYER_SYMBOL_SIZE;
	int       sourceStride = source->Pitch / 2;
	int       destinationStride = destination->Pitch / 2;
	uint16_t* from = (uint16_t*)source->Surface + (symbol / PLAYER_SYMBOLS_PER_ROW) * size * sourceStride +
	                 (symbol % PLAYER_SYMBOLS_PER_ROW) * size;
	uint16_t* to = (uint16_t*)destination->Surface + (player / PLAYER_SYMBOLS_PER_ROW) * size * destinationStride +
	               (player % PLAYER_SYMBOLS_PER_ROW) * size;
	for (int y = 0; y < size; y++)
	{
		for (int x = 0; x < size; x++)
			to[x] = from[x];
		from += sourceStride;
		to += destinationStride;
	}
}

// BW1W120 005de1e0
void PlayerSymbol::SaveSymbols(LH3DSurfDesc* surface, char* alpha_file_name, char* colour_file_name)
{
	if (colour_file_name == NULL)
		return;
	int            shift = LH3DTexture::g_b_use_low_res != 0;
	int            stride = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_ATLAS_SIZE / 2 : PLAYER_SYMBOL_ATLAS_SIZE;
	unsigned char* alpha = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS);
	unsigned char* colour = (unsigned char*)LH3DMem::Alloc(PLAYER_SYMBOL_ATLAS_PIXELS * 3);
	unsigned char* out = colour;
	for (int y = 0; y < PLAYER_SYMBOL_ATLAS_SIZE; y++)
	{
		for (int x = 0; x < PLAYER_SYMBOL_ATLAS_SIZE; x++)
		{
			uint16_t pixel = ((uint16_t*)surface->Surface)[(y >> shift) * stride + (x >> shift)];
			*alpha++ = (pixel >> 8) & PLAYER_SYMBOL_ALPHA_BITS_MASK;
			out[0] = (pixel >> 4) & PLAYER_SYMBOL_ALPHA_BITS_MASK;
			out[1] = pixel & PLAYER_SYMBOL_ALPHA_BITS_MASK;
			out[2] = (pixel << 4) & 0xff;
			out += 3;
		}
	}
	alpha -= PLAYER_SYMBOL_ATLAS_PIXELS;
	LHSaveData(alpha_file_name, alpha, PLAYER_SYMBOL_ATLAS_PIXELS, NULL);
	LHSaveData(colour_file_name, colour, PLAYER_SYMBOL_ATLAS_PIXELS * 3, NULL);
	LH3DMem::Free(alpha);
	LH3DMem::Free(colour);
}

// Writes the player's symbol, always as 64 by 64 levels of alpha, followed by the name of the profile it belongs to.
// BW1W120 005dea60 BW1M119 0137a7f0
static void WriteTattooFile(char* file_name, PlayerProfile* profile, LH3DSurfDesc* symbols, int player_number)
{
	FILE* file = fopen(file_name, "wb");
	if (file == NULL)
	{
		return;
	}
	int       size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_HALF_SIZE : PLAYER_SYMBOL_SIZE;
	int       stride = symbols->Pitch / 2;
	uint16_t* slot = (uint16_t*)symbols->Surface + (player_number / PLAYER_SYMBOLS_PER_ROW) * size * stride +
	                 (player_number % PLAYER_SYMBOLS_PER_ROW) * size;
	for (int y = 0; y < PLAYER_SYMBOL_SIZE; y++)
	{
		for (int x = 0; x < PLAYER_SYMBOL_SIZE; x++)
		{
			uint16_t pixel = slot[(y * size / PLAYER_SYMBOL_SIZE) * stride + x * size / PLAYER_SYMBOL_SIZE];
			uint8_t  alpha = (pixel >> PLAYER_SYMBOL_ALPHA_SHIFT) * PLAYER_SYMBOL_BYTE_NIBBLE_REPEAT;
			fwrite(&alpha, 1, 1, file);
		}
	}
	fwrite(profile->CurrentProfile, 1, sizeof(profile->CurrentProfile), file);
	fclose(file);
}

// BW1W120 005dea60 BW1M119 0137a7f0
void PlayerSymbol::RebuildLocalTattoo(PlayerProfile* profile, Creature* creature, int player_number,
                                      bool32_t use_tattoo_texture, char* tattoo_file_name)
{
	LH3DTexture* tattoo = use_tattoo_texture ? TattooTexture : OriginalSymbolTexture;
	LH3DSurfDesc tattooSurface;
	LH3DSurfDesc symbolsSurface;
	tattoo->Lock(&tattooSurface);
	if (profile != NULL && tattooSurface.Surface != NULL)
	{
		if (SymbolsTexture->Lock(&symbolsSurface) && symbolsSurface.Surface != NULL)
		{
			if (profile->UserDataFlags & PLAYER_SYMBOL_USER_DATA_FLAG)
			{
				UncompressBlock(&symbolsSurface, player_number, (unsigned char*)profile + sizeof(PlayerProfile));
			}
			else
			{
				CopySymbol(&symbolsSurface, &tattooSurface, profile->PlayerSymbol, player_number);
			}
			if (GGame::g_game->Initialised && GGame::g_game->IsMultiplayerGame())
			{
				BW1_UNIMPLEMENTED("PlayerSymbol::RebuildLocalTattoo for a multiplayer user logo");
			}
			if (tattoo_file_name != NULL)
			{
				WriteTattooFile(tattoo_file_name, profile, &symbolsSurface, player_number);
			}
			SaveSymbols(&symbolsSurface, PLAYER_SYMBOLS_ALPHA_PATH, PLAYER_SYMBOLS_PATH);
			if (SymbolsTexture->VRAMTex != NULL)
			{
				LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
				SymbolsTexture->YouLostYourVRAM();
				vram->Texture = NULL;
			}
		}
		SymbolsTexture->Unlock();
	}
	if (creature != NULL && tattooSurface.Surface != NULL && creature->TattooData != NULL)
	{
		unsigned char* tattoo_data = (unsigned char*)creature->TattooData;
		uint32_t*      offsets = (uint32_t*)(tattoo_data + PLAYER_SYMBOL_TATTOO_DATA_OFFSETS_START);
		for (int slot = 0; slot < GTATTOO_SLOT_COUNT; slot++)
		{
			const TattooInfo& info = creature->Tattoos[slot];
			if (info.Slot >= GTATTOO_SLOT_COUNT)
			{
				continue;
			}
			if (tattoo_data[PLAYER_SYMBOL_TATTOO_DATA_USED_OFFSET] & (1 << slot))
			{
				GTattoo::AddCompressTattoo(player_number, slot, tattoo_data + offsets[slot]);
			}
			else
			{
				GTattoo::AddDefaultTattoo(player_number, info.Type, slot, &tattooSurface);
			}
		}
	}
	tattoo->Unlock();
}

// Draws one of the computer tribes' symbols, saved as a square of 4-bit alpha levels, into the player's slot.
// BW1W120 005e1440 BW1M119 01377440
static void CopyBlockComputerSymbol(LH3DSurfDesc* surface, int symbol, int player)
{
	if (symbol < 0)
	{
		symbol = 0;
	}
	else if (symbol > PLAYER_SYMBOL_COMPUTER_FILE_COUNT - 1)
	{
		symbol = PLAYER_SYMBOL_COMPUTER_FILE_COUNT - 1;
	}
	const char*  path = LH3DTexture::g_b_use_low_res ? ComputerSymbolLowResFiles[symbol] : ComputerSymbolFiles[symbol];
	unsigned int length;
	if (LHFileLength(path, &length) != LH_OK)
	{
		return;
	}
	unsigned char* data = (unsigned char*)AllocZeroed(length);
	LHLoadData((char*)path, data, length, NULL);
	int            size = LH3DTexture::g_b_use_low_res ? PLAYER_SYMBOL_COMPUTER_HALF_SIZE : PLAYER_SYMBOL_SIZE;
	int            stride = surface->Pitch / 2;
	uint16_t*      slot = (uint16_t*)surface->Surface + (player / PLAYER_SYMBOLS_PER_ROW) * size * stride +
	                      (player % PLAYER_SYMBOLS_PER_ROW) * size;
	unsigned char* source = data;
	for (int y = 0; y < size; y++)
	{
		for (int x = 0; x < size; x++)
		{
			slot[x] = (uint16_t)((*source++ >> 4) * PLAYER_SYMBOL_NIBBLE_REPEAT);
		}
		slot += stride;
	}
	if (data != NULL)
	{
		LH3DMem::Free(data);
	}
}

// BW1W120 005e15b0 BW1M119 inlined
void PlayerSymbol::UpdateComputerSymbol(int player_number, int symbol)
{
	LH3DSurfDesc surface;
	if (SymbolsTexture->Lock(&surface) && surface.Surface != NULL)
	{
		CopyBlockComputerSymbol(&surface, symbol, player_number);
		SaveSymbols(&surface, PLAYER_SYMBOLS_ALPHA_PATH, PLAYER_SYMBOLS_PATH);
		if (SymbolsTexture->VRAMTex != NULL)
		{
			LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
			SymbolsTexture->YouLostYourVRAM();
			vram->Texture = NULL;
		}
	}
	SymbolsTexture->Unlock();
}

// Rebuilds the symbol atlas from every player's tattoo, once all the players are known.
// BW1W120 005def00 BW1M119 0137a500
void PlayerSymbol::CreateFinalTextureSymbols()
{
	char tattoo_path[MAX_PATH];
	GetTempPathA(PLAYER_SYMBOL_TEMP_PATH_LENGTH, tattoo_path);
	strcat(tattoo_path, PLAYER_SYMBOL_USER_LOGO_FILE);

	for (unsigned int player_number = 0; player_number < PLAYER_SYMBOL_PLAYER_COUNT; player_number++)
	{
		GPlayer* player = GGame::g_game->GetPlayer(player_number);
		if (player != NULL && player->type == PLAYER_TYPE_COMPUTER)
		{
			int symbol = (int)player_number - 1;
			if (GGame::g_game->LandNumber == PLAYER_SYMBOL_LAND_TWO_NUMBER &&
			    player_number == PLAYER_SYMBOL_SECOND_PLAYER)
			{
				symbol = player_number;
			}
			if (GGame::g_game->LandNumber == PLAYER_SYMBOL_LAND_FOUR_NUMBER &&
			    player_number == PLAYER_SYMBOL_SECOND_PLAYER)
			{
				symbol = 2;
			}
			UpdateComputerSymbol(player_number, symbol);
			continue;
		}
		GInterfaceStatus* status = player != NULL ? player->GetLeaderInterfaceStatus() : NULL;
		if (status == NULL)
		{
			continue;
		}
		PlayerProfile* profile = NULL;
		if (GGame::g_game->network.session != NULL)
		{
			profile = (PlayerProfile*)GGame::g_game->network.session->GetUserData(status->GetInterface()->player);
		}
		PlayerProfile* local_profile = NULL;
		if (player_number == GGame::g_game->MyPlayer()->GetPlayerNumber() &&
		    status == GGame::g_game->MyInterfaceStatus())
		{
			RebuildLocalTattoo(&PlayerProfile::Profile, NULL, GGame::g_game->MyPlayer()->GetPlayerNumber(), true, NULL);
			local_profile = (PlayerProfile*)NEW(PLAYER_SYMBOL_PROFILE_ALLOCATION_LINE)
				uint8_t[sizeof(PlayerProfile) + PLAYER_SYMBOL_PROFILE_SYMBOL_BYTES];
			memcpy(local_profile, &PlayerProfile::Profile, sizeof(PlayerProfile));
			local_profile->UserDataFlags = 0;
			uint32_t local_symbol = PlayerProfile::Profile.PlayerSymbol;
			if (PlayerSymbol::SymbolPixels[local_symbol] != NULL)
			{
				local_profile->UserDataFlags = PLAYER_SYMBOL_USER_DATA_FLAG;
				unsigned char* symbol_data = (unsigned char*)local_profile + sizeof(PlayerProfile);
				memset(symbol_data, PLAYER_SYMBOL_EMPTY_BYTE, PLAYER_SYMBOL_PROFILE_SYMBOL_BYTES);
				CompressSymbol(symbol_data, local_symbol);
			}
			profile = local_profile;
		}
		if (profile != NULL)
		{
			Creature* creature = player->creature.Get();
			bool      is_local_leader = status == GGame::g_game->MyInterfaceStatus();
			RebuildLocalTattoo(profile, creature, player_number, false, is_local_leader ? tattoo_path : NULL);
		}
		delete[] (uint8_t*)local_profile;
	}
	LH3DVRAMTex* vram = SymbolsTexture->VRAMTex;
	if (vram != NULL)
	{
		SymbolsTexture->YouLostYourVRAM();
		vram->Texture = NULL;
	}
}
