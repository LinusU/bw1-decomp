#include "LHJpeg.h"

#include <stdlib.h>

LHJpeg::LHJpeg()
{
	Compressor.err = jpeg_std_error(&ErrorManager);
	jpeg_create_compress(&Compressor);
}

LHJpeg::~LHJpeg() {}

bool LHJpeg::SetFilename(char* filename)
{
	OutputFile = fopen(filename, "wb");
	if (OutputFile == NULL)
	{
		fprintf(stderr, "can't open %s\n", filename);
		exit(EXIT_FAILURE);
	}
	jpeg_stdio_dest(&Compressor, OutputFile);
	return false;
}

bool LHJpeg::SetImageHeader(unsigned long width, unsigned long height)
{
	Compressor.image_width = width;
	Compressor.image_height = height;
	Compressor.input_components = LH_JPEG_RGB_COMPONENTS;
	Compressor.in_color_space = JCS_RGB;
	jpeg_set_defaults(&Compressor);
	return false;
}

bool LHJpeg::Compress()
{
	jpeg_start_compress(&Compressor, true);
	JDIMENSION rowStride = Compressor.image_width * LH_JPEG_RGB_COMPONENTS;
	while (Compressor.next_scanline < Compressor.image_height)
	{
		JSAMPROW row = &SourceBuffer[Compressor.next_scanline * rowStride];
		jpeg_write_scanlines(&Compressor, &row, 1);
	}
	jpeg_finish_compress(&Compressor);
	jpeg_destroy_compress(&Compressor);
	fclose(OutputFile);
	return false;
}

bool LHJpeg::SetSourceBuffer(char* buffer)
{
	SourceBuffer = (JSAMPLE*)buffer;
	return false;
}
