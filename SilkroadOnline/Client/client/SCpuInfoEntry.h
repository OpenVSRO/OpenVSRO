#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// One record of m_pCpuInfoArray (entries are 0xA4 bytes apart, 0xB40740 allocates
// m_nCpuInfoArrayCount * 0xA4). The producer 0xB41EF0 fills it from an SNMP walk; the recovered
// fields are network-adapter data, not CPUID data: the "vendor" is the interface description
// (ifDescr), version A the interface address (ipAdEntAddr), version B the interface speed
// (ifSpeed), the name the interface physical address (ifPhysAddress) and dwField18/dwField1C the
// interface type / operational status (ifType / ifOperStatus). The port keeps the original member
// names of the already ported readers 0xB40820 / 0xB40920.
struct SCpuInfoEntry
{
    DWORD dwFeatures;        // +0x00  ifIndex
    BYTE  byVendorLength;    // +0x04  length of szVendor (ifDescr length)
    char  szVendor[0x0E];    // +0x05  interface description
    BYTE  abyVersionA[4];    // +0x13  ipAdEntAddr (0xB40820 prints it)
    DWORD dwField18;         // +0x18  ifType
    DWORD dwField1C;         // +0x1C ifOperStatus
    BYTE  abyVersionB[4];    // +0x20  ifSpeed (0xB40920 prints it)
    char  szName[0x80];      // +0x24  ifPhysAddress string (max 0x7F copied, no NUL added)
};
