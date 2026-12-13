#include "LHJpeg.h"

LHJpeg::LHJpeg()
{
	Compressor.err = jpeg_std_error(&ErrorManager);
	jpeg_create_compress(&Compressor);
}

LHJpeg::~LHJpeg() {}
