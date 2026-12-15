#include <winsock2.h>          // WSAStartup / WSACleanup (winsock2.h before windows.h)
#include "SNetSnmpExtension.h"

#include <stdlib.h>            // free
#include <string.h>            // memcpy / memset
#include <new>                 // ::operator new

// The SNMP extension state CSysInfo keeps at +0x380 (inetmib1.dll) and the adapter enumeration
// of the same source file as CSysInfo (0xB41900..0xB41EF0, the value helpers 0xB41CA0..0xB41D70).

namespace
{
    typedef BOOL (WINAPI *PFN_SnmpExtensionInit)(DWORD dwTimeZeroReference, HANDLE* phPollForTrapEvent,
                                                SSnmpObjectId* pSupportedView);
    typedef BOOL (WINAPI *PFN_SnmpExtensionQuery)(BYTE byPduType, SSnmpVarBindList* pVarBindList,
                                                 int* pErrorStatus, int* pErrorIndex);

    // The ASN.1 value tags the SNMP code tests (0xB41D70) and the GETNEXT PDU type (0xB41DC0 /
    // 0xB41EF0 pass 0xA1 = ASN_RFC1157_GETNEXT).
    const BYTE ASN_TYPE_NULL          = 0x05;
    const BYTE ASN_TYPE_OBJECT_ID     = 0x06;
    const BYTE ASN_TYPE_OCTET_STRING  = 0x04;
    const BYTE ASN_TYPE_SEQUENCE      = 0x30;
    const BYTE ASN_TYPE_IP_ADDRESS    = 0x40;
    const BYTE ASN_TYPE_OPAQUE        = 0x44;
    const BYTE SNMP_PDU_GETNEXT      = 0xA1;

    // 0xB41CA0: copy pSrc into pDest with GlobalAlloc. Returns FALSE (error 1) on allocation
    // failure; pDest->length is then left untouched, as in the original.
    BOOL CopyObjectId(SSnmpObjectId* pDest, const SSnmpObjectId* pSrc)
    {
        pDest->ids = (UINT*)GlobalAlloc(GMEM_ZEROINIT, pSrc->length * sizeof(UINT));
        if (pDest->ids == NULL)
        {
            SetLastError(1);
            return FALSE;
        }
        memcpy(pDest->ids, pSrc->ids, pSrc->length * sizeof(UINT));
        pDest->length = pSrc->length;
        return TRUE;
    }

    // 0xB41D00: release a {length, ids} pair (GlobalFree(NULL) is a no-op).
    void FreeObjectId(SSnmpObjectId* pObjectId)
    {
        GlobalFree(pObjectId->ids);
        pObjectId->ids = NULL;
        pObjectId->length = 0;
    }

    // 0xB41D20: compare up to nMax components of both ids (min of the three counts); returns the
    // first difference or 0 when one id is a prefix of the other.
    int CompareObjectId(const SSnmpObjectId* pLeft, const SSnmpObjectId* pRight, UINT nMax)
    {
        if (pLeft == pRight)
            return 0;
        if (pLeft->length < nMax)
            nMax = pLeft->length;
        if (pRight->length < nMax)
            nMax = pRight->length;
        for (UINT i = 0; i < nMax; ++i)
        {
            int nDiff = (int)pLeft->ids[i] - (int)pRight->ids[i];
            if (nDiff != 0)
                return nDiff;
        }
        return 0;
    }

    // 0xB41D70: release the name and the value of a varbind and mark the value ASN_NULL.
    void FreeVarBind(SSnmpVarBind* pVarBind)
    {
        FreeObjectId(&pVarBind->name);
        if (pVarBind->value.asnType == ASN_TYPE_OBJECT_ID)
        {
            FreeObjectId(&pVarBind->value.value.object);
            pVarBind->value.asnType = ASN_TYPE_NULL;
            return;
        }
        if ((pVarBind->value.asnType == ASN_TYPE_OCTET_STRING
             || pVarBind->value.asnType == ASN_TYPE_IP_ADDRESS
             || pVarBind->value.asnType == ASN_TYPE_OPAQUE
             || pVarBind->value.asnType == ASN_TYPE_SEQUENCE)
            && pVarBind->value.dwFlags != 0)
            GlobalFree(pVarBind->value.value.string.stream);
        pVarBind->value.asnType = ASN_TYPE_NULL;
    }
}

