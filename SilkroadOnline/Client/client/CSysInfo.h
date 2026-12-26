#pragma once

#include <windows.h>
#include <stddef.h>
#include <time.h>               // __time64_t
#include "BSLib/PoolStl.h"      // LString (pooled std::string, 0x1C)
#include "SCpuInfoEntry.h"
#include "SNetSnmpExtension.h"

// CSysInfo (RTTI .?AVCSysInfo@@): the client's system-information helper. No base, no other
// virtuals (vtable 0xDFA220 has ONE slot, the scalar deleting destructor 0xB40EB0; the words that
// follow it in .rdata are the "~MHz" / "ProcessorNameString" / "VendorIdentifier" registry-name
// literals, not vtable slots). The ctor 0xB40AE0 fills the object and the single consumer
// AppendSystemInfo 0xB3F380 (address-map) prints the OS / CPU / memory lines.
//
// sizeof 0x4F8: the object is a stack local of AppendSystemInfo based at [esp+0x34] with the
// 1024-byte sprintf buffer immediately above it ([esp+0x544] = object+0x4F8); the ctor's highest
// store is [0x13D] = object+0x4F4 and the MDAC sscanf writes the four dwords at +0x4E8..+0x4F4.
//
// The LString members are std::basic_string<char, char_traits<char>, allocator_nonthread<char>>
// (_Bx at +0x04 of each member, _Mysize at +0x14, _Myres at +0x18).

class CSysInfo
{
public:
    // 0xB40AE0: vptr, the six LStrings, the SNMP extension, GetVersion, and __time64.
    CSysInfo();
    // 0xB40CD0 (scalar deleting destructor 0xB40EB0, vtable slot 0): free the adapter and CPU
    // buffers, unload psapi/iphlpapi/inetmib1, tidy the strings.
    virtual ~CSysInfo();

    // 0xB41800: the one-shot collector - loads iphlpapi/psapi, then calls every Init* below.
    void Init();

    // 0xB40280: seconds elapsed since the object was constructed (__time64 now - m_timeCreated).
    __int64 GetElapsedSeconds();

    // 0xB40820 / 0xB40920: format the four version bytes of CPU record nIndex as
    // "a.b.c.d" into szOut (0x14 bytes); nothing is written for a bad index.
    void GetProcessorVersion(int nIndex, char* szOut);
    void GetProcessorIdentifierVersion(int nIndex, char* szOut);

private:
    // ---- 0xB41800 chain -------------------------------------------------------------------
    void InitOSVersion();          // 0xB413D0: version numbers, service pack, OS name string
    void InitProcessorCount();     // 0xB3FB50: GetSystemInfo -> m_dwProcessorCount
    void InitProcessorStrings();   // 0xB40ED0: registry identifier / vendor / name / MHz
    void InitMemoryStatus();       // 0xB400A0: GlobalMemoryStatusEx (or GlobalMemoryStatus)
    void InitIEVersion();          // 0xB3FB70: registry "Version" of Internet Explorer
    void InitMDACVersion();        // 0xB3FC40: registry "FullInstallVer" / "Version" of DataAccess
    void InitAdapterInfo();        // 0xB402B0: GetAdaptersInfo into m_pAdapterBuffer
    DWORD UpdateCpuFeatures();     // 0xB406A0: IP snapshot (0xB41DC0) vs the saved copy, returns count
    void InitCpuInfo();            // 0xB40740: SNMP adapter enumeration (0xB41EF0) -> m_pCpuInfoArray
    void CheckAdminToken();        // 0xB3FD50: token group check -> m_dwIsAdmin
    void ReadUserName();           // 0xB41260: GetUserNameA -> m_strUserName
    void ReadExecutablePath();     // 0xB412D0: GetModuleFileNameA -> m_strExecutablePath


public:
    // The inline test 0x44C && 0x464 > 4 (the original's bitwise-and of two booleans).
    bool IsNt5OrLater() const { return (m_dwIsNT & (4 < m_dwMajorVersion)) != 0; }

