#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "SMsgMapHandler.h"

// SMsgMapEntry: one entry of a CObjChild-family message map (0x28 bytes; the entry tables are
// filled by the classes' dynamic initializers, e.g. CIFWnd 0xD6B1C0). An MFC-style entry: a
// command (with its notify code) and a range of sender ids select a handler, which is called with
// the argument list its signature (nSig) names. A zero nSig ends the table. Struct and member
// names are ours.
//
// The handler is the 16-byte member-function pointer SMsgMapHandler (the unknown-inheritance form).
struct SMsgMapEntry
{
    UINT            nCode;          // +0x00 notify code: the high word of the dispatched message, 1 when it is 0
    UINT            nCommand;       // +0x04 the low word of the dispatched message
    UINT            nFirstId;       // +0x08 sender id range (inclusive)
    UINT            nLastId;        // +0x0C
    UINT            nSig;           // +0x10 MSGSIG_* argument list of the handler; 0 ends the table
    DWORD           dwReserved14;   // +0x14 not read by the dispatcher (0 in every table)
    SMsgMapHandler  handler;        // +0x18 stored by the dynamic initializer
};

C_ASSERT(sizeof(SMsgMapEntry) == 0x28);
C_ASSERT(offsetof(SMsgMapEntry, nSig)        == 0x10);
C_ASSERT(offsetof(SMsgMapEntry, handler)     == 0x18);

// The handler signatures InvokeMessageHandler (0xB92540) knows. "msg" is the dispatched MSG.
enum
{
    MSGSIG_I_ID             = 2,    // int  (UINT nId)
    MSGSIG_V_WPARAM_LPARAM  = 10,   // void (WPARAM, LPARAM)
    MSGSIG_V                = 12,   // void ()
    MSGSIG_V_ID             = 13,   // void (UINT nId)
    MSGSIG_I_WPARAM_LOWORD_LPARAM = 16, // int (WPARAM, LOWORD(lParam), lParam)
    MSGSIG_V_WPARAM_POINT   = 17,   // void (WPARAM, LOWORD(lParam), HIWORD(lParam))
    MSGSIG_I                = 35,   // int  ()
    MSGSIG_V_MESSAGE_HWND   = 38,   // void (message, hwnd)
    MSGSIG_I_MESSAGE_HWND   = 39,   // int  (message, hwnd)
    MSGSIG_V_ID_MESSAGE_HWND = 40,  // void (UINT nId, message, hwnd)
    MSGSIG_I_ID_MESSAGE_HWND = 41,  // int  (UINT nId, message, hwnd)
    MSGSIG_V_MSG_RESULT     = 44,   // void (MSG*); handled unless it set the result field
    MSGSIG_V_MSG_ID_RESULT  = 45,   // void (MSG*, UINT nId); as 44
    MSGSIG_V_MSG            = 46,   // void (MSG*)
    MSGSIG_I_MSG            = 47,   // int  (MSG*)
};