// =================================================================================================
// SNetSnmpExtension (the inetmib1.dll SNMP extension state at CSysInfo+0x380)
// =================================================================================================

// 0xB41900
void SNetSnmpExtension::Load()
{
    pfnInit    = NULL;
    pfnInitEx  = NULL;
    pfnQuery   = NULL;
    pfnTrap    = NULL;
    hModule    = LoadLibraryA("inetmib1.dll");
    if ((DWORD_PTR)hModule < 0x20)
    {
        hModule = NULL;
        return;
    }
    pfnInit   = GetProcAddress(hModule, "SnmpExtensionInit");
    pfnInitEx = GetProcAddress(hModule, "SnmpExtensionInitEx");
    pfnQuery  = GetProcAddress(hModule, "SnmpExtensionQuery");
    pfnTrap   = GetProcAddress(hModule, "SnmpExtensionTrap");
}

// 0xB41970 (a chunk of 0xB41A60, reached only from Cleanup)
void SNetSnmpExtension::Unload()
{
    if (hModule != NULL)
        FreeLibrary(hModule);
    hModule = NULL;
}

// 0xB41A10
void SNetSnmpExtension::Init()
{
    Load();
    WSADATA wsaData;
    WSAStartup(0x101, &wsaData);
}

// 0xB41A60
void SNetSnmpExtension::Cleanup()
{
    WSACleanup();
    Unload();
}

// 0xB41990 (RET 0xC: three stack arguments)
BOOL SNetSnmpExtension::CallInit(DWORD dwTimeZero, HANDLE* phPollForTrapEvent, SSnmpObjectId* pSupportedView)
{
    if (hModule != NULL && pfnInit != NULL)
        return ((PFN_SnmpExtensionInit)pfnInit)(dwTimeZero, phPollForTrapEvent, pSupportedView);
    return FALSE;
}

// 0xB419D0 (RET 0x10: four stack arguments)
BOOL SNetSnmpExtension::CallQuery(BYTE byPduType, SSnmpVarBindList* pVarBindList, int* pErrorStatus, int* pErrorIndex)
{
    if (hModule != NULL && pfnQuery != NULL)
        return ((PFN_SnmpExtensionQuery)pfnQuery)(byPduType, pVarBindList, pErrorStatus, pErrorIndex);
    return FALSE;
}

// 0xB41A70
DWORD SNetSnmpExtension::UpdateTick()
{
    HANDLE        hPollForTrapEvent;  // written by SnmpExtensionInit
    SSnmpObjectId supportedView;      // written by SnmpExtensionInit
    DWORD         dwTick = GetTickCount();
    return CallInit(dwTick, &hPollForTrapEvent, &supportedView);
}

// =================================================================================================
// SNMP adapter enumeration (0xB41AA0..0xB41EF0)
// =================================================================================================

// 0xB41DC0: GETNEXT walk of ipAdEntAddr (1.3.6.1.2.1.4.20.1.1). The returned addresses are stored
// byte-swapped (network order -> host dword) unless the first octet is 0 or 127 and nLevel is 0.
// Stops after nMax addresses or when the walk leaves the subtree / the query fails.
int SNetSnmpExtension::QueryIpAddresses(DWORD* pAddresses, int nMax, int nLevel)
{
    // Not in the original (fix): the original is a do-while, so it queries and can store one
    // address even with nMax <= 0.
    if (nMax <= 0)
        return 0;

    UINT adwIpAdEntAddr[10] = {1, 3, 6, 1, 2, 1, 4, 20, 1, 1};
    const SSnmpObjectId oidBase = {10, adwIpAdEntAddr};

    SSnmpVarBind     varBind = {0};
    SSnmpVarBindList varBindList = {&varBind, 1};
    int              nErrorStatus = 0;
    int              nErrorIndex = 0;

    CopyObjectId(&varBind.name, &oidBase);
    int nCount = 0;
    do
    {
        if (!CallQuery(SNMP_PDU_GETNEXT, &varBindList, &nErrorStatus, &nErrorIndex))
            break;
        if (CompareObjectId(&varBind.name, &oidBase, 10) != 0)
            break;

        // Not in the original (fix): the original reads four bytes through the value's stream pointer
        // with no type, pointer or length test. The value is an IpAddress octet string.
        const SSnmpOctetString& address = varBind.value.value.string;
        if (varBind.value.asnType != ASN_TYPE_IP_ADDRESS || address.stream == NULL
            || address.length < sizeof(DWORD))
            break;
        DWORD dwAddress;
        memcpy(&dwAddress, address.stream, sizeof(dwAddress));
        if (dwAddress != 0)
        {
            if (((dwAddress & 0xFF) != 127 && (dwAddress & 0xFF) != 0) || nLevel != 0)
            {
                // The four SNMP octets are b0.b1.b2.b3; the stored dword is b0<<24|b1<<16|b2<<8|b3.
                pAddresses[nCount] = ((dwAddress & 0xFF) << 24) | ((dwAddress >> 8 & 0xFF) << 16)
                                   | ((dwAddress >> 16 & 0xFF) << 8) | (dwAddress >> 24);
                ++nCount;
            }
        }
    } while (nCount < nMax);

    FreeVarBind(&varBind);
    return nCount;
}

