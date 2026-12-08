#include "CmdSrcNet.h"

#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "GameServerExtern.h"

// ---------------------------------------------------------------------------------------------
// CCmdDispatcher

void CCmdDispatcher::Dispatch(CMsg* pMsg)
{
    DWORD dwJID = 0;
    if ((int)pMsg->m_wReadPos + 4 > (int)pMsg->m_wWritePos)
    {
        pMsg->m_wReadPos = pMsg->m_wWritePos;
        return;
    }
    pMsg->m_bReadForward = 0;
    pMsg->PopBack(dwJID);
    pMsg->m_bReadForward = 1;
    CCmdSrcNet* pSource = Find(dwJID);
    if (pSource)
    {
        BOOL bPushed = pSource->PushCmd(pMsg);
        if (bPushed == TRUE)
        {
            InterlockedIncrement(&pMsg->m_lRefCount);
            return;
        }
        if (bPushed)
            return;
    }
    pMsg->m_wReadPos = pMsg->m_wWritePos;
}

CCmdSrcNet* CCmdDispatcher::Find(DWORD dwJID)
{
    CmdSrcNetMap::iterator it = m_mapSource.find(dwJID);
    if (it == m_mapSource.end())
        return NULL;
    return it->second;
}
