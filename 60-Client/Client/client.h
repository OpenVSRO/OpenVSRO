#pragma once

#include <windows.h>
#include <stddef.h>   // rsize_t

// client.cpp: the application entry of the "client" project (the Win32 wizard skeleton: WinMain,
// MyRegisterClass, InitInstance, WndProc and the window strings loaded from resources 103 / 109), plus
// the debug-log queue, the assert hook and the crash filter that writes Dump\*.dmp and starts
// SilkErrSender.exe. The index lists most of these as lib:crt; they are game code (0x830C30..0x832C20).

// 0x00EECC14: developer mode. Never written (always 0 in this client); when set, the launcher check and
// the Alt+Tab key filter are skipped, asserts in windowed mode do not crash, and the BSLib debug flags
// are 0x512 / 0x52A instead of 0x512 / 0x501.
extern BOOL g_bDevMode;

// 0x00EECC18: debug mode. Never written (always 0 in this client); when set, the network messages are
// logged and counted per second (CGame::UpdateProcess keeps the statistics) and a few chat / sound
// paths change.
extern BOOL g_bDebugMode;


// 0x00EED9C0 / 0x00EEDAC0: the server and character names of the session (written by CPSTitle::SelectServer
// and CPSCharacterSelect::SetSelectedCharacter); the crash filter puts them into the dump file name.
extern WCHAR g_szServerName[128];
extern WCHAR g_szCharacterName[128];

// 0x830D10: copy the directory of the executable (argv[0] up to and including the last '\') into
// pszOut. Returns the index of that '\', or -1 (the path is left whole) when there is none.
int GetExecutableDirectory(char* pszOut, rsize_t cbOut);

// 0x832110: the unhandled-exception filter (WinMain and CGame install it): hide the game, write
// Dump\<...>.dmp (minidump + the queued log lines + system information) and run SilkErrSender.exe.
LONG WINAPI TopLevelExceptionFilter(EXCEPTION_POINTERS* pExceptionInfo);
