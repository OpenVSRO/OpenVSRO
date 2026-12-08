#include "TeleportLink.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x976C60
CTeleportLink::CTeleportLink()
{
}

// 0x976C70
CTeleportLink::~CTeleportLink()
{
}

// 0x976C80: the restrictions are stored as Restrict<n>, Data<n>_1, Data<n>_2 for each n.
int CTeleportLink::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* /*pSeparators*/)
{
    m_Data.nOwnerTeleportID = pLine->ReadInt(NULL, true);
    m_Data.nTargetTeleportID = pLine->ReadInt(NULL, true);
    m_Data.nFee = pLine->ReadInt(NULL, true);
    m_Data.nRestrictBindMethod = pLine->ReadInt(NULL, true);
    m_Data.nRunTimeTeleportMethod = pLine->ReadInt(NULL, true);
    for (int i = 0; i < TELEPORT_LINK_RESTRICTIONS; ++i)
    {
        m_Data.anRestrict[i] = pLine->ReadInt(NULL, true);
        m_Data.anData1[i] = pLine->ReadInt(NULL, true);
        m_Data.anData2[i] = pLine->ReadInt(NULL, true);
    }
    return m_Data.nOwnerTeleportID;
}

// 0x976D20
STeleportLinkRecord* CTeleportLink::GetData()
{
    return &m_Data;
}

// 0x976D30
DWORD CTeleportLink::SetUserData(DWORD dwValue)
{
    m_dwUserData = dwValue;
    return dwValue;
}

// 0x976D40
DWORD CTeleportLink::GetUserData()
{
    return m_dwUserData;
}
