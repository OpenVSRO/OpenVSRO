#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SStoredEntry: a letter of the in-game mail box, an element of
// CCharacterDependentData::m_listStoredEntries (operator new 0x44, the letters the server sends in
// ReadStoredEntries 0x9976A0; the text follows when a letter is read, SetStoredEntryText 0x997840).
// Constructor 0x98C720, destructor 0x98B060 (the two strings). Shown by the letter window (CNIFLetter)
// and its rows (CNIFLetterSlot).
struct SStoredEntry
{
    // 0x98C720
    SStoredEntry() : dwValue1C(0), dwPackedTime(0), byReadState(0) {}

    LWString strSender;         // +0x00 the sender's name (the row title; the read view's name line)
    DWORD    dwValue1C;         // +0x1C (from the list packet; not read by the letter window)
    LWString strText;           // +0x20 the letter text (SetStoredEntryText)
    DWORD    dwPackedTime;      // +0x3C year - 2000 (bits 0..5), month (6..9), day (10..14),
                                //       hour (15..19), minute (20..25)
    BYTE     byReadState;       // +0x40 0 unread, 1 read (SetStoredEntryText sets it)
    BYTE     abyReserved41[3];
};
C_ASSERT(sizeof(SStoredEntry) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(offsetof(SStoredEntry, dwValue1C) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SStoredEntry, strText) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(offsetof(SStoredEntry, dwPackedTime) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(offsetof(SStoredEntry, byReadState) == (sizeof(void*) == 8 ? 76 : 0x40));
