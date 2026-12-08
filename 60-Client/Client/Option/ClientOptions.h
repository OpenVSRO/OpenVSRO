#pragma once

#include <windows.h>

struct SDisplaySettings;
struct SAudioOptions;
struct SGameOptions;

// The option file Setting\SROptionSet.dat (CGame::LoadStartupOptions, the option dialogs): a version
// dword (13), then (key dword, value) records, one per option. Free functions of the client (no
// class, no RTTI; the names are the index's): 0x501720 / 0x502680 sit next to SDisplayConfig::
// ApplyPreset 0x5015A0, FillDefaultHotkeyVKs 0x7778B0 inside the CGInterface code (its hotkey setup
// 0x78D050 calls it too).
//
// Keys:
//   9999                     SDisplaySettings::nSelected (byte)
//   100*n + 1 .. 100*n + 15  configuration n: entry 1..15 of its current and of its custom quality set
//                            (two bytes)
//   501 + 100*n .. 504 + 100*n  configuration n: byPreset, byOption21 (bytes), nScreenWidth,
//                            nScreenHeight (dwords)
//   1001 .. 1003 / 1004 .. 1006  SAudioOptions::anVolume[] (dwords) / abMute[] (bytes)
//   2001 .. 2028             the SGameOptions switches (bytes; byOption14 is not stored)
//   3001 .. 3035             the hotkeys (dwords; 3010 / 3022 unused, 3028 is read and dropped,
//                            hotkey 29 is not stored)
//   3101                     the option flag byte

enum
{
    CLIENT_HOTKEY_COUNT = 33   // entries of the hotkey table (virtual-key codes, 0 = none)
};

// 0x7778B0: the default virtual-key codes of the CLIENT_HOTKEY_COUNT hotkeys into padwHotkey; FALSE
// (nothing written) unless nCount is CLIENT_HOTKEY_COUNT.
BOOL FillDefaultHotkeyVKs(DWORD* padwHotkey, int nCount);

// 0x502680: reads the option file into the option sets; the records of an older version are ignored.
// Afterwards every display configuration whose preset is not PRESET_CUSTOM reloads its preset.
// FALSE only when the file does not open.
BOOL LoadClientOptions(const char* pszPath, SDisplaySettings* pDisplay, SAudioOptions* pAudio,
                       SGameOptions* pGame, DWORD* padwHotkey, BYTE* pbyOptionFlag);

// 0x501720: writes the option sets to the option file (created anew). FALSE when it does not open.
BOOL SaveClientOptions(const char* pszPath, const SDisplaySettings* pDisplay, const SAudioOptions* pAudio,
                       const SGameOptions* pGame, const DWORD* padwHotkey, BYTE byOptionFlag);
