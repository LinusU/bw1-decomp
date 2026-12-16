#include "LH3DCT.h"

#include <stdio.h>  /* For sprintf */
#include <stdlib.h> /* For malloc */
#include <string.h> /* For memset, memcpy */

#include "LH3DMem.h"     /* For struct LH3DMem */
#include "LH3DTech.h"    /* For Report3D */
#include "LH3DTexture.h" /* For GLock, LH3DTexture */

#include <Lionhead/LHFile/ver3.0/LHOSFile.h> /* For LHFileLength, LHLoadData, LHSaveData */
#include <Lionhead/LHLib/ver5.0/LHSystem.h>  /* For struct LHSys */

#define LH3D_CT_DESC_FLAGS   (DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT)
#define LH3D_CT_LOW_RES_SIZE 128
#define LH3D_CT_SIZE         256
#define LH3D_CT_BLANK_BYTE   0xff
#define LH3D_CT_CAPS         (DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY)

#if defined(BW1_NATIVE)
#define LH3D_CT_DESC_DISK_SIZE 124 /* sizeof(DDSURFACEDESC2) with Win32 field widths */

// Converts a saved surface description into the native structure. lpSurface is stale, so it is left null.
static void LH3DCTDescFromDisk(const LH3DCT::SurfaceDescOnDisk& disk, DDSURFACEDESC2* desc)
{
	memset(desc, 0, sizeof(*desc));
	desc->dwSize = sizeof(*desc);
	desc->dwFlags = disk.dwFlags;
	desc->dwHeight = disk.dwHeight;
	desc->dwWidth = disk.dwWidth;
	desc->dwLinearSize = disk.dwLinearSize;
	desc->dwBackBufferCount = disk.dwBackBufferCount;
	desc->dwMipMapCount = disk.dwMipMapCount;
	desc->dwAlphaBitDepth = disk.dwAlphaBitDepth;
	desc->dwReserved = disk.dwReserved;
	desc->lpSurface = NULL;
	desc->ddckCKDestOverlay.dwColorSpaceLowValue = disk.ddckCKDestOverlay[0];
	desc->ddckCKDestOverlay.dwColorSpaceHighValue = disk.ddckCKDestOverlay[1];
	desc->ddckCKDestBlt.dwColorSpaceLowValue = disk.ddckCKDestBlt[0];
	desc->ddckCKDestBlt.dwColorSpaceHighValue = disk.ddckCKDestBlt[1];
	desc->ddckCKSrcOverlay.dwColorSpaceLowValue = disk.ddckCKSrcOverlay[0];
	desc->ddckCKSrcOverlay.dwColorSpaceHighValue = disk.ddckCKSrcOverlay[1];
	desc->ddckCKSrcBlt.dwColorSpaceLowValue = disk.ddckCKSrcBlt[0];
	desc->ddckCKSrcBlt.dwColorSpaceHighValue = disk.ddckCKSrcBlt[1];
	desc->ddpfPixelFormat.dwSize = disk.ddpfPixelFormat.dwSize;
	desc->ddpfPixelFormat.dwFlags = disk.ddpfPixelFormat.dwFlags;
	desc->ddpfPixelFormat.dwFourCC = disk.ddpfPixelFormat.dwFourCC;
	desc->ddpfPixelFormat.dwRGBBitCount = disk.ddpfPixelFormat.dwRGBBitCount;
	desc->ddpfPixelFormat.dwRBitMask = disk.ddpfPixelFormat.dwRBitMask;
	desc->ddpfPixelFormat.dwGBitMask = disk.ddpfPixelFormat.dwGBitMask;
	desc->ddpfPixelFormat.dwBBitMask = disk.ddpfPixelFormat.dwBBitMask;
	desc->ddpfPixelFormat.dwRGBAlphaBitMask = disk.ddpfPixelFormat.dwRGBAlphaBitMask;
	desc->ddsCaps.dwCaps = disk.ddsCapsCaps;
	desc->ddsCaps.dwCaps2 = disk.ddsCapsCaps2;
	desc->ddsCaps.dwCaps3 = disk.ddsCapsCaps3;
	desc->ddsCaps.dwCaps4 = disk.ddsCapsCaps4;
	desc->dwTextureStage = disk.dwTextureStage;
}

