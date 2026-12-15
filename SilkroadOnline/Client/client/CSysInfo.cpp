#include <winsock2.h>          // before windows.h (iphlpapi.h)
#include "CSysInfo.h"

#include <iphlpapi.h>          // IP_ADAPTER_INFO of GetAdaptersInfo
#include <stdio.h>             // sprintf_s / sscanf
#include <ctype.h>             // isspace
#include <stdlib.h>            // free
#include <string.h>            // strlen / memset / strcpy_s
#include <new>                 // ::operator new

// CSysInfo 0xB40AE0 (ctor), 0xB40CD0 (dtor), 0xB3F380 (AppendSystemInfo), 0xB41800 (Init) and
// the Init* helpers of the same source file (InventoryManager-style TU at 0xB3F000..0xB41B00).
//
// 0xB406A0 UpdateCpuFeatures and 0xB40740 InitCpuInfo drive the SNMP adapter enumeration of
// SNetSnmpExtension.cpp (0xB41900..0xB41EF0: 0xB41AA0 FillCpuInfoArray, 0xB41DC0 QueryIpAddresses,
// 0xB41EF0 EnumerateCpuInfo and the SNMP value helpers 0xB41CA0 / 0xB41D00 / 0xB41D20 / 0xB41D70).

namespace
{
    // 0xB3F0F0 (free helper of the same source file): drop the leading whitespace of str.
    void TrimLeadingSpace(LString& str)
    {
        const char* psz = str.c_str();
        size_t pos = 0;
        while (psz[pos] != '\0' && isspace((unsigned char)psz[pos]))
            ++pos;
        str.erase(0, pos);
    }

    // 0x4ACA20 (a std::string member of this CRT, instantiated here): drop the trailing whitespace.
    void TrimTrailingSpace(LString& str)
    {
        size_t pos = str.find_last_not_of(" \t\r\n");
        if (pos == LString::npos)
            str.clear();
        else
            str.erase(pos + 1);
    }

    // The dynamically resolved entry points (GetProcAddress results).
    typedef BOOL (WINAPI *PFN_GlobalMemoryStatusEx)(LPMEMORYSTATUSEX);
    typedef DWORD (WINAPI *PFN_GetAdaptersInfo)(IP_ADAPTER_INFO* pAdapterInfo, PULONG pOutBufLen);
}

// =================================================================================================
// CSysInfo construction / destruction
// =================================================================================================

// 0xB40AE0
CSysInfo::CSysInfo()
{
    // The six LStrings default-construct (empty, capacity 0xF).
    m_snmp.Init();                                                    // 0xB41A10
    m_dwIsNT = (GetVersion() < 0x80000000);                           // 1 on NT, 0 on Win9x
    m_dwMajorVersion    = 0;
    m_dwMinorVersion    = 0;
    m_dwBuildNumber     = 0;
    m_dwServicePack     = 0;
    m_dwProcessorCount  = 0;
    m_dwCpuMHz          = 0;
    m_dwMemoryLoad      = 0;
    m_qwAvailVirtual    = 0;
    m_qwTotalVirtual    = 0;
    m_qwAvailPageFile   = 0;
    m_qwTotalPageFile   = 0;
    m_qwAvailPhysical   = 0;
    m_qwTotalPhysical   = 0;
    m_dwIERevision      = 0;
    m_dwIEBuild         = 0;
    m_dwIEMinor         = 0;
    m_dwIEMajor         = 0;
    m_dwMDACRevision    = 0;
    m_dwMDACBuild       = 0;
    m_dwMDACMinor       = 0;
    m_dwMDACMajor       = 0;
    m_dwAdapterBufferValid = 0;
    m_dwAdapterCounted     = 0;
    m_dwAdapterCount       = 0;
    m_pfnGetAdaptersInfo   = NULL;
    m_pfnGetIfEntry        = NULL;
    m_dwIpHlpApiLoaded     = 0;
    m_dwAdapterInfoSupported = 0;
    m_dwSnmpInitResult     = 0;
    m_dwCpuIdLevel         = 0;
    m_nCpuCount            = 0;
    m_adwCpuFeature[0]     = 0;
    m_dwCpuInfoArrayValid  = 0;
    m_dwIsAdmin            = 0;
    m_pfnGetProcessMemoryInfo = NULL;
    m_dwPsapiLoaded        = 0;
    // The original leaves m_hIpHlpApi, m_pAdapterBuffer, m_hPsapi and
    // m_pfnGlobalMemoryStatusEx uninitialised; they are zeroed here for a deterministic ctor
    // (every reader tests its own valid flag first).
    m_hIpHlpApi = NULL;
    m_pAdapterBuffer = NULL;
    m_hPsapi = NULL;
    m_pfnGlobalMemoryStatusEx = NULL;
    _time64(&m_timeCreated);
}

