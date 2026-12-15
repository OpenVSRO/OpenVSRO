#pragma once

// XTrap4Server.dll: the server side of the XTrap client check, loaded by AgentServer
// (AgentServer\XTrap.cpp). Rebuilt in this repository from the original 32-bit DLL (VC++ 6,
// MSVCRT; 15 exports, imports KERNEL32 and MSVCRT only) so that the x64 AgentServer has one to
// load. Every function keeps the original's behaviour; the addresses are the original's.
//
// The DLL keeps no state per session of its own: the caller owns
//   - the session buffer (XTRAP_SESSION_SIZE bytes per user, XTrap_S_SessionInit),
//   - the map files (dwMapCount records of XTRAP_MAP_SIZE bytes, map1.cs3 / map2.cs3, handed to
//     XTrap_S_Start; the DLL writes its learning state into them),
//   - the 128-byte packet buffers of XTrap_CS_Step1 (challenge out) and XTrap_CS_Step3
//     (client answer in).
// Its own state is the server buffer (XTrap_S_GetServerBuffer: the active code, the client
// versions learnt), the module flags and the log thread.

#include <windows.h>

#define XTRAP_API extern "C" __declspec(dllexport)

enum
{
    XTRAP_SESSION_SIZE  = 0x140,    // 80 DWORDs
    XTRAP_MAP_SIZE      = 13000,    // 3250 DWORDs
    XTRAP_PACKET_SIZE   = 128,      // type, flags, 112 bytes of data, sequence, CRC-32
};

// Results.
enum
{
    XTRAP_OK            = 0,
    XTRAP_FAIL          = 1,
    XTRAP_BAD_ARGUMENT  = 3,
    XTRAP_BAD_MAP       = 7,        // XTrap_S_Start: a map file older than 0xF0050000
    XTRAP_DETECTED      = 15,       // the session failed a check (its log code is set)
};

// Exports (ordinals 1-14 in name order, as the original's; all __cdecl).
XTRAP_API DWORD XTrap_CS_Loading(void* pSession);
XTRAP_API DWORD XTrap_CS_Step1(void* pSession, void* pBuffer);
XTRAP_API DWORD XTrap_CS_Step3(void* pSession, void* pBuffer);
XTRAP_API DWORD XTrap_S_GetServerBuffer(void** ppBuffer);
XTRAP_API DWORD XTrap_S_RecvGamePacket(void* pSession);
XTRAP_API DWORD XTrap_S_SaveLog(void* pSession, DWORD dwUnused, char* pszOut,
                                const char* pszText1, const char* pszText2,
                                const char* pszText3, const char* pszText4, int nValue);
XTRAP_API DWORD XTrap_S_SendGamePacket(void* pSession);
XTRAP_API DWORD XTrap_S_SessionInit(DWORD dwTimeOut, DWORD dwMapCount, void* pMapFile,
                                    void* pSession);
XTRAP_API DWORD XTrap_S_SessionReset();
XTRAP_API DWORD XTrap_S_SetActiveCode(DWORD dwActiveCode);
XTRAP_API DWORD XTrap_S_SetModuleOff(DWORD dwFlags);
XTRAP_API DWORD XTrap_S_SetModuleOn(DWORD dwFlags);
XTRAP_API DWORD XTrap_S_SetOption(DWORD dwOption, DWORD* pdwValue);
XTRAP_API DWORD XTrap_S_Start(DWORD dwTimeOut, DWORD dwMapCount, void* pMapFile);
