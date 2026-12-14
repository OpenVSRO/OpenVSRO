#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LWString

// SUIEventInfo: the 0xE8-byte request block the interface windows fill and hand to the game's
// request sender (CIFMessageBox +0x9A8, CIF_NPCTalk +0x7F8, CIFFortressBusiness +0x7C0,
// CIFFortressMakeItemWnd +0x808, CIFFortressWarApplyWnd +0x7F0, CIFTaxManagement +0x7E0, ...; the
// stdcall forwarders 0x648820 / 0x703D70 take it by value). The constructor (0x565EC0) clears the
// tail fields and calls Reset (0x565DD0), which clears the rest; the destructor is 0x565C70. Only the
// fields the ported code names are named; the others keep their offsets.
//
// The fortress answer 0xB05E (CNetProcessIn::OnFortressAnswer, CNetProcessIn +0x78) fills the same block:
// byType the answer kind, dwSenderId the fortress, dwField00 the selected NPC; the tax manager (kinds 0-2:
// wField0C the tax rate, nValue10 the collected tax, nValue18 the tax), byField20 (3 / 4), the business /
// war application schedule (aSchedule, byField7A; byField21 / dwField24 / byField28), the structures
// (dwField90 the structure, dwField94, byField98 the upgrade step), the item forge (byFieldA0, dwFieldA4
// the item, wFieldA8 the count, byFieldAA, nValueB0) and the guild introduction (dwFieldB8, wFieldC2,
// strText).

// One entry of SUIEventInfo::entries (32 bytes; destroyed by the range helper 0x565390).
struct SUIEventInfoEntry
{
    LWString strText;   // +0x00
    DWORD    dwValue;   // +0x1C
};
C_ASSERT(sizeof(SUIEventInfoEntry) == (sizeof(void*) == 8 ? 40 : 0x20));

struct SUIEventInfo
{
    // 0x565EC0
    SUIEventInfo();
    // 0x565C70: the text and the entry list (compiler-emitted member destruction).
    ~SUIEventInfo() {}

    // 0x565DD0: zero every field (+0x7A to 0xFF), empty the entry list and the text.
    void Reset();

    DWORD    dwField00;        // +0x00
    BYTE     byType;           // +0x04 request type (CIFMessageBox::ConfirmAction: 15 / 19, ...)
    BYTE     pad05[3];         // +0x05
    DWORD    dwSenderId;       // +0x08 CIFMessageBox: the local player's siege fortress
    WORD     wField0C;         // +0x0C
    WORD     wField0E;         // +0x0E
    __int64  nValue10;         // +0x10 CIFMessageBox::AcceptSelectionMessage: the selection value
    __int64  nValue18;         // +0x18 CIFMessageBox::CreateTaxLevyLayout: the current tax value
    BYTE     byField20;        // +0x20
    BYTE     byField21;        // +0x21
    BYTE     pad22[2];         // +0x22
    DWORD    dwField24;        // +0x24
    BYTE     byField28;        // +0x28
    BYTE     pad29;            // +0x29
    SYSTEMTIME aSchedule[5];   // +0x2A .. +0x79 (cleared as twenty dwords) the fortress business /
                               //   war application times (month, day, day of week, hour, minute)
    BYTE     byField7A;        // +0x7A Reset: 0xFF
    BYTE     pad7B;            // +0x7B
    LVector<SUIEventInfoEntry>::Type entries;   // +0x7C
    DWORD    dwTargetId;       // +0x8C
    DWORD    dwField90;        // +0x90
    DWORD    dwField94;        // +0x94
    BYTE     byField98;        // +0x98
    BYTE     pad99[7];         // +0x99 .. +0x9F
    BYTE     byFieldA0;        // +0xA0 the item forge answer carries the item block (not reset)
    BYTE     padA1[3];         // +0xA1 .. +0xA3
    DWORD    dwFieldA4;        // +0xA4 CIFMessageBox::ConfirmAction: the box's +0x878 value
    WORD     wFieldA8;         // +0xA8 CIFMessageBox::ConfirmNumericAction: the typed number
    BYTE     byFieldAA;        // +0xAA
    BYTE     padAB[5];         // +0xAB .. +0xAF
    __int64  nValueB0;         // +0xB0 the item forge answer's 64-bit value
    DWORD    dwFieldB8;        // +0xB8
    DWORD    dwFieldBC;        // +0xBC
    WORD     wFieldC0;         // +0xC0
    WORD     wFieldC2;         // +0xC2
    BYTE     abyFieldC4[4];    // +0xC4 .. +0xC7
    LWString strText;          // +0xC8
    DWORD    dwFieldE4;        // +0xE4
};

C_ASSERT(sizeof(SUIEventInfo) == (sizeof(void*) == 8 ? 256 : 0xE8));
C_ASSERT(offsetof(SUIEventInfo, byType)     == 0x04);
C_ASSERT(offsetof(SUIEventInfo, dwSenderId) == 0x08);
C_ASSERT(offsetof(SUIEventInfo, nValue10)   == 0x10);
C_ASSERT(offsetof(SUIEventInfo, nValue18)   == 0x18);
C_ASSERT(offsetof(SUIEventInfo, aSchedule)  == 0x2A);
C_ASSERT(offsetof(SUIEventInfo, byFieldA0) == (sizeof(void*) == 8 ? 172 : 0xA0));
C_ASSERT(offsetof(SUIEventInfo, byField7A)  == 0x7A);
C_ASSERT(offsetof(SUIEventInfo, entries) == (sizeof(void*) == 8 ? 128 : 0x7C));
C_ASSERT(offsetof(SUIEventInfo, dwTargetId) == (sizeof(void*) == 8 ? 152 : 0x8C));
C_ASSERT(offsetof(SUIEventInfo, byField98) == (sizeof(void*) == 8 ? 164 : 0x98));
C_ASSERT(offsetof(SUIEventInfo, dwFieldA4) == (sizeof(void*) == 8 ? 176 : 0xA4));
C_ASSERT(offsetof(SUIEventInfo, wFieldA8) == (sizeof(void*) == 8 ? 180 : 0xA8));
C_ASSERT(offsetof(SUIEventInfo, nValueB0) == (sizeof(void*) == 8 ? 192 : 0xB0));
C_ASSERT(offsetof(SUIEventInfo, wFieldC0) == (sizeof(void*) == 8 ? 208 : 0xC0));
C_ASSERT(offsetof(SUIEventInfo, strText) == (sizeof(void*) == 8 ? 216 : 0xC8));
C_ASSERT(offsetof(SUIEventInfo, dwFieldE4) == (sizeof(void*) == 8 ? 248 : 0xE4));
