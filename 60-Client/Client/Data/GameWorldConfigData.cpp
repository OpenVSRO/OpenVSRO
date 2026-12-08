#include "GameWorldConfigData.h"

#include "BSLib/BSDebug.h"                  // BSAssertDialog
#include "gfxmainframe/String/StringProcessW.h"

// ReadValue lies in GameWorldData.cpp in the binary (the assert path).
static const char s_szGameWorldDataFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\GameWorldData.cpp";

// 0x901960: the stores of the values in the binary order (float, int, int64 low, double, int64
// high).
SGameWorldConfigData::SGameWorldConfigData()
{
    strGroupCodeName = L"";
    strValueCodeName = L"";
    strType = L"";
    strValue = L"";
    fValue = 0.0f;
    nValue = 0;
    n64Value = 0;
    dValue = 0.0;
}

// 0x753280: the three first tests are inline compares (compare(0, size, L"...", n)), the float
// tests out-of-line operator== (0x47EA60); one source form.
void SGameWorldConfigData::ReadValue(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators,
                                     LWString strValueType)
{
    if (strValueType == L"STRING")
        pLine->ReadToken(&strValue, pSeparators, true, false);
    else if (strValueType == L"INT32")
        nValue = pLine->ReadInt(NULL, true);
    else if (strValueType == L"INT64")
        n64Value = pLine->ReadInt64(NULL, true);
    else if (strValueType == L"FLOAT32")
        fValue = pLine->ReadFloat(NULL, true);
    else if (strValueType == L"FLOAT64")
        dValue = pLine->ReadDouble(NULL, true);
    else if (!BSAssertDialog(71, s_szGameWorldDataFile, "Parsing Error - Wrong Type !!!"))
        __debugbreak();
}
