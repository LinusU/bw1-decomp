// Native, non-matching implementations of the player symbol (tattoo) textures that upstream has not
// decompiled yet: OpenOnce, Open, Close and CloseOnce. LoadBMPSymbol, which converts a symbol bitmap through
// GDI, is not provided.
#include <Black/PlayerSymbol.h>

#include <stdio.h>
#include <string.h>

#include <Lionhead/LH3DLib/development/LH3DMem.h>
#include <Lionhead/LH3DLib/development/LH3DTexture.h>
#include <Lionhead/LHFile/ver3.0/LHOSFile.h>

#include <Black/Game.h>

#define PLAYER_SYMBOLS_PER_ROW           4
#define PLAYER_SYMBOL_SIZE               64
#define PLAYER_SYMBOL_PIXELS             (PLAYER_SYMBOL_SIZE * PLAYER_SYMBOL_SIZE)
#define PLAYER_SYMBOL_ATLAS_SIZE         256
#define PLAYER_SYMBOL_ATLAS_PIXELS       (PLAYER_SYMBOL_ATLAS_SIZE * PLAYER_SYMBOL_ATLAS_SIZE)
#define PLAYER_SYMBOL_MIN_FILE_SIZE      0x1000
#define PLAYER_SYMBOL_TEXTURE_FLAGS      0x41
#define PLAYER_SYMBOL_FILE_FORMAT        "\\Symbol%d.bmp"
#define PLAYER_SYMBOLS_PATH              "Data\\Textures\\PlayersSymbols.raw"
#define PLAYER_SYMBOLS_ALPHA_PATH        "Data\\Textures\\PlayersSymbolsa.raw"
#define PLAYER_SYMBOLS_CHOOSE_PATH       "Data\\Textures\\ChooseSymbol.raw"
#define PLAYER_SYMBOLS_CHOOSE_ALPHA_PATH "Data\\Textures\\ChooseSymbola.raw"
#define PLAYER_SYMBOLS_ORIGINAL_PATH     "Data\\Textures\\OriginalChooseSymbol.raw"
#define PLAYER_SYMBOLS_ORIGINAL_ALPHA_PATH "Data\\Textures\\OriginalChooseSymbola.raw"

void LoadBMPSymbol(HBITMAP__* bitmap, unsigned char* pixels);

static LH3DTexture*  OriginalSymbolTexture = NULL;
static int           OpenSymbolCount = 0;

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
	OriginalSymbolTexture = LH3DTexture::Create((void*)PLAYER_SYMBOLS_ORIGINAL_PATH, PLAYER_SYMBOL_TEXTURE_FLAGS, 0, NULL);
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
