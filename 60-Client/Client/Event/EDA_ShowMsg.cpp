#include "EDA_ShowMsg.h"
#include "BSNet/Msg/Msg.h"

// The event daemon's text action (ED_Job.cpp of the original; the game server keeps its own copy).
// The client build has no count assert.

// 0x4F1FB0 (slot 0)
BOOL EDA_ShowMsg::Write(CMsg* pMsg)
{
    pMsg->WriteBytes(&m_by08, 1);
    BYTE byCount = (BYTE)m_vecText.size();
    pMsg->WriteBytes(&byCount, 1);
    for (int i = 0; i < byCount; ++i)
        *pMsg << m_vecText[i].c_str();
    return TRUE;
}

// 0x4F4490 (slot 1)
BOOL EDA_ShowMsg::Read(CMsg* pMsg)
{
    *pMsg >> m_by08;
    int nCount = pMsg->ReadForwardOnly<BYTE>();
    m_vecText.resize(nCount);
    LString strText;
    for (int i = 0; i < nCount; ++i)
    {
        *pMsg >> strText;
        m_vecText[i].assign(strText, 0, LString::npos);
    }
    return TRUE;
}