// 0xB41EF0: multi-column GETNEXT walk over the interface table (ifIndex / ifDescr / ifType /
// ifSpeed / ifOperStatus / ifPhysAddress), the address table (ipAdEntAddr / ipAdEntNetMask /
// ipAdEntIfIndex) and ifNumber. Fills pEntries (one 0xA4 record per queried row, skipped rows
// included) plus the three per-row arrays and returns the number of accepted rows.
int SNetSnmpExtension::EnumerateCpuInfo(int nOption1, int nOption2)
{
    // The ten OID bases, each built on the stack as in the original (values from the recovered
    // code at 0xB41F3D..0xB42287).
    UINT adwIfNumber[8]       = {1, 3, 6, 1, 2, 1, 2, 1};        // 1.3.6.1.2.1.2.1
    UINT adwIfIndex[10]      = {1, 3, 6, 1, 2, 1, 2, 2, 1, 1};   // 1.3.6.1.2.1.2.2.1.1
    UINT adwIfDescr[10]      = {1, 3, 6, 1, 2, 1, 2, 2, 1, 2};   // 1.3.6.1.2.1.2.2.1.2
    UINT adwIpAdEntAddr[10]  = {1, 3, 6, 1, 2, 1, 4, 20, 1, 1};  // 1.3.6.1.2.1.4.20.1.1
    UINT adwIfSpeed[10]      = {1, 3, 6, 1, 2, 1, 2, 2, 1, 5};   // 1.3.6.1.2.1.2.2.1.5
    UINT adwIpAdEntNetMask[10] = {1, 3, 6, 1, 2, 1, 4, 20, 1, 3}; // 1.3.6.1.2.1.4.20.1.3
    UINT adwIpAdEntIfIndex[10] = {1, 3, 6, 1, 2, 1, 4, 20, 1, 2}; // 1.3.6.1.2.1.4.20.1.2
    UINT adwIfType[10]       = {1, 3, 6, 1, 2, 1, 2, 2, 1, 3};   // 1.3.6.1.2.1.2.2.1.3
    UINT adwIfOperStatus[10] = {1, 3, 6, 1, 2, 1, 2, 2, 1, 8};   // 1.3.6.1.2.1.2.2.1.8
    UINT adwIfPhysAddress[10] = {1, 3, 6, 1, 2, 1, 2, 2, 1, 6};  // 1.3.6.1.2.1.2.2.1.6

    const SSnmpObjectId oidIfNumber       = {8, adwIfNumber};
    const SSnmpObjectId oidIfIndex        = {10, adwIfIndex};
    const SSnmpObjectId oidIfDescr        = {10, adwIfDescr};
    const SSnmpObjectId oidIpAdEntAddr    = {10, adwIpAdEntAddr};
    const SSnmpObjectId oidIfSpeed        = {10, adwIfSpeed};
    const SSnmpObjectId oidIpAdEntNetMask = {10, adwIpAdEntNetMask};
    const SSnmpObjectId oidIpAdEntIfIndex = {10, adwIpAdEntIfIndex};
    const SSnmpObjectId oidIfType         = {10, adwIfType};
    const SSnmpObjectId oidIfOperStatus   = {10, adwIfOperStatus};
    const SSnmpObjectId oidIfPhysAddress  = {10, adwIfPhysAddress};

    // One varbind per column of the walk (0x18 bytes each, 0xB41EF0 allocates them on the stack).
    // The original leaves them uninitialised; they are zeroed here so that a failed query cannot
    // free a garbage ASN type (deliberate deviation, the success path is unchanged).
    SSnmpVarBind     varBinds[9] = {0};
    SSnmpVarBindList varBindList = {varBinds, 1};
    int              nErrorStatus = 0;
    int              nErrorIndex = 0;

    // ifNumber (scalar): the number of interfaces.
    CopyObjectId(&varBinds[0].name, &oidIfNumber);
    CallQuery(SNMP_PDU_GETNEXT, &varBindList, &nErrorStatus, &nErrorIndex);
    nEntryCount = varBinds[0].value.value.number;
    if (nEntryCount == 0)
    {
        // Not in the original (fix): the original returns here without freeing the ifNumber name copy.
        FreeVarBind(&varBinds[0]);
        return 0;
    }

    // The three per-row arrays and the record array (operator new = malloc in this CRT, they are
    // freed with free by 0xB41AA0).
    pEntries = (SCpuInfoEntry*)::operator new(nEntryCount * sizeof(SCpuInfoEntry));
    pArray1  = (DWORD*)::operator new(nEntryCount * sizeof(DWORD));
    pArray2  = (DWORD*)::operator new(nEntryCount * sizeof(DWORD));
    pArray3  = (DWORD*)::operator new(nEntryCount * sizeof(DWORD));
    this->nOption1 = nOption1;
    this->nOption2 = nOption2;

    // Re-use varbind 0 for the walk: ifIndex, then one varbind per column.
    FreeObjectId(&varBinds[0].name);
    CopyObjectId(&varBinds[0].name, &oidIfIndex);
    CopyObjectId(&varBinds[1].name, &oidIfDescr);
    varBindList.count = 9;
    CopyObjectId(&varBinds[2].name, &oidIpAdEntAddr);
    CopyObjectId(&varBinds[3].name, &oidIfSpeed);
    CopyObjectId(&varBinds[4].name, &oidIpAdEntNetMask);
    CopyObjectId(&varBinds[5].name, &oidIpAdEntIfIndex);
    CopyObjectId(&varBinds[6].name, &oidIfType);
    CopyObjectId(&varBinds[7].name, &oidIfOperStatus);
    CopyObjectId(&varBinds[8].name, &oidIfPhysAddress);

    memset(pEntries, 0, nEntryCount * sizeof(SCpuInfoEntry));
    // Not in the original (fix): rows the walk never reaches left pArray1 / pArray2 uninitialised
    // for FillCpuInfoArray.
    memset(pArray1, 0, nEntryCount * sizeof(DWORD));
    memset(pArray2, 0, nEntryCount * sizeof(DWORD));

    int nAccepted = 0;
    // Not in the original (fix): the original sized the arrays with ifNumber but did not bound the walk
    // by it, so a table that grew during the walk wrote past them.
    for (int i = 0; i < (int)nEntryCount; ++i)
    {
        if (!CallQuery(SNMP_PDU_GETNEXT, &varBindList, &nErrorStatus, &nErrorIndex))
            break;
        // The walk is over when either of the first two columns leaves its subtree.
        if (CompareObjectId(&varBinds[0].name, &oidIfIndex, 10) != 0)
            break;
        if (CompareObjectId(&varBinds[1].name, &oidIfDescr, 10) != 0)
            break;

        const SSnmpOctetString& descr = varBinds[1].value.value.string;
        int nNextAccepted = nAccepted + 1;
        if (descr.length == 0)
        {
            if (nOption2 == 0)
                nNextAccepted = nAccepted;
        }
        // Not in the original (fix): the original read up to six bytes of the description whatever its
        // length; the tests only look at the bytes it has.
        else if (descr.stream == NULL)
        {
            if (nOption2 == 0)
                nNextAccepted = nAccepted;
        }
        else if ((descr.length >= 4 && descr.stream[0] == 'D' && descr.stream[1] == 'E' && descr.stream[2] == 'S'
                  && descr.stream[3] == 'T' && nOption1 == 0)
                 || (descr.length >= 6 && descr.stream[0] == 0 && descr.stream[1] == 0 && descr.stream[2] == 0
                     && descr.stream[3] == 0 && descr.stream[4] == 0 && descr.stream[5] == 0))
        {
            nNextAccepted = nAccepted;
        }
        nAccepted = nNextAccepted;

        pArray1[i] = varBinds[5].value.value.number;
        pArray2[i] = varBinds[6].value.value.number;

        SCpuInfoEntry* pEntry = &pEntries[i];
        pEntry->dwFeatures = varBinds[0].value.value.number;
        // Not in the original (fix): szVendor is 0x0E bytes and the original copied the whole
        // description into it; it is cut to the field. The other values are copied only when the
        // octet string has a buffer, and no more than it holds.
        size_t nVendorLength = descr.stream ? descr.length : 0;
        if (nVendorLength > sizeof(pEntry->szVendor))
            nVendorLength = sizeof(pEntry->szVendor);
        pEntry->byVendorLength = (BYTE)nVendorLength;
        memcpy(pEntry->szVendor, descr.stream, nVendorLength);
        const SSnmpOctetString& versionA = varBinds[2].value.value.string;
        if (CompareObjectId(&varBinds[2].name, &oidIpAdEntAddr, 10) == 0 && versionA.stream)
            memcpy(pEntry->abyVersionA, versionA.stream,
                   min(versionA.length, (ULONG)sizeof(pEntry->abyVersionA)));
        const SSnmpOctetString& versionB = varBinds[3].value.value.string;
        if (CompareObjectId(&varBinds[3].name, &oidIfSpeed, 10) == 0 && versionB.stream)
            memcpy(pEntry->abyVersionB, versionB.stream,
                   min(versionB.length, (ULONG)sizeof(pEntry->abyVersionB)));
        const SSnmpOctetString& name = varBinds[4].value.value.string;
        size_t nNameLength = name.stream ? name.length : 0;
        if (nNameLength > 0x7F)
            nNameLength = 0x7F;
        memcpy(pEntry->szName, name.stream, nNameLength);
        pEntry->dwField18 = varBinds[7].value.value.number;
        pEntry->dwField1C = varBinds[8].value.value.number;
    }

    for (int i = 0; i < 9; ++i)
        FreeVarBind(&varBinds[i]);
    return nAccepted;
}

