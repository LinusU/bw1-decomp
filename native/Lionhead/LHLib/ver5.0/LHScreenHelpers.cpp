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
