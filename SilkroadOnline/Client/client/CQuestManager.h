#pragma once

#include <windows.h>
#include <stddef.h>             // offsetof
#include "BSLib/PoolStl.h"      // LMap / LList

struct SQuest;
struct SQuestInfo;
struct SQuestStateRecord;

// CQuestManager (RTTI .?AVCQuestManager@@, vftable 0xDDF22C, one slot: the scalar deleting destructor
// 0x8BA160). No base. sizeof 0x40 (CICPlayer's constructor: operator new(0x40), kept at
// CICPlayer::m_pQuestManager +0x20D0). The local character's quests from the spawn packet
// (CICPlayer::ReadQuestData) and the quest packets: the quest records by id (SQuest, in a map and in
// arrival order), the quest states by quest id (SQuestStateRecord copies), the states that name an NPC
// indexed by that NPC's GID (the quest marks over the NPCs), and the objective ids.
class CQuestManager
{
public:
    typedef LMap<DWORD, SQuestStateRecord*>::Type   StateMap;   // quest id -> state (operator new, freed with free)
    typedef LMap<DWORD, SQuestStateRecord*>::Type   NpcMap;     // NPC GID -> state (not owned)
    typedef LMap<DWORD, SQuest*>::Type              QuestMap;   // quest id -> quest (owned through m_listQuests)
    typedef LList<SQuest*>::Type                    QuestList;
    typedef LList<DWORD>::Type                      IdList;

    // 0x8BA070
    CQuestManager();
    // slot 0 (scalar deleting destructor 0x8BA160): body 0x8B9E80, the members only (ClearQuests is the
    // owner's job before the delete).
    virtual ~CQuestManager();

    // 0x8B8F00: free every quest state, delete every quest, empty the quest map and the NPC index (the
    // original keeps the NPC index pointing at the freed states).
    void ClearQuests();
    // 0x8B9070: rebuild the NPC index from the states that name an NPC (FLAG_HAS_EXTRA: dwExtra is the
    // NPC's GID; the first state of a GID wins).
    void RebuildActiveQuestIndex();
    // 0x8B9150: the state the NPC dwNpcGID shows a mark for; NULL when none.
    SQuestStateRecord* FindActiveQuest(DWORD dwNpcGID);
    // 0x8B91B0: take the quest dwQuestId out of the map and the list (a debug line when it is not
    // there). BUG(CL-2105): the SQuest is not deleted.
    void RemoveQuestEntry(DWORD dwQuestId);
    // 0x8B9290: the quest dwQuestId; NULL when it is not there.
    SQuest* FindQuest(DWORD dwQuestId);
    // 0x8B9820: a copy of *pRecord filed under dwQuestId (kept: an id already there), then the NPC
    // index rebuilt.
    void AddQuestState(DWORD dwQuestId, const SQuestStateRecord* pRecord);
    // 0x8B98A0: the state of dwQuestId freed and dropped, then the NPC index rebuilt; nothing for an
    // unknown id (the original frees the end node's value).
    void RemoveQuestState(DWORD dwQuestId);
    // 0x8B9B00: byKind 0 adds the state of dwQuestId, 1 removes it; other kinds are ignored.
    void UpdateQuestState(BYTE byKind, DWORD dwQuestId, const SQuestStateRecord* pRecord);
    // 0x8B9910: append an objective id.
    void AddObjectiveId(DWORD dwId);
    // 0x8BA1F0: a new SQuest copied from *pInfo (its quest data resolved) filed by id and appended to
    // the list; deleted again when the id is there already.
    void AddQuest(const SQuestInfo* pInfo);

    // (Inline accessors 0x8B5DE0 / 0x8B5DD0 / 0x8B5DF0 / 0x8B5E00.)
    StateMap&  GetQuestStates()  { return m_mapStates; }
    NpcMap&    GetNpcQuests()    { return m_mapNpcQuests; }
    QuestMap&  GetQuests()       { return m_mapQuests; }
    QuestList& GetQuestList()    { return m_listQuests; }

public:
    StateMap  m_mapStates;      // +0x04
    NpcMap    m_mapNpcQuests;   // +0x10
    QuestMap  m_mapQuests;      // +0x1C
    QuestList m_listQuests;     // +0x28
    IdList    m_listObjectiveIds; // +0x34

private:
    CQuestManager(const CQuestManager&);              // not defined
    CQuestManager& operator=(const CQuestManager&);   // not defined
};

C_ASSERT(sizeof(CQuestManager) == (sizeof(void*) == 8 ? 88 : 0x40));
C_ASSERT(offsetof(CQuestManager, m_mapStates) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CQuestManager, m_mapNpcQuests) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CQuestManager, m_mapQuests) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(CQuestManager, m_listQuests) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(CQuestManager, m_listObjectiveIds) == (sizeof(void*) == 8 ? 72 : 0x34));
