#ifndef BW1_DECOMP_LH3D_CT_INCLUDED_H
#define BW1_DECOMP_LH3D_CT_INCLUDED_H

#include <assert.h>    /* For static_assert */
#include <ddraw.h>     /* For DDSURFACEDESC2, IDirectDrawSurface7 */
#include <re_common.h> /* For bool32_t */
#include <stdint.h>    /* For uint32_t */

// A texture compressed into a DXT surface.
struct LH3DCT
{
	// A compressed texture as saved: its size in bytes, the description of its surface, then the surface's data.
#if defined(BW1_NATIVE)
	// The description of a surface as saved: a DDSURFACEDESC2 with Win32 field widths (0x7c bytes).
	// Native DDSURFACEDESC2 is wider (pointers are 64-bit), so the file layout is spelled out here.
	// lpSurface is a stale pointer from the saving process and is always written as zero.
	struct SurfaceDescOnDisk
	{
		uint32_t dwSize;                   /* 0x00 */
		uint32_t dwFlags;                  /* 0x04 */
		uint32_t dwHeight;                 /* 0x08 */
		uint32_t dwWidth;                  /* 0x0c */
		uint32_t dwLinearSize;             /* 0x10 (lPitch / dwLinearSize union) */
		uint32_t dwBackBufferCount;        /* 0x14 (dwBackBufferCount / dwDepth union) */
		uint32_t dwMipMapCount;            /* 0x18 */
		uint32_t dwAlphaBitDepth;          /* 0x1c */
		uint32_t dwReserved;               /* 0x20 */
		uint32_t lpSurface;                /* 0x24 */
		uint32_t ddckCKDestOverlay[2];     /* 0x28 (DDCOLORKEY: low, high) */
		uint32_t ddckCKDestBlt[2];         /* 0x30 */
		uint32_t ddckCKSrcOverlay[2];      /* 0x38 */
		uint32_t ddckCKSrcBlt[2];          /* 0x40 */
		struct
		{
			uint32_t dwSize;               /* 0x48 */
			uint32_t dwFlags;              /* 0x4c */
			uint32_t dwFourCC;             /* 0x50 */
			uint32_t dwRGBBitCount;        /* 0x54 */
			uint32_t dwRBitMask;           /* 0x58 */
			uint32_t dwGBitMask;           /* 0x5c */
			uint32_t dwBBitMask;           /* 0x60 */
			uint32_t dwRGBAlphaBitMask;    /* 0x64 */
		} ddpfPixelFormat;
		uint32_t ddsCapsCaps;              /* 0x68 (DDSCAPS2) */
		uint32_t ddsCapsCaps2;             /* 0x6c */
		uint32_t ddsCapsCaps3;             /* 0x70 */
		uint32_t ddsCapsCaps4;             /* 0x74 */
		uint32_t dwTextureStage;           /* 0x78 */
	};                                     /* 0x7c */

	// A compressed texture as saved, with 32-bit Size (see the Win32 layout above).
	struct DataOnDisk
	{
		uint32_t         Size; /* 0x0 */
		SurfaceDescOnDisk Desc; /* 0x4 */
	};
#else
	struct DataOnDisk
	{
		unsigned long  Size; /* 0x0 */
		DDSURFACEDESC2 Desc; /* 0x4 */
	};
#endif

	unsigned long        Size;    /* 0x0 */
	IDirectDrawSurface7* Surface; /* 0x4 */

	// BW1W120 00fa93b8 BW1M119 011e3d7c (LHCombined Release)
	static uint32_t g_total_mem_used;

	// BW1W120 0087f6d0 BW1M119 0115fee0 (LHCombined Release)
	static LH3DCT* Create(DataOnDisk* data, bool32_t alpha);
	// BW1W120 0087f980 BW1M119 01077a70 (LHCombined Release)
	static LH3DCT* CreateFromDisk(char* name);

	// BW1W120 0087f880 BW1M119 010d82d0 (LHCombined Release)
	void Release();
	// BW1W120 0087f8b0 BW1M119 010b4ac0 (LHCombined Release)
	DataOnDisk* CreateSavingData();
	// BW1W120 0087f950 BW1M119 010d7970 (LHCombined Release)
	void SaveOnDisk(char* name);
};
#if defined(BW1_NATIVE)
// compat/include/assert.h turns static_assert into a no-op in C++, so the on-disk sizes are checked with array typedefs.
typedef char LH3DCTSurfaceDescOnDiskSizeCheck[(sizeof(LH3DCT::SurfaceDescOnDisk) == 0x7c) ? 1 : -1];
typedef char LH3DCTDataOnDiskSizeCheck[(sizeof(LH3DCT::DataOnDisk) == 0x80) ? 1 : -1];
#else
static_assert(sizeof(LH3DCT) == 0x8, "Data type is of wrong size");
static_assert(sizeof(LH3DCT::DataOnDisk) == 0x80, "Data type is of wrong size");
#endif

#endif /* BW1_DECOMP_LH3D_CT_INCLUDED_H */
