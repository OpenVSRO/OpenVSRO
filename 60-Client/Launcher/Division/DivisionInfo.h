#pragma once

#include "BSLib/PoolStl.h"

// The divisions of DIVISIONINFO.TXT (Media.pk2), read by CBSClientDlg::LoadDivisionInfo. The
// user picks one in the division window (CDivisionManager); the launcher then connects to one
// of its gateways, in random order.

// A gateway of a division (0x20 bytes). Default constructor 0x433860, copy 0x433d60,
// destructor 0x4338c0.
struct DIVISION_GATEWAY
{
    DIVISION_GATEWAY()
    {
        byID = 0xFF;
        strAddress.clear();
    }

    BYTE        byID;           // +0   index in the division
    LString     strAddress;     // +4   host name or IP
};

C_ASSERT(sizeof(DIVISION_GATEWAY) == 0x20);

typedef LVector<DIVISION_GATEWAY>::Type DivisionGatewayVector;

// A division (0x2C bytes, allocated with new). Constructor 0x434ee0, destructor 0x434b70.
struct DIVISION_INFO
{
    LString                 strName;        // +0   text DIV0<n> of textuisystem.txt
    DivisionGatewayVector   vecGateways;    // +1C
};

C_ASSERT(FIELD_OFFSET(DIVISION_INFO, vecGateways) == 0x1C);
C_ASSERT(sizeof(DIVISION_INFO) == 0x2C);

typedef LVector<DIVISION_INFO*>::Type DivisionVector;

// Division the launcher connects to: index in the DivisionVector, 0xFF while none is chosen
// (0x4b8f65; the sro_client.exe command line passes it on).
extern BYTE g_byDivision;
