#pragma once

#include <windows.h>    // BYTE, DWORD, C_ASSERT
#include <stddef.h>     // offsetof

// SSkillListEntry (operator new 0xC, owned by the skill window's lists, SPlayerSkillLists): one mastery
// or skill of the local character's spawn packet (CICPlayer::ReadSkillLists 0x9D92B0).
struct SSkillListEntry
{
    DWORD dwId;         // +0x00 mastery / skill id
    BYTE  byLevel;      // +0x04 1 before the read (mastery level / skill enabled)
    BYTE  abyPad05[3];  // +0x05
    void* pRecord;      // +0x08 the data record (mastery: 0x937010, skill: 0x93F250)
};
C_ASSERT(offsetof(SSkillListEntry, byLevel) == 0x04);
C_ASSERT(offsetof(SSkillListEntry, pRecord) == 0x08);
C_ASSERT(sizeof(SSkillListEntry) == (sizeof(void*) == 8 ? 16 : 0x0C));