    // The data members are public, as in the other ported client classes.
    // +0x00 vftable
    // +0x04 padding (__time64_t alignment)
    __time64_t        m_timeCreated;               // +0x08  0x08 (8 bytes)
    DWORD             m_adwCpuFeatureSaved[100];  // +0x10  copy of the CPUID feature dwords
    LString           m_strExecutablePath;        // +0x1A0 the client exe path
    LString           m_strUserName;              // +0x1BC GetUserNameA
    DWORD             m_dwIsAdmin;                // +0x1D8
    DWORD             m_dwCpuInfoArrayValid;      // +0x1DC
    SCpuInfoEntry*    m_pCpuInfoArray;             // +0x1E0
    int               m_nCpuInfoArrayCount;       // +0x1E4
    int               m_nCpuCount;                // +0x1E8  valid entries in m_adwCpuFeature
    DWORD             m_adwCpuFeature[100];       // +0x1EC CPUID feature dwords
    DWORD             m_dwCpuIdLevel;             // +0x37C
    SNetSnmpExtension m_snmp;                      // +0x380
    DWORD             m_dwSnmpInitResult;         // +0x3B4
    DWORD             m_dwAdapterInfoSupported;   // +0x3B8
    DWORD             m_dwAdapterCount;           // +0x3BC
    FARPROC           m_pfnGetIfEntry;            // +0x3C0
    FARPROC           m_pfnGetAdaptersInfo;       // +0x3C4
    DWORD             m_dwAdapterBufferValid;     // +0x3C8
    DWORD             m_dwAdapterCounted;         // +0x3CC
    DWORD             m_dwIpHlpApiLoaded;         // +0x3D0
    HMODULE           m_hIpHlpApi;                // +0x3D4
    void*             m_pAdapterBuffer;           // +0x3D8
    LString           m_strProcessorName;         // +0x3DC "ProcessorNameString"
    LString           m_strProcessorIdentifier;   // +0x3F8 "Identifier"
    LString           m_strProcessorVendor;       // +0x414 "VendorIdentifier"
    LString           m_strOSVersion;             // +0x430 "Windows XP ..." (+ service pack)
    DWORD             m_dwIsNT;                  // +0x44C GetVersion() < 0x80000000 (1 on NT, 0 on Win9x)
    DWORD             m_dwCpuMHz;                 // +0x450 registry "~MHz"
    DWORD             m_dwProcessorCount;         // +0x454 GetSystemInfo
    DWORD             m_dwServicePack;            // +0x458
    DWORD             m_dwBuildNumber;            // +0x45C
    DWORD             m_dwMinorVersion;           // +0x460
    DWORD             m_dwMajorVersion;           // +0x464
    DWORD             m_dwReserved468;            // +0x468  not recovered
    DWORD             m_dwPsapiLoaded;            // +0x46C
    HMODULE           m_hPsapi;                   // +0x470
    DWORD             m_adwReserved474[10];       // +0x474  not recovered (0x28 bytes)
    FARPROC           m_pfnGetProcessMemoryInfo;  // +0x49C
    FARPROC           m_pfnGlobalMemoryStatusEx;  // +0x4A0
    DWORD             m_dwMemoryLoad;             // +0x4A4
    unsigned __int64  m_qwAvailVirtual;           // +0x4A8
    unsigned __int64  m_qwTotalVirtual;           // +0x4B0
    unsigned __int64  m_qwAvailPageFile;          // +0x4B8
    unsigned __int64  m_qwTotalPageFile;          // +0x4C0
    unsigned __int64  m_qwAvailPhysical;          // +0x4C8
    unsigned __int64  m_qwTotalPhysical;          // +0x4D0
    DWORD             m_dwIERevision;            // +0x4D8  4th component of the IE version
    DWORD             m_dwIEBuild;                // +0x4DC  3rd
    DWORD             m_dwIEMinor;               // +0x4E0  2nd
    DWORD             m_dwIEMajor;               // +0x4E4  1st
    DWORD             m_dwMDACRevision;          // +0x4E8  4th component of the MDAC version
    DWORD             m_dwMDACBuild;             // +0x4EC  3rd
    DWORD             m_dwMDACMinor;             // +0x4F0  2nd
    DWORD             m_dwMDACMajor;             // +0x4F4  1st
};

// 0xB3F380 (address-map): append the OS / CPU / memory report lines to strOut. A FREE function
// (no this): it builds a CSysInfo on its own stack and prints it.
void AppendSystemInfo(LString& strOut);
