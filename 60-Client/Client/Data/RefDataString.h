#pragma once

// RefDataString.h: the text column setters of the client data loaders (free functions,
// sro_client 0x97F860 / 0x97F920, obj range of QuestData.cpp; no names in the binary, function
// names ours). A column "xxx" means empty; nFolder 1 / 2 put "icon\" / "res\" in front of a
// non-empty value (the file columns of the Ref* tables).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString

enum
{
    REFDATA_FOLDER_NONE = 0,
    REFDATA_FOLDER_ICON = 1,        // "icon\"
    REFDATA_FOLDER_RES  = 2,        // "res\"
};

// 0x97F860 (narrow). Returns nothing the callers use (eax is whatever the last call left).
void SetRefDataString(LString* pstr, const char* psz, int nFolder);
// 0x97F920 (wide)
void SetRefDataString(LWString* pstr, const wchar_t* psz, int nFolder);