// 0xB40CD0
CSysInfo::~CSysInfo()
{
    if (m_dwAdapterBufferValid)
        free(m_pAdapterBuffer);
    if (m_dwCpuInfoArrayValid)
        free(m_pCpuInfoArray);
    if (m_dwPsapiLoaded)
        FreeLibrary(m_hPsapi);
    if (m_dwIpHlpApiLoaded)
        FreeLibrary(m_hIpHlpApi);
    m_snmp.Cleanup();   // 0xB41A60: WSACleanup + unload inetmib1.dll
    // The six LStrings destroy themselves.
}

// =================================================================================================
// Init (0xB41800) and its helpers
// =================================================================================================

// 0xB41800
void CSysInfo::Init()
{
    m_dwAdapterCount = 0;

    m_hIpHlpApi = LoadLibraryA("iphlpapi.dll");
    if (m_hIpHlpApi != NULL)
    {
        m_dwIpHlpApiLoaded = 1;
        m_pfnGetAdaptersInfo = GetProcAddress(m_hIpHlpApi, "GetAdaptersInfo");
        m_pfnGetIfEntry     = GetProcAddress(m_hIpHlpApi, "GetIfEntry");
    }

    m_dwSnmpInitResult = m_snmp.UpdateTick();     // 0xB41A70

    if (m_dwIsNT)
    {
        m_hPsapi = LoadLibraryA("psapi.dll");
        if (m_hPsapi != NULL)
        {
            m_dwPsapiLoaded = 1;
            m_pfnGetProcessMemoryInfo = GetProcAddress(m_hPsapi, "GetProcessMemoryInfo");
        }
    }

    InitOSVersion();         // 0xB413D0
    InitProcessorCount();    // 0xB3FB50
    InitProcessorStrings();  // 0xB40ED0
    InitMemoryStatus();      // 0xB400A0
    InitIEVersion();         // 0xB3FB70
    InitMDACVersion();       // 0xB3FC40
    InitAdapterInfo();       // 0xB402B0
    UpdateCpuFeatures();     // 0xB406A0
    InitCpuInfo();           // 0xB40740
    CheckAdminToken();       // 0xB3FD50
    ReadUserName();          // 0xB41260
    ReadExecutablePath();    // 0xB412D0
}

// 0xB3FB50
void CSysInfo::InitProcessorCount()
{
    SYSTEM_INFO systemInfo;
    GetSystemInfo(&systemInfo);
    m_dwProcessorCount = systemInfo.dwNumberOfProcessors;
}

