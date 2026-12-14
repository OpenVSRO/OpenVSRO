#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"                           // LWString / LVector over the pooled allocator
#include "gfx/gfxmainframe/StringProcessW.h"         // CStringProcessW + STRING_SEPARATORS_W

// CQuestRewardData (sro_client). Polymorphic root, no base. vftable 0x00DE1180, 1 slot =
// scalar deleting destructor 0x97F660. Object size 0x14 (vftable + a 0x10-byte payload). Built by
// the global quest loader (sub_952890); plain new, no CMemPool (the deleting dtor frees via CRT
// free, 0xB42C7C).
//
// The reward definition is one line of a wide data table read through CStringProcessW. The owned
// params block and item list are raw CRT heap objects (operator new 0xB43693 / free 0xB42C7C), not
// pooled; the item list carries a pooled LVector of owned text entries that the quest loader fills
// afterwards via GetRewardPayload()->pItemList->vecTexts.push_back.
//
// Field names (dwParamN, dwValueN, bFlagN) are semantic guesses; only the offsets and types are
// verified from the binary.

// 0x14. Five DWORDs parsed from the line (raw operator new / free). Stored in the binary's order:
// dwParam0 is read first but sits at +04, dwParam1 (read second) at +00.
struct SQuestRewardParams
{
    SQuestRewardParams()
        : dwParam1(0), dwParam0(0), dwParam2(0), dwParam3(0), dwParam4(0)
    {
    }

    DWORD dwParam1;   // +00  read 2nd of the five
    DWORD dwParam0;   // +04  read 1st of the five
    DWORD dwParam2;   // +08  3rd
    DWORD dwParam3;   // +0C  4th
    DWORD dwParam4;   // +10  5th
};
C_ASSERT(sizeof(SQuestRewardParams) == 20);
C_ASSERT(offsetof(SQuestRewardParams, dwParam0) == 4);
C_ASSERT(offsetof(SQuestRewardParams, dwParam4) == 16);

// 0x24. One text entry of the item list: a pooled wide string plus two DWORDs. Created by the quest
// loader (sub_952890, operator new 0x24 + LWString ctor 0x8EC9A0) and owned by the vector below;
// CQuestRewardData's destructor deletes each one (the LWString releases its pooled buffer, then the
// node is CRT-freed).
struct SQuestRewardText
{
    SQuestRewardText()
        : dwValue0(0), dwValue1(0)
    {
    }

    LWString strText;    // +00 (0x1C)
    DWORD    dwValue0;   // +1C  loader writes it
    DWORD    dwValue1;   // +20  loader writes it
};
C_ASSERT(sizeof(SQuestRewardText) == (sizeof(void*) == 8 ? 40 : 0x24));
C_ASSERT(offsetof(SQuestRewardText, dwValue0) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SQuestRewardText, dwValue1) == (sizeof(void*) == 8 ? 36 : 0x20));

// 0x18. Raw CRT heap object (operator new 0x18 / free). Five flag bytes around a pooled vector of
// owned text entries. bFlag4 is never read from the text (zeroed here; the loader sets it).
struct SQuestRewardItemList
{
    SQuestRewardItemList()
        : bFlag0(0), bFlag1(0), bFlag2(0), bFlag3(0), bFlag4(0), bFlag5(0)
    {
    }

    BYTE                              bFlag0;     // +00  read 2nd of the five flags
    BYTE                              bFlag1;     // +01  3rd
    BYTE                              bFlag2;     // +02  4th
    BYTE                              bFlag3;     // +03  5th
    LVector<SQuestRewardText*>::Type  vecTexts;   // +04  (0x10: proxy/first/last/end)
    BYTE                              bFlag4;      // +14  zeroed, never read from the text
    BYTE                              bFlag5;      // +15  read 1st of the five flags
};
C_ASSERT(sizeof(SQuestRewardItemList) == (sizeof(void*) == 8 ? 40 : 0x18));
C_ASSERT(offsetof(SQuestRewardItemList, vecTexts) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SQuestRewardItemList, bFlag4) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(SQuestRewardItemList, bFlag5) == (sizeof(void*) == 8 ? 33 : 0x15));

// 0x10. Embedded at CQuestRewardData+4; GetRewardPayload() returns a pointer to it.
struct SQuestRewardPayload
{
    DWORD                 dwRewardID;   // +00  ReadInt #1, the record id (return of ReadRewardDefinition)
    BYTE                  bHasReward;   // +04  ReadInt #2 as a byte (callers test [payload+4])
    SQuestRewardParams*   pParams;      // +08  owned, NULL until read (CQuestRewardData this+0xC)
    SQuestRewardItemList* pItemList;    // +0C  owned, NULL until read (CQuestRewardData this+0x10)
};
C_ASSERT(sizeof(SQuestRewardPayload) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(SQuestRewardPayload, bHasReward) == 4);
C_ASSERT(offsetof(SQuestRewardPayload, pParams) == 8);
C_ASSERT(offsetof(SQuestRewardPayload, pItemList) == (sizeof(void*) == 8 ? 16 : 0x0C));

class CQuestRewardData
{
public:
    CQuestRewardData();                                  // 0x97F040
    virtual ~CQuestRewardData();                         // body 0x97F540; vtable slot 0 deleting thunk 0x97F660

    // 0x97F060: returns &m_Payload (lea eax,[ecx+4]).
    SQuestRewardPayload* GetRewardPayload() { return &m_Payload; }

    // 0x97F2E0: parses one line of the reward table through pReader; returns the reward id.
    int ReadRewardDefinition(CStringProcessW* pReader, STRING_SEPARATORS_W* pSeparators);

public:
    SQuestRewardPayload m_Payload;   // +04
};

C_ASSERT(sizeof(LWString) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(LVector<SQuestRewardText*>::Type) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CQuestRewardData, m_Payload) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(sizeof(CQuestRewardData) == (sizeof(void*) == 8 ? 32 : 0x14));
