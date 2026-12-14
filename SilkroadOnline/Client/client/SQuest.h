#pragma once

#include <windows.h>
#include <stddef.h>

#include "SQuestInfo.h"   // base: quest-info record (vftable 0xDDF224, sizeof 0x30)

class CQuestData;         // +0x30 resolved quest-data record (client/CQuestData.h)

// SQuest (RTTI .?AUSQuest@@, a global-scope struct). vftable 0x00DDF234 (its own, one virtual slot =
// scalar deleting destructor 0x008BA1B0). Derives SQuestInfo and appends a single field: the resolved
// CQuestData* for this quest's id. Instances are made by CQuestManager::AddQuest 0x008BA1F0 with a plain
// CRT operator new(0x34) (not pooled) and freed through the vtable slot-0 deleting destructor.
//
// AddQuest inlines the construction (operator new(0x34), SQuestInfo::Construct 0x008B9FC0, then swaps the
// vftable to 0xDDF234) and does NOT initialise +0x30 - it relies on calling ResolveQuestData right after.
struct SQuest : public SQuestInfo
{
public:
    // No standalone ctor exists in the binary (AddQuest inlines it). This chains the base ctor and clears
    // m_questData. quirk: the original leaves m_questData uninitialised until ResolveQuestData runs; zeroing
    // it here is harmless and behaviour-equivalent, since AddQuest always resolves before any read.
    SQuest();

    // vtable slot 0 = scalar deleting destructor 0x008BA1B0: chains the SQuestInfo dtor body then, if the
    // delete flag is set, frees the block. SQuest owns nothing extra, so the body is empty and the base
    // ~SQuestInfo does the teardown; the compiler emits the scalar deleting thunk.
    virtual ~SQuest();

    // 0x008B5DB0: look the quest id up in the global quest-data table and cache the record pointer (NULL on
    // miss - consumers tolerate it).
    void ResolveQuestData();

public:
    CQuestData* m_questData;   // +0x30  resolved quest-data record, or NULL if the id is not in the table
};

C_ASSERT(sizeof(SQuest) == (sizeof(void*) == 8 ? 72 : 0x34));
C_ASSERT(offsetof(SQuest, m_questData) == (sizeof(void*) == 8 ? 64 : 0x30));
C_ASSERT(sizeof(SQuestInfo) == (sizeof(void*) == 8 ? 64 : 0x30));
