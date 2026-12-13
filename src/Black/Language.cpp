#include "Language.h"

#include "ColourConstants.h" /* For White */
#include <Lionhead/LHDLL/ver1.0/LHDLL.h>
#include <istream>

GLanguage::GLanguage()
{
	Library = NULL;
}

GLanguage::~GLanguage()
{
	if (Library != NULL)
	{
		Library->UnInitialise();
		Library->UnLoad();
		Library = NULL;
	}
}
