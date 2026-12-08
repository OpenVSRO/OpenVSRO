#include "SpecialItemSet.h"

#include "Client/Object/TypeID.h"      // STypeID

SpecialItemIdSet& GetSpecialItemSet()
{
    static SpecialItemIdSet s_setSpecialItemId;
    return s_setSpecialItemId;
}

// 0x9734A0 (cdecl): case-insensitive compare of the first nCount characters; 0 when they are equal
// (CompareStringA - 2).
static int CompareCodeNamePrefix(const char* pszName, const char* pszPrefix, int nCount)
{
    return CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE,
                          pszName, nCount, pszPrefix, nCount) - CSTR_EQUAL;
}

void RegisterSpecialItem(SpecialItemIdSet& setId, DWORD dwItemId, const WORD* pwTypeWord,
                         const LString& strCodeName)
{
    const STypeID type(*pwTypeWord);
    const bool bSpecialType = type.IsItem()
        && ((type.GetTID2() == 3 && type.GetTID3() == 8)
            || type.GetTID2() == 2
            || (type.GetTID2() == 1 && type.GetTID3() == 13));
    const char* pszName = strCodeName.c_str();
    if ( bSpecialType
        || !CompareCodeNamePrefix(pszName, "ITEM_QNO", 8)
        || !CompareCodeNamePrefix(pszName, "ITEM_QTUTORIAL", 14)
        || !CompareCodeNamePrefix(pszName, "ITEM_QSP", 8)
        || !CompareCodeNamePrefix(pszName, "ITEM_QCX", 8)
        || !CompareCodeNamePrefix(pszName, "ITEM_ETC_E", 10)
        || !CompareCodeNamePrefix(pszName, "SN_ITEM_EVENT", 13)
        || !CompareCodeNamePrefix(pszName, "SN_ITEM_ETC_TAIWAN_50000_GOLD", 29) )
    {
        setId.insert(dwItemId);
    }
}