// 0xB40ED0
void CSysInfo::InitProcessorStrings()
{
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return;

    char  szValue[100];
    DWORD dwType;
    DWORD dwSize;

    memset(szValue, 0, sizeof(szValue));
    dwType = REG_SZ;
    dwSize = sizeof(szValue);
    if (RegQueryValueExA(hKey, "Identifier", NULL, &dwType, (BYTE*)szValue, &dwSize) == ERROR_SUCCESS
        && dwSize != 0)
        m_strProcessorIdentifier.assign(szValue, strlen(szValue));

    memset(szValue, 0, sizeof(szValue));
    dwType = REG_SZ;
    dwSize = sizeof(szValue);
    if (RegQueryValueExA(hKey, "VendorIdentifier", NULL, &dwType, (BYTE*)szValue, &dwSize) == ERROR_SUCCESS
        && dwSize != 0)
        m_strProcessorVendor.assign(szValue, strlen(szValue));

    memset(szValue, 0, sizeof(szValue));
    dwType = REG_SZ;
    dwSize = sizeof(szValue);
    if (RegQueryValueExA(hKey, "ProcessorNameString", NULL, &dwType, (BYTE*)szValue, &dwSize) == ERROR_SUCCESS
        && dwSize != 0)
        m_strProcessorName.assign(szValue, strlen(szValue));

    DWORD dwMHz = 0;
    dwType = REG_DWORD;
    dwSize = sizeof(dwMHz);
    if (RegQueryValueExA(hKey, "~MHz", NULL, &dwType, (BYTE*)&dwMHz, &dwSize) == ERROR_SUCCESS
        && dwSize != 0)
        m_dwCpuMHz = dwMHz;

    RegCloseKey(hKey);
}

// 0xB3FB70
void CSysInfo::InitIEVersion()
{
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Internet Explorer",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return;

    char  szVersion[100];
    DWORD dwType = REG_SZ;
    DWORD dwSize = sizeof(szVersion);
    memset(szVersion, 0, sizeof(szVersion));
    RegQueryValueExA(hKey, "Version", NULL, &dwType, (BYTE*)szVersion, &dwSize);
    RegCloseKey(hKey);

    if (dwSize != 0)
        sscanf_s(szVersion, "%d.%d.%d.%d", &m_dwIEMajor, &m_dwIEMinor, &m_dwIEBuild, &m_dwIERevision);
}

// 0xB3FC40
void CSysInfo::InitMDACVersion()
{
    HKEY hKey;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\DataAccess",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return;

    char  szVersion[100];
    DWORD dwType = REG_SZ;
    DWORD dwSize = sizeof(szVersion);

    memset(szVersion, 0, sizeof(szVersion));
    if (RegQueryValueExA(hKey, "FullInstallVer", NULL, &dwType, (BYTE*)szVersion, &dwSize) != ERROR_SUCCESS)
    {
        memset(szVersion, 0, sizeof(szVersion));
        dwType = REG_SZ;
        dwSize = sizeof(szVersion);
        RegQueryValueExA(hKey, "Version", NULL, &dwType, (BYTE*)szVersion, &dwSize);
    }
    if (dwSize != 0)
        sscanf_s(szVersion, "%d.%d.%d.%d", &m_dwMDACMajor, &m_dwMDACMinor, &m_dwMDACBuild, &m_dwMDACRevision);
    RegCloseKey(hKey);
}

