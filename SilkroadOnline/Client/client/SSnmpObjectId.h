#pragma once

#include <windows.h>

// ---------------------------------------------------------------------------------------------
// SNMP records of the adapter enumeration (0xB41CA0..0xB41EF0). They are the client's own SNMP
// value types, not the snmpapi.lib ones: a varbind is 0x18 bytes (the Microsoft SnmpVarBind is
// 0x14) and carries an extra ownership flag at +0x14.
// ---------------------------------------------------------------------------------------------

// The {length, elements} pair of an object identifier (AsnObjectIdentifier).
struct SSnmpObjectId
{
    UINT  length;            // +0x00
    UINT* ids;               // +0x04
};

C_ASSERT(sizeof(SSnmpObjectId) == (sizeof(void*) == 8 ? 16 : 0x08));
