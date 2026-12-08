#include "SEventGuideCondition.h"

#include "BSLib/BSDebug.h"                       // BSAssertDialog (0x49E490)
#include "BSLib/PoolStl.h"                       // LWString
#include "gfxmainframe/String/StringProcessW.h"     // CStringProcessW::ReadInt / ReadToken
#include "Client/CGlobalDataManager.h"                  // g_GlobalDataManager (quest / character lookups)
#include "Client/Data/CCharacterData.h"                 // CCharacterData::GetRecord

static const char s_szGameGuideDataFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\GameGuideData.cpp";

// 0x977070. The shift count is the low byte of the id minus 81 (__allshl: 64 and more give 0), so
// guide ids 50001 .. 50064 map to bits 0 .. 63.
void SEventGuideCondition::UpdateGuideMask()
{
    if ( dwGuideId <= 50000 )
    {
        qwMask = 0;
        return;
    }
    const BYTE byShift = (BYTE)((BYTE)dwGuideId - 81);
    qwMask = byShift < 64 ? (unsigned __int64)1 << byShift : 0;
}

// 0x977E80
int SEventGuideCondition::ReadConditionReference(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators)
{
    if ( dwCategory == 2 )
    {
        LWString strCodeName;
        pStr->ReadToken(&strCodeName, pSeparators, true, false);
        dwCondition = g_GlobalDataManager.FindRecordIdByName(strCodeName);         // 0x926EC0
        return dwCondition ? 1 : 0;
    }
    if ( dwCategory == 3 )
    {
        LWString strCodeName;
        pStr->ReadToken(&strCodeName, pSeparators, true, false);
        CCharacterData* pChar = g_GlobalDataManager.FindCharacterDataByCodeName(strCodeName);   // 0x945AE0
        if ( !pChar )
            return 0;
        dwCondition = pChar->GetRecord()->dwID;
        return 1;
    }
    dwCondition = (DWORD)pStr->ReadInt(NULL, true);
    return 1;
}

// 0x978140
int SEventGuideCondition::Read(CStringProcessW* pStr, STRING_SEPARATORS_W* pSeparators)
{
    if ( !pStr && !BSAssertDialog(61, s_szGameGuideDataFile, "NULL != pStr") )
        __debugbreak();
    if ( !pSeparators && !BSAssertDialog(62, s_szGameGuideDataFile, "NULL != pStrEnd") )
        __debugbreak();

    dwCategory = (DWORD)pStr->ReadInt(NULL, true);
    if ( ReadConditionReference(pStr, pSeparators) != 1 )
        return 0;
    dwRepeatable = (DWORD)pStr->ReadInt(NULL, true);
    dwGuideId = (DWORD)pStr->ReadInt(NULL, true);
    UpdateGuideMask();
    return 1;
}
