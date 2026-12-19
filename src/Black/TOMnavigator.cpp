#include "TextConversion.h"

#include <string.h>  /* For strcpy, strlen */
#include <windows.h> /* For MultiByteToWideChar */

TextConversion::TextConversion(char* text)
{
	Narrow = new char[strlen(text) + 2];
	strcpy(Narrow, text);
	int size = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, -1, Wide, 0);
	Wide = new wchar_t[size + 1];
	int length = MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, text, (int)strlen(text), Wide, size);
	Wide[length] = 0;
}

TextConversion::~TextConversion()
{
	delete Narrow;
	delete Wide;
}
