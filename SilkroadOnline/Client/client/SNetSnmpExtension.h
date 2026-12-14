#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "SCpuInfoEntry.h"
#include "SSnmpObjectId.h"
#include "SSnmpVarBindList.h"

// The SNMP extension state at CSysInfo+0x380 (0x34 bytes up to the next recovered field at 0x3B4).
// +0x00..+0x10 is the inetmib1.dll state, +0x18..+0x30 the adapter-enumeration scratch context
// (written by 0xB41EF0 and consumed/freed by 0xB41AA0; +0x14 is not recovered).
struct SNetSnmpExtension
{
    HMODULE hModule;         // +0x00  inetmib1.dll
    FARPROC pfnInit;         // +0x04  SnmpExtensionInit
    FARPROC pfnInitEx;       // +0x08  SnmpExtensionInitEx
    FARPROC pfnQuery;        // +0x0C  SnmpExtensionQuery
    FARPROC pfnTrap;         // +0x10  SnmpExtensionTrap
    DWORD   dwReserved14;    // +0x14  not recovered
    DWORD   nEntryCount;     // +0x18  interface count (SNMP ifNumber)
    DWORD*  pArray1;         // +0x1C  per-interface dwords (varbind 5, ipAdEntIfIndex)
    DWORD*  pArray2;         // +0x20  per-interface dwords (varbind 6, ifType)
    DWORD*  pArray3;         // +0x24  per-interface flags (dedupe markers of 0xB41AA0)
    SCpuInfoEntry* pEntries; // +0x28  nEntryCount adapter records (produced by 0xB41EF0)
    int     nOption1;        // +0x2C  nonzero: keep "DEST" descriptions (1 from 0xB40740)
    int     nOption2;        // +0x30  nonzero: keep empty descriptions / 0 / 127.x addresses

    void Init();             // 0xB41A10: WSAStartup(0x101) and load inetmib1.dll
    void Cleanup();          // 0xB41A60: WSACleanup and unload inetmib1.dll
    DWORD UpdateTick();      // 0xB41A70: GetTickCount -> CallInit, returns its result
    void Load();             // 0xB41900: load inetmib1.dll and resolve the four entry points
    void Unload();           // 0xB41970: FreeLibrary(hModule), hModule = 0
    BOOL CallInit(DWORD dwTimeZero, HANDLE* phPollForTrapEvent, SSnmpObjectId* pSupportedView); // 0xB41990
    BOOL CallQuery(BYTE byPduType, SSnmpVarBindList* pVarBindList, int* pErrorStatus, int* pErrorIndex); // 0xB419D0

    // 0xB41DC0: GETNEXT walk of ipAdEntAddr; stores byte-swapped addresses in pAddresses.
    int  QueryIpAddresses(DWORD* pAddresses, int nMax, int nLevel);
    // 0xB41EF0: GETNEXT walk of the interface / address columns, fills the context arrays and
    // pEntries; returns the number of accepted entries.
    int  EnumerateCpuInfo(int nOption1, int nOption2);
    // 0xB41AA0: dedupes / filters the entries of 0xB41EF0 into pDest.
    void FillCpuInfoArray(SCpuInfoEntry* pDest, int nMax);
};

C_ASSERT(sizeof(SNetSnmpExtension) == (sizeof(void*) == 8 ? 88 : 0x34));
C_ASSERT(offsetof(SNetSnmpExtension, pfnInit) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SNetSnmpExtension, pfnTrap) == (sizeof(void*) == 8 ? 32 : 0x10));
C_ASSERT(offsetof(SNetSnmpExtension, nEntryCount) == (sizeof(void*) == 8 ? 44 : 0x18));
C_ASSERT(offsetof(SNetSnmpExtension, pArray1) == (sizeof(void*) == 8 ? 48 : 0x1C));
C_ASSERT(offsetof(SNetSnmpExtension, pArray3) == (sizeof(void*) == 8 ? 64 : 0x24));
C_ASSERT(offsetof(SNetSnmpExtension, pEntries) == (sizeof(void*) == 8 ? 72 : 0x28));
C_ASSERT(offsetof(SNetSnmpExtension, nOption1) == (sizeof(void*) == 8 ? 80 : 0x2C));
C_ASSERT(offsetof(SNetSnmpExtension, nOption2) == (sizeof(void*) == 8 ? 84 : 0x30));