// Converts a native surface description into the saved structure, always with the Win32 dwSize.
static void LH3DCTDescToDisk(const DDSURFACEDESC2& desc, LH3DCT::SurfaceDescOnDisk* disk)
{
	memset(disk, 0, sizeof(*disk));
	disk->dwSize = LH3D_CT_DESC_DISK_SIZE;
	disk->dwFlags = desc.dwFlags;
	disk->dwHeight = desc.dwHeight;
	disk->dwWidth = desc.dwWidth;
	disk->dwLinearSize = desc.dwLinearSize;
	disk->dwBackBufferCount = desc.dwBackBufferCount;
	disk->dwMipMapCount = desc.dwMipMapCount;
	disk->dwAlphaBitDepth = desc.dwAlphaBitDepth;
	disk->dwReserved = desc.dwReserved;
	disk->lpSurface = 0;
	disk->ddckCKDestOverlay[0] = desc.ddckCKDestOverlay.dwColorSpaceLowValue;
	disk->ddckCKDestOverlay[1] = desc.ddckCKDestOverlay.dwColorSpaceHighValue;
	disk->ddckCKDestBlt[0] = desc.ddckCKDestBlt.dwColorSpaceLowValue;
	disk->ddckCKDestBlt[1] = desc.ddckCKDestBlt.dwColorSpaceHighValue;
	disk->ddckCKSrcOverlay[0] = desc.ddckCKSrcOverlay.dwColorSpaceLowValue;
	disk->ddckCKSrcOverlay[1] = desc.ddckCKSrcOverlay.dwColorSpaceHighValue;
	disk->ddckCKSrcBlt[0] = desc.ddckCKSrcBlt.dwColorSpaceLowValue;
	disk->ddckCKSrcBlt[1] = desc.ddckCKSrcBlt.dwColorSpaceHighValue;
	disk->ddpfPixelFormat.dwSize = desc.ddpfPixelFormat.dwSize;
	disk->ddpfPixelFormat.dwFlags = desc.ddpfPixelFormat.dwFlags;
	disk->ddpfPixelFormat.dwFourCC = desc.ddpfPixelFormat.dwFourCC;
	disk->ddpfPixelFormat.dwRGBBitCount = desc.ddpfPixelFormat.dwRGBBitCount;
	disk->ddpfPixelFormat.dwRBitMask = desc.ddpfPixelFormat.dwRBitMask;
	disk->ddpfPixelFormat.dwGBitMask = desc.ddpfPixelFormat.dwGBitMask;
	disk->ddpfPixelFormat.dwBBitMask = desc.ddpfPixelFormat.dwBBitMask;
	disk->ddpfPixelFormat.dwRGBAlphaBitMask = desc.ddpfPixelFormat.dwRGBAlphaBitMask;
	disk->ddsCapsCaps = desc.ddsCaps.dwCaps;
	disk->ddsCapsCaps2 = desc.ddsCaps.dwCaps2;
	disk->ddsCapsCaps3 = desc.ddsCaps.dwCaps3;
	disk->ddsCapsCaps4 = desc.ddsCaps.dwCaps4;
	disk->dwTextureStage = desc.dwTextureStage;
}
#endif

uint32_t LH3DCT::g_total_mem_used;