// 0xB400A0
void CSysInfo::InitMemoryStatus()
{
    if (IsNt5OrLater())
    {
        MEMORYSTATUSEX memoryStatusEx;
        memset(&memoryStatusEx, 0, sizeof(memoryStatusEx));
        memoryStatusEx.dwLength = sizeof(memoryStatusEx);

        m_pfnGlobalMemoryStatusEx = NULL;
        HMODULE hKernel32 = LoadLibraryA("kernel32.dll");
        if (hKernel32 != NULL)
        {
            m_pfnGlobalMemoryStatusEx = GetProcAddress(hKernel32, "GlobalMemoryStatusEx");
            if (m_pfnGlobalMemoryStatusEx != NULL
                && ((PFN_GlobalMemoryStatusEx)m_pfnGlobalMemoryStatusEx)(&memoryStatusEx))
            {
                m_dwMemoryLoad    = memoryStatusEx.dwMemoryLoad;
                m_qwTotalPhysical = memoryStatusEx.ullTotalPhys;
                m_qwAvailPhysical = memoryStatusEx.ullAvailPhys;
                m_qwTotalPageFile = memoryStatusEx.ullTotalPageFile;
                m_qwAvailPageFile = memoryStatusEx.ullAvailPageFile;
                m_qwTotalVirtual  = memoryStatusEx.ullTotalVirtual;
                m_qwAvailVirtual  = memoryStatusEx.ullAvailVirtual;
                FreeLibrary(hKernel32);
                return;
            }
            FreeLibrary(hKernel32);
        }
    }

    MEMORYSTATUS memoryStatus;
    memset(&memoryStatus, 0, sizeof(memoryStatus));
    memoryStatus.dwLength = sizeof(memoryStatus);
    GlobalMemoryStatus(&memoryStatus);
    m_dwMemoryLoad    = memoryStatus.dwMemoryLoad;
    m_qwTotalPhysical = memoryStatus.dwTotalPhys;
    m_qwAvailPhysical = memoryStatus.dwAvailPhys;
    m_qwTotalPageFile = memoryStatus.dwTotalPageFile;
    m_qwAvailPageFile = memoryStatus.dwAvailPageFile;
    m_qwTotalVirtual  = memoryStatus.dwTotalVirtual;
    m_qwAvailVirtual  = memoryStatus.dwAvailVirtual;
}

// 0xB402B0
void CSysInfo::InitAdapterInfo()
{
    if (m_pfnGetAdaptersInfo == NULL)
        return;

    if (m_dwIsNT)
    {
        if (m_dwMajorVersion < 5)
        {
            m_dwAdapterInfoSupported = 0;
            return;
        }
    }
    else if (m_dwMinorVersion < 10)
    {
        m_dwAdapterInfoSupported = 0;
        return;
    }

    m_dwAdapterInfoSupported = 1;
    if (m_dwAdapterBufferValid)
    {
        free(m_pAdapterBuffer);
        m_dwAdapterBufferValid = 0;
    }
    m_pAdapterBuffer = NULL;

    ULONG ulSize = 0;
    ((PFN_GetAdaptersInfo)m_pfnGetAdaptersInfo)(NULL, &ulSize);
    m_pAdapterBuffer = malloc(ulSize + 1);
    if (m_pAdapterBuffer == NULL)
        return;
    memset(m_pAdapterBuffer, 0, ulSize + 1);
    m_dwAdapterBufferValid = 1;

    if (((PFN_GetAdaptersInfo)m_pfnGetAdaptersInfo)((IP_ADAPTER_INFO*)m_pAdapterBuffer, &ulSize) != 0)
        return;

    ++m_dwAdapterCount;
    DWORD dwCount = m_dwAdapterCount;
    m_dwAdapterCounted = 1;
    for (IP_ADAPTER_INFO* pAdapter = (IP_ADAPTER_INFO*)m_pAdapterBuffer;
         pAdapter->Next != NULL;
         pAdapter = pAdapter->Next)
    {
        m_dwAdapterCount = ++dwCount;
    }
}

// 0xB406A0: refresh m_adwCpuFeature with the byte-swapped IP addresses of 0xB41DC0; when the
// list changed it is copied to m_adwCpuFeatureSaved. Returns the address count.
DWORD CSysInfo::UpdateCpuFeatures()
{
    for (int i = 0; i < 100; ++i)
        m_adwCpuFeature[i] = 0;

    const DWORD dwCount = (DWORD)m_snmp.QueryIpAddresses(m_adwCpuFeature, 100, (int)m_dwCpuIdLevel);
    if ((DWORD)m_nCpuCount == dwCount)
    {
        int i = 0;
        while (i < (int)dwCount && m_adwCpuFeatureSaved[i] == m_adwCpuFeature[i])
            ++i;
        if (i == (int)dwCount)
            return (DWORD)m_nCpuCount;
    }
    if ((int)dwCount > 0)
        memcpy(m_adwCpuFeatureSaved, m_adwCpuFeature, dwCount * sizeof(DWORD));
    m_nCpuCount = (int)dwCount;
    return (DWORD)m_nCpuCount;
}

