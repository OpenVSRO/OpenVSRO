#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof

// SCASRequest: one customer-service (CAS) request with its answer, as CIFCASRequestResult keeps it in
// m_listRequests (copied by value into AddRequestSlot, 0x428 bytes). The texts are narrow (MultiToWide
// / MultiToLWString on display); the date is shown as "%04d-%02d-%02d %02d:%02d:%02d".
struct SCASRequest
{
    DWORD   dwRequestId;            // +0x000
    char    szSubject[20];          // +0x004 the edit control 31 of the answer window
    char    szContents[1024];       // +0x018 the row text and the edit control 32 of the answer window
    short   nYear;                  // +0x418 (printed signed)
    WORD    wMonth;                 // +0x41A
    WORD    wDay;                   // +0x41C
    WORD    wHour;                  // +0x41E
    WORD    wMinute;                // +0x420
    WORD    wSecond;                // +0x422
    DWORD   dwReserved424;          // +0x424 not read by the client
};

C_ASSERT(sizeof(SCASRequest) == 0x428);
C_ASSERT(offsetof(SCASRequest, szSubject)  == 0x004);
C_ASSERT(offsetof(SCASRequest, szContents) == 0x018);
C_ASSERT(offsetof(SCASRequest, nYear)      == 0x418);
C_ASSERT(offsetof(SCASRequest, wSecond)    == 0x422);
