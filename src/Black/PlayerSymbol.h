#ifndef BW1_DECOMP_PLAYER_SYMBOL_INCLUDED_H
#define BW1_DECOMP_PLAYER_SYMBOL_INCLUDED_H

#include <re_common.h> /* For bool32_t */

// Static API only; not an instance allocation model.
class Creature;
struct PlayerProfile;

class LH3DSurfDesc;
struct LH3DTexture;

#define PLAYER_SYMBOL_COUNT           16
#define PLAYER_SYMBOL_COMPRESSED_SIZE 0x800

class PlayerSymbol
{
public:
	// BW1W120 00d19c38
	static LH3DTexture* TattooTexture;
	// BW1W120 00d19c3c
	static LH3DTexture* SymbolsTexture;
	// BW1W120 00d19c48
	static unsigned char* SymbolPixels[PLAYER_SYMBOL_COUNT];

	// BW1W120 005de5e0 BW1M119 0137b600
	static void Open();
	// BW1W120 005de860 BW1M119 0137b530
	static void CloseOnce();
	// BW1W120 005de8b0 BW1M119 0137b500
	static void Close();
	// BW1W120 005de8c0
	static void CompressSymbol(unsigned char* data, int symbol);
	// BW1W120 005de980
	static void CopySymbol(LH3DSurfDesc* destination, LH3DSurfDesc* source, int symbol, int player);
	// BW1W120 005de1e0
	static void SaveSymbols(LH3DSurfDesc* surface, char* alpha_file_name, char* colour_file_name);
	// BW1W120 005de900 BW1M119 0137b2a0
	static void UncompressBlock(LH3DSurfDesc* surface, long block, unsigned char* data);
	// BW1W120 005def00 BW1M119 0137a500
	static void CreateFinalTextureSymbols();
	// BW1W120 005e15b0 BW1M119 inlined
	static void UpdateComputerSymbol(int player_number, int symbol);
	// BW1W120 005de2f0 BW1M119 0137c120
	static void OpenOnce();
	// BW1W120 005dea60 BW1M119 0137a7f0
	static void RebuildLocalTattoo(PlayerProfile* profile, Creature* creature, int player_number,
	                               bool32_t use_tattoo_texture, char* tattoo_file_name);
};

#endif
