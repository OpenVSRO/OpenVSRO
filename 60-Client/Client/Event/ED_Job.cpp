#include "ED_Job.h"
#include "EDA_ShowMsg.h"
#include "EDA_SpawnGObj.h"
#include "BSNet/Msg/Msg.h"

// The event daemon's job (ED_Job.cpp of the original; the game server keeps its own copy).

// 0x4F29F0
ED_Job::ED_Job()
    : m_dw24(0)
    , m_dw2C(0)
{
    Clear();
}

// 0x4F2DC0
ED_Job::~ED_Job()
{
    Clear();
}

// 0x4F24E0
void ED_Job::Clear()
{
    m_strName.clear();
    // BUG(CL-1975): the actions are freed without their destructors (the texts of an EDA_ShowMsg
    // leak); ED_Action has no virtual destructor.
    for (unsigned int i = 0; i < m_vecAction.size(); ++i)
        delete m_vecAction[i];
    m_vecAction.clear();
}

// 0x4F2C00 (slot 0)
BOOL ED_Job::Write(CMsg* pMsg, DWORD dwVersion)
{
    pMsg->WriteBytes(&dwVersion, 4);
    *pMsg << m_strName.c_str();
    pMsg->WriteBytes(&m_by20, 1);
    pMsg->WriteBytes(&m_dw24, 4);
    pMsg->WriteBytes(&m_dw28, 4);
    pMsg->WriteBytes(&m_dw2C, 4);
    BYTE byCount = (BYTE)m_vecAction.size();
    pMsg->WriteBytes(&byCount, 1);
    for (unsigned int i = 0; (int)i < byCount; ++i)
    {
        ED_Action* pAction = m_vecAction[i];
        BYTE byType = (BYTE)pAction->m_nType;
        pMsg->WriteBytes(&byType, 1);
        if (!pAction->Write(pMsg))
            return FALSE;
    }
    return TRUE;
}

// 0x4F2E60 (slot 1)
BOOL ED_Job::Read(CMsg* pMsg)
{
    DWORD dwVersion = 0;
    *pMsg >> dwVersion;
    if (dwVersion != VERSION)
    {
        pMsg->SkipRemaining();
        return FALSE;
    }

    *pMsg >> m_strName;
    *pMsg >> m_by20;
    *pMsg >> m_dw24;
    *pMsg >> m_dw28;
    *pMsg >> m_dw2C;
    int nCount = pMsg->ReadForwardOnly<BYTE>();
    m_vecAction.resize(nCount);
    for (unsigned int i = 0; (int)i < nCount; ++i)
    {
        BYTE byType = pMsg->ReadForwardOnly<BYTE>();
        ED_Action* pAction;
        if (byType == ED_ACTION_SPAWN_GOBJ)
        {
            pAction = new EDA_SpawnGObj;
            pAction->m_nType = ED_ACTION_SPAWN_GOBJ;
        }
        else if (byType == ED_ACTION_SHOW_MSG)
        {
            pAction = new EDA_ShowMsg;
            pAction->m_nType = ED_ACTION_SHOW_MSG;
        }
        else
        {
            // The rest of the message stays unread and the job keeps the actions read so far.
            return FALSE;
        }

        if (!pAction->Read(pMsg))
        {
            pMsg->SkipRemaining();
            // BUG(CL-1975): as Clear.
            delete pAction;
            Clear();
            return FALSE;
        }
        m_vecAction[i] = pAction;
    }
    return TRUE;
}