// 0xB41AA0: compact the records produced by 0xB41EF0 into pDest. For every source record i the
// slot j is the one whose pArray2 value equals pArray1[i] (marking pArray3[j]), else the first
// free slot; the record read is pEntries[j] (not [i]). Records with a "DEST" description (when
// nOption1 == 0) or an all-zero description are dropped.
void SNetSnmpExtension::FillCpuInfoArray(SCpuInfoEntry* pDest, int nMax)
{
    const UINT nCount = nEntryCount;
    for (UINT i = 0; i < nCount; ++i)
        pArray3[i] = 0;

    SCpuInfoEntry* pWrite = pDest;
    for (UINT i = 0; i < nCount; ++i)
    {
        UINT j = 0;
        for (; j < nCount; ++j)
        {
            if (pArray2[j] == pArray1[i])
            {
                pArray3[j] = 1;
                break;
            }
        }
        if (j == nCount)
        {
            for (j = 0; j < nCount; ++j)
            {
                if (pArray3[j] == 0)
                    break;
            }
        }
        if (j == nCount)
            j = nCount - 1;   // BUG(CL-snmp-dedupe-clamp): all slots taken -> the last record wins

        SCpuInfoEntry entry = pEntries[j];
        // The original mixes records: version A/B come from the i-th record, the rest from j.
        memcpy(entry.abyVersionA, pEntries[i].abyVersionA, sizeof(entry.abyVersionA));
        memcpy(entry.abyVersionB, pEntries[i].abyVersionB, sizeof(entry.abyVersionB));

        if (entry.byVendorLength != 0 || nOption2 != 0)
        {
            bool bDrop;
            if (entry.szVendor[0] == 'D')
                bDrop = entry.szVendor[1] == 'E' && entry.szVendor[2] == 'S' && entry.szVendor[3] == 'T'
                        && nOption1 == 0;
            else
                bDrop = entry.szVendor[0] == 0 && entry.szVendor[1] == 0 && entry.szVendor[2] == 0
                        && entry.szVendor[3] == 0 && entry.szVendor[4] == 0 && entry.szVendor[5] == 0;
            // Not in the original (fix): the original compacts with no bound; more surviving rows
            // than EnumerateCpuInfo counted wrote past the caller's array of nMax records.
            if (!bDrop && pWrite - pDest < nMax)
                *pWrite++ = entry;
        }
    }

    if (nCount != 0)
    {
        // The context arrays are freed here; the pointers stay dangling (the original does not
        // null them and nEntryCount is not reset - nothing reads them afterwards).
        free(pEntries);
        free(pArray1);
        free(pArray2);
        free(pArray3);
    }
}