// 0xB40740: SNMP adapter enumeration into m_pCpuInfoArray (0xB41EF0 produces the records,
// 0xB41AA0 compacts them). The array is allocated for every produced record; the compacted
// count is not kept, so the tail of the array may stay zero (original behaviour).
void CSysInfo::InitCpuInfo()
{
    m_nCpuInfoArrayCount = m_snmp.EnumerateCpuInfo(1, (int)m_dwCpuIdLevel);
    if (m_dwCpuInfoArrayValid)
    {
        free(m_pCpuInfoArray);
        m_dwCpuInfoArrayValid = 0;
    }
    if (m_nCpuInfoArrayCount > 0)
    {
        m_pCpuInfoArray = (SCpuInfoEntry*)malloc(m_nCpuInfoArrayCount * sizeof(SCpuInfoEntry));
        if (m_pCpuInfoArray != NULL)
        {
            memset(m_pCpuInfoArray, 0, m_nCpuInfoArrayCount * sizeof(SCpuInfoEntry));
            m_dwCpuInfoArrayValid = 1;
            m_snmp.FillCpuInfoArray(m_pCpuInfoArray, m_nCpuInfoArrayCount);
        }
    }
}

// 0xB413D0
void CSysInfo::InitOSVersion()
{
    OSVERSIONINFOA osVersion;
    memset(&osVersion, 0, sizeof(osVersion));
    osVersion.dwOSVersionInfoSize = sizeof(OSVERSIONINFOA);
    GetVersionExA(&osVersion);

    m_dwMajorVersion = osVersion.dwMajorVersion;
    m_dwMinorVersion = osVersion.dwMinorVersion;
    m_dwBuildNumber  = osVersion.dwBuildNumber;

    if (!m_dwIsNT)
    {
        // Win9x
        if (osVersion.dwMinorVersion == 0)
            m_strOSVersion.assign("Windows 95", 10);
        if (m_dwMinorVersion == 10)
            m_strOSVersion.assign("Windows 98", 10);
        if (m_dwMinorVersion == 0x5A)
            m_strOSVersion.assign("Windows ME", 10);
        m_strOSVersion.append(osVersion.szCSDVersion, strlen(osVersion.szCSDVersion));
        return;
    }

    // NT: the service pack number is the digit of the CSD string that matches 1..9.
    LString strServicePack;
    strServicePack.assign(osVersion.szCSDVersion, strlen(osVersion.szCSDVersion));
    for (int nServicePack = 1; nServicePack < 10; ++nServicePack)
    {
        char szNumber[12];
        sprintf_s(szNumber, 10, "%d", nServicePack);
        if (strServicePack.find(szNumber, 0, strlen(szNumber)) != LString::npos)
        {
            m_dwServicePack = nServicePack;
            break;
        }
    }

    bool bServerTest = (m_dwMajorVersion > 4) || (m_dwServicePack > 5);
    if (m_dwMajorVersion == 4)
        m_strOSVersion.assign("Windows NT 4.0", 0xE);
    else if (m_dwMajorVersion > 4)
    {
        if (m_dwMinorVersion == 0)
            m_strOSVersion.assign("Windows 2000", 0xC);
        if (m_dwMinorVersion == 1)
            m_strOSVersion.assign("Windows XP", 0xA);
    }

    if (bServerTest)
    {
        OSVERSIONINFOEXA osVersionEx;
        memset(&osVersionEx, 0, sizeof(osVersionEx));
        osVersionEx.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEXA);
        if (GetVersionExA((OSVERSIONINFOA*)&osVersionEx))
        {
            if (osVersionEx.wProductType == VER_NT_WORKSTATION)
            {
                if (osVersionEx.dwMajorVersion == 5)
                {
                    if (osVersionEx.dwMinorVersion == 1)
                    {
                        if ((osVersionEx.wSuiteMask & 0x200) == 0)
                            m_strOSVersion.append(" Professional Edition");
                        else
                            m_strOSVersion.append(" Home Edition");
                    }
                    if (osVersionEx.dwMinorVersion == 0)
                        m_strOSVersion.append(" Professional", 0xD);
                }
                if (osVersionEx.dwMajorVersion == 4)
                    m_strOSVersion.append(" Workstation", 0xC);
            }
            if (osVersionEx.wProductType == VER_NT_SERVER
                || osVersionEx.wProductType == VER_NT_DOMAIN_CONTROLLER)
            {
                if (osVersionEx.dwMajorVersion == 5)
                {
                    if (osVersionEx.wSuiteMask & 0x2)
                        m_strOSVersion.append(" Advanced", 9);
                    if (osVersionEx.wSuiteMask & 0x80)
                        m_strOSVersion.append(" DataCenter", 0xB);
                    if (osVersionEx.wSuiteMask & 0x10)
                        m_strOSVersion.append(" Terminal", 9);
                    if (osVersionEx.wSuiteMask & 0x4)
                        m_strOSVersion.append(" BackOffice", 0xB);
                    m_strOSVersion.append(" Server", 7);
                }
                if (osVersionEx.dwMajorVersion == 4 && osVersionEx.dwMinorVersion == 0)
                    m_strOSVersion.append(" Server", 7);
                if (osVersionEx.wProductType == VER_NT_DOMAIN_CONTROLLER)
                    m_strOSVersion.append(" Domain Controller", 0x12);
            }
        }
    }

    if (m_dwServicePack != 0)
    {
        m_strOSVersion.append(" ", 1);
        m_strOSVersion.append(osVersion.szCSDVersion, strlen(osVersion.szCSDVersion));
    }
}

