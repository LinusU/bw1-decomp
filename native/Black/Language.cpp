// Native, non-matching implementations of GLanguage, which loads the language plug-in DLL.
#include <Black/Language.h>

#include <Lionhead/LHDLL/ver1.0/LHDLL.h> /* For class LHDLL */

// BW1W120 005e6750 BW1M119 0113ed40
GLanguage::GLanguage()
{
	field_0x8 = NULL;
}

// BW1W120 005e6770 BW1M119 01516d40
GLanguage::~GLanguage()
{
	if (field_0x8 != NULL)
	{
		field_0x8->UnInitialise();
		field_0x8->UnLoad();
		field_0x8 = NULL;
	}
}

// BW1W120 005e67c0 BW1M119 0143f4a0
void GLanguage::Load()
{
	field_0x8 = LHDLL::Create("Plug Ins\\Language");
	if (field_0x8 != NULL)
	{
		field_0x8->Load(NULL);
		field_0x8->Initialise();
	}
}
