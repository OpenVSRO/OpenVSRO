#pragma once

#include <winsock2.h>
#include <windows.h>

// The value of the keeper's map (12 bytes): the slot of m_adwActive, the parameter of the
// character's CParamKeeper and its kind.
struct CHAR_PARAM_KEEPER_ENTRY
{
    DWORD   dwIndex;        // +0
    WORD    wParamID;       // +4
    WORD    w06;            // +6 not set
    int     nKind;          // +8
};
