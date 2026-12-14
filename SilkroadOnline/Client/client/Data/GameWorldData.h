#pragma once

// GameWorldData.h: SGameWorldData, one row of gameworlddata.txt (the game worlds: instance /
// dungeon worlds). Obj GameWorldData.cpp (0x753280..0x753530, anchor: the assert path of
// SGameWorldConfigData::ReadValue). No RTTI (no virtual function); name ours after the file.
// Created by the data loader 0x952890 (GlobalDataManager.cpp, data type 56: new 0x44, then Read)
// and filed under the ID Read returns (0x92B6B0). Member names after the server's _RefGame_World
// row (RefGameWorld: ID, WorldCodeName128, Type, WorldMaxCount, WorldMaxUserCount,
// ConfigGroupCodeName128); the client file has only these six columns (the server's entry /
// leave / time columns are not read). The destructor is implicit (0x753210, the two strings,
// reached through the thunk 0x753270 from CGlobalDataManager::ReleaseAllData and the scalar
// deleting destructor 0x8CB6D0).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SGameWorldData (0x44)
struct SGameWorldData
{
    // 0x7533E0: the two strings empty; the other members are not set.
    SGameWorldData();

    // 0x753400: ID, the code name (through a local string, then assigned), type, the two counts
    // and the config group code name (read in place). Returns the ID (ax; the binary leaves the
    // rest of eax from the local string's release).
    WORD Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    WORD        wID;                        // +00 column 1 (the key)
    LWString    strWorldCodeName;           // +04 column 2
    BYTE        byType;                     // +20 column 3
    WORD        wWorldMaxCount;             // +22 column 4
    WORD        wWorldMaxUserCount;         // +24 column 5
    LWString    strConfigGroupCodeName;     // +28 column 6 (SGameWorldConfigData group)
};

C_ASSERT(FIELD_OFFSET(SGameWorldData, strWorldCodeName) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(FIELD_OFFSET(SGameWorldData, byType) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(FIELD_OFFSET(SGameWorldData, wWorldMaxCount) == (sizeof(void*) == 8 ? 42 : 0x22));
C_ASSERT(FIELD_OFFSET(SGameWorldData, wWorldMaxUserCount) == (sizeof(void*) == 8 ? 44 : 0x24));
C_ASSERT(FIELD_OFFSET(SGameWorldData, strConfigGroupCodeName) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(sizeof(SGameWorldData) == (sizeof(void*) == 8 ? 80 : 0x44));
