// Native implementation of the JPEG writer on top of the bundled libjpeg.
#include <Lionhead/LHLib/ver5.0/LHJpeg.h>

#include <stdio.h>
#include <stdlib.h>

// Windows already defines INT32.
#define XMD_H
extern "C"
{
#include <jpeg/jpeglib.h>
}

#define LHJPEG_COLOUR_COMPONENTS 3

// BW1W120 00898450 BW1M119 011724e0 (LHCombined Release)
LHJpeg::LHJpeg()
{
	SourceBuffer = NULL;
	File = NULL;
	cinfo = new jpeg_compress_struct();
	jerr = new jpeg_error_mgr();
	cinfo->err = jpeg_std_error(jerr);
	jpeg_create_compress(cinfo);
}

// BW1W120 008984a0 BW1M119 01172450 (LHCombined Release)
LHJpeg::~LHJpeg()
{
	delete cinfo;
	delete jerr;
}

// Opens the file the picture is written to, and stops the program if that is not possible.
// BW1W120 008984b0 BW1M119 01172390 (LHCombined Release)
bool LHJpeg::SetFilename(char* filename)
{
	File = fopen(filename, "wb");
	if (File == NULL)
	{
		fprintf(stderr, "can't open %s\n", filename);
		exit(1);
	}
	jpeg_stdio_dest(cinfo, File);
	return false;
}

// BW1W120 00898500 BW1M119 01172350 (LHCombined Release)
bool LHJpeg::SetImageHeader(unsigned long width, unsigned long height)
{
	cinfo->image_width = width;
	cinfo->image_height = height;
	cinfo->input_components = LHJPEG_COLOUR_COMPONENTS;
	cinfo->in_color_space = JCS_RGB;
	jpeg_set_defaults(cinfo);
	return false;
}

// BW1W120 00898530 BW1M119 01172190 (LHCombined Release)
bool LHJpeg::Compress()
{
	jpeg_start_compress(cinfo, TRUE);
	unsigned long row_stride = cinfo->image_width * LHJPEG_COLOUR_COMPONENTS;
	while (cinfo->next_scanline < cinfo->image_height)
	{
		JSAMPROW row = (JSAMPROW)SourceBuffer + cinfo->next_scanline * row_stride;
		jpeg_write_scanlines(cinfo, &row, 1);
	}
	jpeg_finish_compress(cinfo);
	jpeg_destroy_compress(cinfo);
	fclose(File);
	return false;
}

// BW1W120 008985b0 BW1M119 01172150 (LHCombined Release)
bool LHJpeg::SetSourceBuffer(char* buffer)
{
	SourceBuffer = buffer;
	return false;
}
