#include "ZipData.h"

#include <string.h> /* For memcpy */

#include <zlib/zlib.h>

ZipData::ZipData()
{
	CompressedData = NULL;
	UncompressedData = NULL;
	CompressedSize = 0;
	UncompressedSize = 0;
}

ZipData::~ZipData()
{
	Reset();
}

void ZipData::Reset()
{
	if (UncompressedData != NULL)
	{
		delete[] UncompressedData;
		UncompressedData = NULL;
	}
	if (CompressedData != NULL)
	{
		delete[] CompressedData;
		CompressedData = NULL;
	}
	CompressedSize = 0;
	UncompressedSize = 0;
}

bool ZipData::SetCompressedData(char* data, unsigned long length)
{
	bool ok = true;
	Reset();
#if defined(BW1_NATIVE)
	uint32_t prefix;
	memcpy(&prefix, data, sizeof(prefix));
	UncompressedSize = prefix;
	CompressedSize = length;
	CompressedData = new char[length];
	memcpy(CompressedData, data + sizeof(prefix), length);
#else
	UncompressedSize = *(unsigned long*)data;
	CompressedSize = length;
	CompressedData = new char[length];
	memcpy(CompressedData, data + sizeof(UncompressedSize), length);
#endif
	UncompressedData = new char[UncompressedSize];
	if (uncompress((Bytef*)UncompressedData, &UncompressedSize, (Bytef*)CompressedData, CompressedSize) != Z_OK)
	{
		ok = false;
	}
	return ok;
}

bool ZipData::SetUncompressedData(char* data, unsigned long length)
{
	bool ok = true;
	Reset();
	UncompressedSize = length;
	UncompressedData = new char[length];
	memcpy(UncompressedData, data, length);
	CompressedSize = length + length / ZIP_DATA_COMPRESS_GROWTH_DIVISOR + ZIP_DATA_COMPRESS_EXTRA_BYTES;
#if defined(BW1_NATIVE)
	const size_t prefix_size = sizeof(uint32_t);
#else
	const size_t prefix_size = sizeof(UncompressedSize);
#endif
	CompressedData = new char[length + length / ZIP_DATA_COMPRESS_GROWTH_DIVISOR + ZIP_DATA_COMPRESS_EXTRA_BYTES +
	                          prefix_size];
	if (compress((Bytef*)CompressedData + prefix_size, &CompressedSize, (Bytef*)UncompressedData, UncompressedSize) !=
	    Z_OK)
	{
		ok = false;
	}
	else
	{
#if defined(BW1_NATIVE)
		*(uint32_t*)CompressedData = (uint32_t)UncompressedSize;
#else
		*(unsigned long*)CompressedData = UncompressedSize;
#endif
	}
	return ok;
}
