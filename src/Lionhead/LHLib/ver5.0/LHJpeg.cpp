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