// 0xB3FD50
void CSysInfo::CheckAdminToken()
{
    if (!m_dwIsNT)
    {
        // Win9x: no process token, treated as administrator.
        m_dwIsAdmin = 1;
        return;
    }

    HANDLE hToken = NULL;
    PSID   pAdminSid = NULL;
    void*  pGroups = NULL;

    SID_IDENTIFIER_AUTHORITY authority = { SECURITY_NT_AUTHORITY };
    if (AllocateAndInitializeSid(&authority, 2, SECURITY_BUILTIN_DOMAIN_RID,
                                 DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &pAdminSid))
    {
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken))
        {
            DWORD dwSize = 0x400;
            DWORD dwError;
            do
            {
                if (pGroups != NULL)
                {
                    free(pGroups);
                    // Not in the original (fix): the original kept the freed pointer until the new
                    // allocation returned, so a throwing operator new freed it again below.
                    pGroups = NULL;
                }
                // ::operator new is malloc in this CRT: freed with free below.
                pGroups = ::operator new(dwSize);
                if (pGroups == NULL)
                    break;
                SetLastError(0);
                if (!GetTokenInformation(hToken, TokenGroups, pGroups, dwSize, &dwSize)
                    && GetLastError() != ERROR_INSUFFICIENT_BUFFER)
                    break;
                dwError = GetLastError();
            } while (dwError != 0);

            if (pGroups != NULL)
            {
                TOKEN_GROUPS* pTokenGroups = (TOKEN_GROUPS*)pGroups;
                for (DWORD i = 0; i < pTokenGroups->GroupCount; ++i)
                {
                    if (EqualSid(pAdminSid, pTokenGroups->Groups[i].Sid))
                    {
                        m_dwIsAdmin = 1;
                        break;
                    }
                }
            }
            if (hToken != NULL)
                CloseHandle(hToken);
        }
        FreeSid(pAdminSid);
    }
    if (pGroups != NULL)
        free(pGroups);
}

// 0xB41260
void CSysInfo::ReadUserName()
{
    char  szName[1024];
    DWORD dwSize = 100;
    GetUserNameA(szName, &dwSize);
    m_strUserName.assign(szName, strlen(szName));
}

