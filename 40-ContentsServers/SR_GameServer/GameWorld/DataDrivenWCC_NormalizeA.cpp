#include "WorldContextController.h"

#include <string>

#include "SR_GameServer/Event/EventHandlers.h"        // GameReferenceData_GetParamString
#include "SR_GameServer/GameServerExtern.h"     // GetSingleton_CGameReferenceData
#include "ServerCommon/RefData/RefRecords.h"            // RefGameWorld

// DataDrivenWCC_NormalizeA.cpp: CDataDrivenWCC_NormalizeA (0x604B00 .. 0x604E00 of
// SR_GameServer).

namespace
{

// The "STRING" parameter of the world row's group (default "OFF"; one string object reused for
// the three parameters): TRUE when it reads "ON" (CompareStringA, user locale, case-sensitive).
BOOL NormalizeA_IsParamOn(const RefGameWorld* pWorldRef, const char* pszName, std::string& strValue)
{
    strValue.assign("OFF", 3);
    CGameReferenceData* pRef = GetSingleton_CGameReferenceData();
    if (GameReferenceData_GetParamString(pszName, pRef, pWorldRef->ConfigGroupCodeName128,
                                         strValue) != 1)
        return FALSE;
    int nLenOn = lstrlenA("ON");
    int nLen = lstrlenA(strValue.c_str());
    return CompareStringA(0x400, 0, strValue.c_str(), nLen, "ON", nLenOn) == CSTR_EQUAL;
}

}  // namespace

// CDataDrivenWCC_NormalizeA::vf01
int CDataDrivenWCC_NormalizeA::GetKind()
{
    return 7;
}

// CDataDrivenWCC_NormalizeA::ctor
CDataDrivenWCC_NormalizeA::CDataDrivenWCC_NormalizeA()
{
    m_bNoPartyRestrictAttack = FALSE;
    m_bNoPartyRestrictItem = FALSE;
    m_bNoPartyRestrictExp = FALSE;
}

// sub_604B90
CDataDrivenWCC_NormalizeA::~CDataDrivenWCC_NormalizeA()
{
}

// CDataDrivenWCC_NormalizeA::vf02: a parameter that is not "ON" keeps the flag as it is.
BOOL CDataDrivenWCC_NormalizeA::Init(WORD wWorldID)
{
    BOOL bResult = CDataDrivenWorldContextController::Init(wWorldID);
    if (!bResult)
        return bResult;
    std::string strValue;
    if (NormalizeA_IsParamOn(m_pWorldRef, "NOTEXIST_PARTY_RESTRICTION_ATTACK", strValue))
        m_bNoPartyRestrictAttack = TRUE;
    if (NormalizeA_IsParamOn(m_pWorldRef, "NOTEXIST_PARTY_RESTRICTION_ITEM", strValue))
        m_bNoPartyRestrictItem = TRUE;
    if (NormalizeA_IsParamOn(m_pWorldRef, "NOTEXIST_PARTY_RESTRICTION_EXP", strValue))
        m_bNoPartyRestrictExp = TRUE;
    return TRUE;
}
