#pragma once

#include <windows.h>

// DirectX version detection of the launcher, from the DirectX SDK sample GetDXVer: first through
// the DxDiag COM objects, then from the versions of the system's DirectX files. Version 0.0 ' '
// means no DirectX.

// 0x4327f0: zeroes the outputs, then tries DxDiag and the file versions. S_OK when one of them
// worked (the file versions always do), else E_FAIL. The letter is written in both cases.
HRESULT GetDXVersion(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter);

// 0x431240: "DxDiag_SystemInfo" properties dwDirectXVersionMajor / dwDirectXVersionMinor /
// szDirectXVersionLetter. Each output is written as soon as it is read; S_OK only when all three
// were read, else E_FAIL.
HRESULT GetDirectXVersionViaDxDiag(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter);

// 0x4318e0: compares the versions of ddraw.dll, d3drg8x.dll, dplayx.dll, dinput.dll, d3d8.dll,
// mpg2splt.ax, dpnet.dll and d3d9.dll in the system directory with the ones of each DirectX
// release (1.0 .. 9.0). Always S_OK; 0.0 ' ' when nothing matched.
HRESULT GetDirectXVersionViaFileVersions(DWORD* pdwMajor, DWORD* pdwMinor, char* pcLetter);

// 0x4314b0: the fixed file version (HighPart dwFileVersionMS, LowPart dwFileVersionLS).
// E_INVALIDARG for NULL arguments, E_OUTOFMEMORY, E_FAIL without version information.
HRESULT GetFileVersion(const char* pszPath, ULARGE_INTEGER* pllFileVersion);

// 0x431580: 1, 0 or -1 as the first version is above, equal to or below the second.
int CompareLargeInts(ULARGE_INTEGER ullParam1, ULARGE_INTEGER ullParam2);
