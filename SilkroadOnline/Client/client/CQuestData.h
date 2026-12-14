#pragma once

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"   // LWString / LList / LMultiMap over the pooled allocator

// CQuestData (sro_client). Polymorphic root, no base. vftable 0x00DE1178, 1 slot =
// scalar deleting destructor 0x97E790. Object size 0xC4 (the CGlobalDataManager loader at
// sub_952890 case 25 does operator new(0xC4) before the constructor; plain new, no CMemPool).
// Filled by two tables of CGlobalDataManager::LoadData: questdata.txt (data type 25, ParseRecord)
// and questcontentsdata.txt (data type 26, ParseContents and, after the table, AssignReferenceList).
//
// Owns six pooled wide strings and one pooled list<DWORD>. The original runs the ctor/dtor through
// member-init/teardown helpers (sub_97E7B0 / sub_97E660) invoked with `this+4`; those are the
// compiler's inlined LWString/LList member ctors/dtors, so they are NOT ported as functions - the
// members default-construct and tear down on their own here.
//
// Field names past the code name are semantic guesses (the questdata.txt columns); rename once the
// CIFQuestReward consumers are ported. m_byType > 0x6E (110) makes the global data loader discard
// the record - not this class's concern.
class CStringProcessW;
struct STRING_SEPARATORS_W;

class CQuestData
{
public:
    // The questcontentsdata.txt references: a quest code name -> the ids of the quests whose row
    // names it (LoadData's local multimap; MapInsertEqualWString 0x57F260).
    typedef LMultiMap<LWString, DWORD>::Type QuestRefMap;

    CQuestData();            // 0x97E870
    virtual ~CQuestData();   // body 0x97E780; vtable slot 0 deleting thunk 0x97E790

    // 0x97E460 (inline): the record part (m_dwId onwards).
    DWORD* GetData() { return &m_dwId; }

    // 0x97E470: one questdata.txt row; returns the quest ID.
    DWORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);
    // 0x97E890: the rest of a questcontentsdata.txt row (its first column, the quest code name, is
    // the loader's). Every code name of the comma list column (unless "xxx") is filed in *pRefs with
    // this quest's ID. Returns the quest ID.
    DWORD ParseContents(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, QuestRefMap* pRefs);
    // 0x97EF70 (index AssignReferenceList; the list taken by value): the ids of the quests that name
    // this one in questcontentsdata.txt.
    void AssignReferenceList(LList<DWORD>::Type listIds);

public:
    DWORD     m_dwId;        // +0x04  record key
    LWString  m_strCodeName; // +0x08  the quest code name (questcontentsdata.txt's key)
    BYTE      m_byType;      // +0x24  loader checks `> 0x6E`
    // +0x25..+0x27 padding
    LWString  m_str1;        // +0x28
    LWString  m_str2;        // +0x44
    LWString  m_str3;        // +0x60
    LWString  m_str4;        // +0x7C
    LWString  m_str5;        // +0x98
    BYTE      m_byFlagA;     // +0xB4  not set by ctor; ParseContents writes it
    BYTE      m_byFlagB;     // +0xB5  ctor default 0xFF
    BYTE      m_byFlagC;     // +0xB6  ctor default 0
    // +0xB7 padding
    LList<DWORD>::Type m_listReferrerIds; // +0xB8  AssignReferenceList (12-byte nodes)
};

C_ASSERT(sizeof(LWString) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(sizeof(LList<DWORD>::Type) == (sizeof(void*) == 8 ? 16 : 0xC));
C_ASSERT(offsetof(CQuestData, m_dwId) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CQuestData, m_strCodeName) == (sizeof(void*) == 8 ? 16 : 0x08));
C_ASSERT(offsetof(CQuestData, m_byType) == (sizeof(void*) == 8 ? 48 : 0x24));
C_ASSERT(offsetof(CQuestData, m_str1) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CQuestData, m_str2) == (sizeof(void*) == 8 ? 88 : 0x44));
C_ASSERT(offsetof(CQuestData, m_str3) == (sizeof(void*) == 8 ? 120 : 0x60));
C_ASSERT(offsetof(CQuestData, m_str4) == (sizeof(void*) == 8 ? 152 : 0x7C));
C_ASSERT(offsetof(CQuestData, m_str5) == (sizeof(void*) == 8 ? 184 : 0x98));
C_ASSERT(offsetof(CQuestData, m_byFlagA) == (sizeof(void*) == 8 ? 216 : 0xB4));
C_ASSERT(offsetof(CQuestData, m_byFlagB) == (sizeof(void*) == 8 ? 217 : 0xB5));
C_ASSERT(offsetof(CQuestData, m_byFlagC) == (sizeof(void*) == 8 ? 218 : 0xB6));
C_ASSERT(offsetof(CQuestData, m_listReferrerIds) == (sizeof(void*) == 8 ? 224 : 0xB8));
C_ASSERT(sizeof(CQuestData) == (sizeof(void*) == 8 ? 240 : 0xC4));
