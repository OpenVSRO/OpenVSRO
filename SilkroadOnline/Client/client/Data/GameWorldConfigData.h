#pragma once

// GameWorldConfigData.h: SGameWorldConfigData, one row of gameworldconfigdata.txt (the typed
// config values of a game world group). ReadValue lies in obj GameWorldData.cpp (0x753280, assert
// line 71 with that path); the constructor 0x901960 is an out-of-line copy in the
// TextStringManager.cpp range. No RTTI; name ours after the file. Created by the data loader
// 0x952890 (data type 87: new 0x90), which reads the three code strings itself (+00 / +1C / +38),
// passes a copy of the type string to ReadValue and appends the row to its list (+0x770,
// 0x93B7F0). Member names after the server's _RefGame_World_Config row (RefGameWorldConfig:
// GroupCodeName128, ValueCodeName128, Value, Type); the client keeps one member per value type.
// The destructor is implicit (inline in the manager).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LWString

class CStringProcessW;
struct STRING_SEPARATORS_W;

// SGameWorldConfigData (0x90)
struct SGameWorldConfigData
{
    // 0x901960: the four strings set to L"" (assign(L"", 0), 0x46EE40, in member order), the
    // values 0.
    SGameWorldConfigData();

    // 0x753280 (retn 0x24: the type string by value): the value column by the type: "STRING"
    // into strValue, "INT32" nValue, "INT64" n64Value, "FLOAT32" fValue, "FLOAT64" dValue;
    // another type asserts (line 71, "Parsing Error - Wrong Type !!!") and reads nothing.
    void ReadValue(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators,
                   LWString strValueType);

    LWString    strGroupCodeName;           // +00 column 1 (read by the loader)
    LWString    strValueCodeName;           // +1C column 2 (read by the loader)
    LWString    strType;                    // +38 column 3 (read by the loader)
    LWString    strValue;                   // +54 column 4 for "STRING"
    int         nValue;                     // +70 column 4 for "INT32"
    __int64     n64Value;                   // +78 column 4 for "INT64"
    float       fValue;                     // +80 column 4 for "FLOAT32"
    double      dValue;                     // +88 column 4 for "FLOAT64"
};

C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, strValueCodeName) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, strType) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, strValue) == (sizeof(void*) == 8 ? 96 : 0x54));
C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, nValue) == (sizeof(void*) == 8 ? 128 : 0x70));
C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, n64Value) == (sizeof(void*) == 8 ? 136 : 0x78));
C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, fValue) == (sizeof(void*) == 8 ? 144 : 0x80));
C_ASSERT(FIELD_OFFSET(SGameWorldConfigData, dValue) == (sizeof(void*) == 8 ? 152 : 0x88));
C_ASSERT(sizeof(SGameWorldConfigData) == (sizeof(void*) == 8 ? 160 : 0x90));
