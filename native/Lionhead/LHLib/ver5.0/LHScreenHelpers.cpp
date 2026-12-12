// Native, non-matching implementations of the small helpers that LHScreen.cpp and LHWin.cpp refer to under
// placeholder names (sub_XXXXXX), plus this TU's window-notification state. Where a placeholder is a
// second name for a function the decomp already has, it forwards to that function.
#include <windows.h>

#include <Lionhead/LH3DLib/development/LH3DRender.h>
#include <Lionhead/LH3DLib/development/LH3DVRAMTex.h>
#include <Lionhead/LH3DLib/development/LHIlib.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSurface.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

// LHScreen.cpp's file-scope state (the .data/.bss cluster after LHScreen::AltTabbedAway).
// BW1W120 00c3132c: one-time DirectDraw initialisation guard
int dword_C3132C = 1;
// BW1W120 00e8c130: DDBLTFX used by LHScreen::Clear
DDBLTFX unk_E8C130;
// BW1W120 00e8c198: clear rectangle
RECT unk_E8C198;
// BW1W120 00e8c1a8: default clear colour
LHColor unk_E8C1A8;
// BW1W120 00e8c1ab: Clear() atexit-registered bit
uint8_t unk_E8C1AB = 0;
// BW1W120 00e8c1b0: frame rate overlay text
char byte_E8C1B0[64];
// BW1W120 00e8c5b1: Flip() atexit-registered bit
uint8_t unk_E8C5B1 = 0;
// BW1W120 00e8c5b8: clip window of the current mode
int unk_E8C5B8 = 0;
int unk_E8C5BC = 0;
int unk_E8C5C0 = 0;
int unk_E8C5C4 = 0;
// BW1W120 00e8c5c8
unsigned int DDrawDeviceCount = 0;
// BW1W120 00e8c5d4
GUID* PreferredDDrawGUID = NULL;
// BW1W120 00e8c5d8: Lock() double-lock marker
int unk_E8C5D8 = 0;
// BW1W120 00e8c5dc: Unlock() not-locked marker
int unk_E8C5DC = 0;
// BW1W120 00e8c5e4: RunInMSWindow re-entrancy guard
char unk_E8C5E4 = 0;

// Callbacks that the game registers to hear about windowed/fullscreen and alt-tab changes.
// BW1W120 00e8c5cc BW1M119 0136d64c (LHCombined Release)
void (*WindowedNotifyCallBackFunction)(int in_window) = NULL;
// BW1W120 00e8c5d0 BW1M119 0136d648 (LHCombined Release)
void (*WindowedNotifyAltTabCallbackFunction)(int active) = NULL;

// Pending window message that LHScreen is relaying to a listener, and that listener.
// BW1W120 00e8c0ac
static int g_pending_window_message = 0;
// BW1W120 00e8c0b4
static void (*g_window_message_listener)(void* context, int message) = NULL;
// BW1W120 00e8c0b8
static void* g_window_message_context = NULL;

// Called at the end of every window message. A deactivation (0x8002) first makes LHScreen release its video
// memory; the listener is then told about the message, and the pending slot is cleared.
// BW1W120 007de8d0
void sub_7DE8D0()
{
	int message = g_pending_window_message;
	if (message == 0x8002)
		LHSys::GetScreen().AltTabDeactivate();
	g_pending_window_message = message;
	if (g_window_message_listener && message)
		g_window_message_listener(g_window_message_context, message);
	g_pending_window_message = 0;
}

// Tells the window procedure of the game window that an assert dialog is about to take the screen.
// BW1W120 007dece0
void sub_7DECE0()
{
	LHScreen& screen = LHSys::GetScreen();
	if (IsWindow(screen.MsWindowHandle))
		SendMessageA(screen.MsWindowHandle, WM_USER + 1, (WPARAM)screen.PDirectDraw, 8);
}

// Tells the window procedure of the game window that the assert dialog has gone again.
// BW1W120 007ded10
void sub_7DED10()
{
	LHScreen& screen = LHSys::GetScreen();
	if (IsWindow(screen.MsWindowHandle))
		SendMessageA(screen.MsWindowHandle, WM_USER + 1, (WPARAM)screen.PDirectDraw, 0x13);
}

// The x87 control word has no meaning on arm64, where floating point exceptions never trap.
// BW1W120 007dee00
void LHResetFPU() {}
// BW1W120 007dee20
void LHSetFPUExceptions(unsigned int mask) {}
// BW1W120 007dedd0
void LHClearFPUExceptions(unsigned int mask) {}

// LHScreen.cpp's names for functions that are decompiled elsewhere.
// BW1W120 007db8f0
void sub_7DB8F0() { TurnOnMenu(); }
// BW1W120 007db910
int sub_7DB910() { return AnyWindowMessages(); }
// BW1W120 007db940
void sub_7DB940() { ProcessWindowMessages(); }
// BW1W120 007dc9a0
void sub_7DC9A0(int width, int height) { LHResetMSWindow((unsigned short)width, (unsigned short)height); }
// BW1W120 007e69b0
void sub_7E69B0() { LHSurface::InvalidateAll(); }
// BW1W120 0087fc80
void sub_87FC80() { LH3DRender::CleanScreen(); }

int  LH3DRenderIsInit() { return LH3DRender::IsInit(); }
void LH3DVRAMTexReleaseAll() { LH3DVRAMTex::ReleaseAll(); }
void LH3DVRAMTexAllocAllVRAM() { LH3DVRAMTex::AllocAllVRAM(); }
void LHSurfaceRestoreAll(int restore) { LHSurface::RestoreAll(restore); }

// Registered with atexit by LHScreen; the originals are empty.
void nullsub_92() {}
void nullsub_93() {}

// The original patches the new back buffer address into the immediate operands of the hand-written x86
// span routines at 00fc0b30 (self-modifying code). Those routines do not exist natively, so the address is
// only recorded here for the replacements to pick up.
uintptr_t g_software_back_address = 0;
// BW1W120 00fc1285
void sub_FC1285(uintptr_t backAddress) { g_software_back_address = backAddress; }
