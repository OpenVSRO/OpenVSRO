#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"      // LMap / LVector : the client's pooled (allocator_nonthread) std:: containers

class CMsgStreamBuffer;
#include "__SQuestContents.h"   // owning value type of m_contents (complete type: ctor + virtual dtor + Assign)

// SQuestInfo (RTTI .?AUSQuestInfo@@, a global-scope struct). vftable 0x00DDF224, one virtual slot
// (the scalar deleting destructor 0x008BA050, which calls the dtor body 0x008B9CC0). No base.
// sizeof==0x30. It is the base of SQuest (sizeof 0x34, which appends a resolved quest-data pointer and
// swaps in its own vftable). A quest-info record parsed from the server stream: an id, a few scalar/flag
// bytes, a map of per-index quest-contents (owning raw __SQuestContents* values), and a vector of ids.
struct SQuestInfo
{
public:
    // Key is an unsigned quest-content index (<256 on the wire, stored as DWORD). Value is a raw,
    // OWNING __SQuestContents* (the map itself does not free them; ClearContents / the dtor do).
    typedef LMap<DWORD, __SQuestContents*>::Type ContentsMap;   // +0x14, 12-byte std::map control block
    typedef LVector<DWORD>::Type                 IdVector;      // +0x20, 16-byte std::vector control block

    // 0x008B9FC0: install the vftable, default-construct both containers, zero the scalar/flag bytes and
    // set m_param0C to -1. The SQuest ctor then overwrites the vftable with its own.
    SQuestInfo();
    // 0x008B9CC0 (dtor body; scalar deleting destructor 0x008BA050 is compiler-generated, vslot 0):
    // ClearContents, then the vector and map members tear themselves down via their own destructors.
    virtual ~SQuestInfo();

    // 0x008B8E50: delete every owned __SQuestContents, then empty the map. Leaves m_ids and the scalars
    // untouched.
    void ClearContents();

    // 0x008B9680 (retn 4, return value ignored by callers): deep-copy assignment. No self-assign guard
    // in the original (self-assign would delete the objects it then iterates) - preserved.
    SQuestInfo& Assign(const SQuestInfo& src);

    // 0x008B8D80 (retn 4): return the __SQuestContents for key, creating and inserting one if absent.
    __SQuestContents* GetOrCreateContents(DWORD key);

    // 0x008B94D0 (retn 4): the rest of a quest-info packet record (the caller has read m_questId):
    // the three bytes, then the optional fields m_flags selects (0x04 m_param0C, 0x08 m_byte10,
    // 0x10 contents, 0x40 ids). Without 0x04, m_param0C stays -1 unless the quest's data has
    // m_byFlagC set (then 0), and the id vector is emptied.
    void ReadFromPacket(CMsgStreamBuffer* pMsg);

public:
    DWORD      m_questId;        // +0x04  quest id (key of CQuestManager maps; arg of the quest-data lookup)
    BYTE       m_byte08;         // +0x08  first stream byte
    BYTE       m_byte09;         // +0x09
    BYTE       m_flags;          // +0x0A  0x04:m_param0C 0x08:m_byte10 0x10:contents 0x40:m_ids
    BYTE       m_pad0B;          // +0x0B  alignment padding
    DWORD      m_param0C;        // +0x0C  default -1
    BYTE       m_byte10;         // +0x10  read when flags&0x08
    BYTE       m_contentCount;   // +0x11  stream count of contents entries
    BYTE       m_pad12[2];       // +0x12  alignment padding
    ContentsMap m_contents;      // +0x14  index -> owning __SQuestContents*
    IdVector    m_ids;           // +0x20  list of DWORD ids (read when flags&0x40)
};

C_ASSERT(sizeof(SQuestInfo) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(offsetof(SQuestInfo, m_questId) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(SQuestInfo, m_byte08) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(SQuestInfo, m_byte09) == (sizeof(void*) == 8 ? 13 : 0x09));
C_ASSERT(offsetof(SQuestInfo, m_flags) == (sizeof(void*) == 8 ? 14 : 0x0A));
C_ASSERT(offsetof(SQuestInfo, m_pad0B) == (sizeof(void*) == 8 ? 15 : 0x0B));
C_ASSERT(offsetof(SQuestInfo, m_param0C) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(SQuestInfo, m_byte10) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(SQuestInfo, m_contentCount) == (sizeof(void*) == 8 ? 21 : 0x11));
C_ASSERT(offsetof(SQuestInfo, m_pad12) == (sizeof(void*) == 8 ? 22 : 0x12));
C_ASSERT(offsetof(SQuestInfo, m_contents) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(SQuestInfo, m_ids) == (sizeof(void*) == 8 ? 40 : 0x20));