LH3DCT* LH3DCT::Create(DataOnDisk* data, bool32_t alpha)
{
	LH3DCT*        ct = (LH3DCT*)LH3DMem::AllocClear(sizeof(LH3DCT));
	DDSURFACEDESC2 desc;
	if (data != NULL)
	{
#if defined(BW1_NATIVE)
		LH3DCTDescFromDisk(data->Desc, &desc);
#else
		memcpy(&desc, &data->Desc, sizeof(desc));
#endif
		desc.dwFlags = LH3D_CT_DESC_FLAGS;
		desc.ddsCaps.dwCaps = LH3D_CT_CAPS;
		Report3D("SIZE = %d, %d\n", desc.dwWidth, desc.dwHeight);
	}
	else
	{
		uint32_t width;
		uint32_t height;
		if (LH3DTexture::g_b_use_low_res)
		{
			height = width = LH3D_CT_LOW_RES_SIZE;
		}
		else
		{
			height = width = LH3D_CT_SIZE;
		}
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		desc.dwFlags = LH3D_CT_DESC_FLAGS;
		desc.dwWidth = width;
		desc.dwHeight = height;
		desc.ddsCaps.dwCaps = LH3D_CT_CAPS;
		memset(&desc.ddpfPixelFormat, 0, sizeof(desc.ddpfPixelFormat));
		desc.ddpfPixelFormat.dwSize = sizeof(desc.ddpfPixelFormat);
		desc.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
		desc.ddpfPixelFormat.dwFourCC = alpha ? MAKEFOURCC('D', 'X', 'T', '3') : MAKEFOURCC('D', 'X', 'T', '1');
	}
	LHSys::TheSystem.screen.PDirectDraw->CreateSurface(&desc, &ct->Surface, NULL);
	if (ct->Surface != NULL)
	{
		memset(&desc, 0, sizeof(desc));
		desc.dwSize = sizeof(desc);
		GLock(ct->Surface, NULL, &desc, DDLOCK_WAIT, NULL);
		ct->Size = desc.dwLinearSize;
		if (desc.lpSurface != NULL)
		{
			if (data != NULL)
			{
				memcpy(desc.lpSurface, (uint8_t*)data + sizeof(DataOnDisk), desc.dwLinearSize);
			}
			else
			{
				memset(desc.lpSurface, LH3D_CT_BLANK_BYTE, desc.dwLinearSize);
			}
		}
		ct->Surface->Unlock(NULL);
	}
	g_total_mem_used += ct->Size;
	return ct;
}

void LH3DCT::Release()
{
	if (Surface != NULL)
	{
		Surface->Release();
		Surface = NULL;
	}
	g_total_mem_used -= Size;
	LH3DMem::Free(this);
}

LH3DCT::DataOnDisk* LH3DCT::CreateSavingData()
{
	DDSURFACEDESC2 desc;
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	GLock(Surface, NULL, &desc, DDLOCK_WAIT, NULL);
	unsigned long size = desc.dwLinearSize + sizeof(DataOnDisk);
	DataOnDisk*   data = (DataOnDisk*)malloc(size);
	if (desc.dwLinearSize != 0)
	{
		data->Size = size;
#if defined(BW1_NATIVE)
		LH3DCTDescToDisk(desc, &data->Desc);
#else
		memcpy(&data->Desc, &desc, sizeof(desc));
#endif
		memcpy((uint8_t*)data + sizeof(DataOnDisk), desc.lpSurface, desc.dwLinearSize);
	}
	Surface->Unlock(NULL);
	return data;
}

void LH3DCT::SaveOnDisk(char* name)
{
	DataOnDisk* data = CreateSavingData();
	LHSaveData(name, data, data->Size, NULL);
	free(data);
}

LH3DCT* LH3DCT::CreateFromDisk(char* name)
{
	unsigned int length;
	char         message[0x400];
	if (LHFileLength(name, &length) != LH_FILE_RESULT_OK)
	{
		sprintf(message, "Can't load %s", name);
		return NULL;
	}
	DataOnDisk* data = (DataOnDisk*)LH3DMem::Alloc(length);
	LHLoadData(name, data, length, NULL);
	LH3DCT* ct = Create(data, false);
	LH3DMem::Free(data);
	return ct;
}
