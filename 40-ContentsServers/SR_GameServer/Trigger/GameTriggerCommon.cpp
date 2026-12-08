#include "GameTriggerCommon.h"
#include "GameTriggerAction.h"

#include <stdlib.h>

#include "BSLib/BSDebug.h"

#include "ServerCommon/RefData/RefRecords.h"
#include "ServerCommon/RefData/ReferenceData.h"

// ---------------------------------------------------------------------------------------------
// CGameTriggerCommon

// sub_67D100
CGameTriggerCommon::CGameTriggerCommon()
    : m_dw3C(0)
{
    CGameTriggerCommon::Clear();
}

// CGameTriggerCommon::dtor
CGameTriggerCommon::~CGameTriggerCommon()
{
    CGameTriggerCommon::Clear();
}

// CGameTriggerCommon::vf01 (two STL_string_clear calls)
void CGameTriggerCommon::Clear()
{
    m_strName.erase();
    m_str20.erase();
    m_dw3C = 0;
}

// CGameTriggerCommon::vf02
int CGameTriggerCommon::SetFromRef(const RefTriggerCommon* pRef)
{
    if (!pRef)
        return 0;
    m_strName.assign(pRef->CodeName128, 0, std::string::npos);
    m_str20.assign(pRef->ObjName128, 0, std::string::npos);
    if ((WORD)pRef->TID1 <= 0x100 && (WORD)pRef->TID2 <= 0x100 && (WORD)pRef->TID3 <= 0x100 &&
        (WORD)pRef->TID4 <= 0x100)
    {
        m_abTID[0] = (BYTE)pRef->TID1;
        m_abTID[1] = (BYTE)pRef->TID2;
        m_abTID[2] = (BYTE)pRef->TID3;
        m_abTID[3] = (BYTE)pRef->TID4;
        return 1;
    }
    BSAssertFail();
    return 0;
}
