// Native, non-matching implementations of functions from LHScreen.cpp's split that upstream has
// not decompiled yet. Delete each one once upstream provides it.
#include <windows.h>

#include <Lionhead/LHLib/ver5.0/LHSystem.h>
#include <Lionhead/LHLog/ver4.0/LHRegistry.h>

int __stdcall jmp_addr_0x007dbc30(HINSTANCE hInstance, HINSTANCE prev_instance, char* cmd_line, int cmd_show);
void ParseCommandLineToArgv(int* argc, char*** argv);
int pc_main(int argc, char* argv[]);

// BW1W120 007dee50
extern "C" int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE prev_instance, char* cmd_line, int cmd_show)
{
	unsigned long isDeveloperPatch;
	LHRegistrySetCurrentKey(LH_REG_KEY_TYPE_CURRENT_USER);
	if (RegistryRetrieveULong((char*)"Software\\Lionhead Studios Ltd\\Black & White", (char*)"IsDeveloperPatch", &isDeveloperPatch) != 0)
		isDeveloperPatch = 0;
	if (isDeveloperPatch &&
	    MessageBoxA(NULL, "This is a developer beta patch.", "Lionhead", MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
		return 0;

	jmp_addr_0x007dbc30(hInstance, prev_instance, cmd_line, cmd_show);
	int argc;
	char** argv;
	ParseCommandLineToArgv(&argc, &argv);
	pc_main(argc, argv);
	LHTerminate();
	return 0;
}