// 0xB412D0
void CSysInfo::ReadExecutablePath()
{
    char  szPath[1024];
    DWORD dwLength = GetModuleFileNameA(NULL, szPath, 200);
    m_strExecutablePath.assign(szPath, strlen(szPath));
    if (dwLength != 0)
    {
        size_t pos = m_strExecutablePath.find_last_of('\\');
        if ((int)pos > 0)
        {
            LString strDir = m_strExecutablePath.substr(0, pos + 1);
            m_strExecutablePath.assign(strDir, 0, LString::npos);
        }
    }
}

// =================================================================================================
// Queries
// =================================================================================================

// 0xB40280
__int64 CSysInfo::GetElapsedSeconds()
{
    __time64_t now;
    _time64(&now);
    return now - m_timeCreated;
}

// 0xB40820
void CSysInfo::GetProcessorVersion(int nIndex, char* szOut)
{
    if (m_nCpuInfoArrayCount > 0 && nIndex < m_nCpuInfoArrayCount && m_dwCpuInfoArrayValid)
    {
        const SCpuInfoEntry* pEntry = &m_pCpuInfoArray[nIndex];
        char szVersion[20] = {0};
        sprintf_s(szVersion, 20, "%d.%d.%d.%d", pEntry->abyVersionA[0], pEntry->abyVersionA[1],
                  pEntry->abyVersionA[2], pEntry->abyVersionA[3]);
        strcpy_s(szOut, 20, szVersion);
    }
}

// 0xB40920
void CSysInfo::GetProcessorIdentifierVersion(int nIndex, char* szOut)
{
    if (m_nCpuInfoArrayCount > 0 && nIndex < m_nCpuInfoArrayCount && m_dwCpuInfoArrayValid)
    {
        const SCpuInfoEntry* pEntry = &m_pCpuInfoArray[nIndex];
        char szVersion[20] = {0};
        sprintf_s(szVersion, 20, "%d.%d.%d.%d", pEntry->abyVersionB[0], pEntry->abyVersionB[1],
                  pEntry->abyVersionB[2], pEntry->abyVersionB[3]);
        strcpy_s(szOut, 20, szVersion);
    }
}

// =================================================================================================
// AppendSystemInfo (0xB3F380, address-map) - a free function of the same source file
// =================================================================================================

// 0xB3F380
void AppendSystemInfo(LString& strOut)
{
    CSysInfo sysInfo;
    sysInfo.m_dwCpuIdLevel = 1;   // the caller selects CPUID level 1 before Init
    sysInfo.Init();
    char szLine[1024];

    // OS line
    sprintf_s(szLine, 0x400, "OS : %s (build %d)\r\n", sysInfo.m_strOSVersion.c_str(),
              sysInfo.m_dwBuildNumber);
    strOut.append(szLine, strlen(szLine));

    // CPU line: a trimmed copy of the registry processor name
    LString strCpu;
    strCpu.assign(sysInfo.m_strProcessorName.c_str(), sysInfo.m_strProcessorName.length());
    TrimLeadingSpace(strCpu);
    TrimTrailingSpace(strCpu);
    sprintf_s(szLine, 0x400, "CPU : %s\r\n", strCpu.c_str());
    strOut.append(szLine, strlen(szLine));

    // Memory line (the totals in MB; the original multiplies twice by the double 0xDE48B0 = 1/1024)
    sprintf_s(szLine, 0x400, "Memory : Physical(%.1fMB), Page(%.1fMB), Virtual(%.1fMB)\r\n",
              (double)(__int64)sysInfo.m_qwTotalPhysical / (1024.0 * 1024.0),
              (double)(__int64)sysInfo.m_qwTotalPageFile / (1024.0 * 1024.0),
              (double)(__int64)sysInfo.m_qwTotalVirtual  / (1024.0 * 1024.0));
    strOut.append(szLine, strlen(szLine));
}
