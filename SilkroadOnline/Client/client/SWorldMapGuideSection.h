#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LString, LWString

// SWorldMapGuideSection: one "#section" header row of worldmapguidedata.txt whose flag column is 1
// (data type 89 of CGlobalDataManager::LoadData 0x952890: operator new(0x3C), string init
// 0x8EC8C0). Appended to CGlobalDataManager's vector at +0x7F8. No vptr, name ours.
struct SWorldMapGuideSection
{
    int         nKind;          // +00 the section: 1 MAP_MANAGER, 2 AREA, 3 MONSTER, 4 QUEST
    LString     strCodeName;    // +04 the code-name column (converted to ANSI)
    LWString    strText;        // +20 the text column
};

C_ASSERT(FIELD_OFFSET(SWorldMapGuideSection, strCodeName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(SWorldMapGuideSection, strText) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(sizeof(SWorldMapGuideSection) == (sizeof(void*) == 8 ? 72 : 0x3C));
