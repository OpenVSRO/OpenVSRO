#pragma once

#include <windows.h>

#include "BSLib/PoolStl.h"      // LWString, LString

// SGroupWorldConfig: the timed-job texts of one group world (groupworld_config_forclient.txt, data
// type 106 of CGlobalDataManager::LoadData 0x952890: operator new(0x58), string init 0x8ECA20),
// filed by id at +0x854 (FindRecordAt2132 0x9373B0 / InsertRecordAt2132 0x937410). Every row sets
// one value. No vptr; names ours from the row keys.
struct SGroupWorldConfig
{
    DWORD       dwCoolTime;     // +00 TIMEDJOB_COOL_TIME_FORCLIENT (minutes in the file, seconds here)
    LWString    strSubject;     // +04 TIMEDJOB_SUBJECT_FORCLIENT
    LWString    strExplanation; // +20 TIMEDJOB_EXPANATION_FORCLIENT
    LString     strIconUrl;     // +3C TIMEDJOB_ICONURL_FORCLIENT (converted to ANSI)
};

C_ASSERT(FIELD_OFFSET(SGroupWorldConfig, strExplanation) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SGroupWorldConfig, strIconUrl) == (sizeof(void*) == 8 ? 72 : 0x3C));
C_ASSERT(sizeof(SGroupWorldConfig) == (sizeof(void*) == 8 ? 104 : 0x58));
