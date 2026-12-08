#include "AgentMsg.h"

#include <string.h>

#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ServerFramework/ServerDataExtern.h"

#include "EngineCommon/EngineMath.h"
#include "NavMesh_New/RegionID.h"
#include <math.h>
#include <stdlib.h>
#include "BSLib/BSDebug.h"
#include "SR_GameServer/AI/GameAI.h"

extern IBSNet* g_pBSNet;

const RegionPos g_aTownPoint[2][3] =
{
    {
        { { 0x62A8 }, 0, {  960.0f, 20.0f,  420.0f } },
        { { 0x62A8 }, 0, {  958.0f, 60.0f, 1087.0f } },
        { { 0x61A8 }, 0, {  951.0f, 20.0f,  170.0f } },
    },
    {
        { { 0x6B4F }, 0, { 1205.0f, 80.0f,  396.0f } },
        { { 0x694D }, 0, { 1466.0f, 79.0f, 1488.0f } },
        { { 0x694D }, 0, { 1466.0f, 79.0f, 1488.0f } },
    },
};

BOOL TownPoint_IsNear(BYTE byRace, const Vector3* pPos, WORD wRegionID)
{
    for (int i = 0; i < 3; ++i)
    {
        const RegionPos& point = g_aTownPoint[byRace][i];
        if (point.region.wID != wRegionID)
            continue;
        Vector3 vDiff;
        vDiff.x = point.pos.x - pPos->x;
        vDiff.y = point.pos.y - pPos->y;
        vDiff.z = point.pos.z - pPos->z;
        if (vDiff.Length() <= 10.0f)
            return TRUE;
    }
    return FALSE;
}

void CAgentMsg::AddTargetClient(const AGENT_CLIENT_CONTEXT* pContext)
{
    if (!pContext)
    {
        LogPrintf(0x2000000, "CAgentMsg::AddtargetClient ClientContext is NULL");
        return;
    }
    if (pContext->dwAgentSession >= MAX_AGENT_SESSION)
        BSAssertFail();
    DWORD dwSession = pContext->dwAgentSession;
    if (dwSession >= MAX_AGENT_SESSION)
        return;
    std::vector<DWORD>& vec = m_avecClient[dwSession];
    if (vec.empty())
    {
        if (!dwSession)
            BSAssertFail();
        if (m_adwUsedSession[m_nUsedSessions])
            BSAssertFail();
        m_adwUsedSession[m_nUsedSessions++] = dwSession;
    }
    vec.push_back(pContext->dwClientID);
}

void CAgentMsg::Send(CMsg* pMsg)
{
    if (!m_nUsedSessions)
        return;
    WORD wOpcode = pMsg->GetOpcode();
    WORD wPayload = (WORD)(pMsg->m_wWritePos - pMsg->m_wReadPos);
    const BYTE* pPayload = pMsg->m_pData + pMsg->m_wReadPos;
    int i = 0;
    do
    {
        DWORD dwSession = m_adwUsedSession[i];
        if (!dwSession)
            BSAssertFail();
        std::vector<DWORD>& vec = m_avecClient[dwSession];
        m_adwUsedSession[i] = 0;
        if (vec.empty())
        {
            BSAssertFail();
        }
        else
        {
            int nCount = (int)vec.size();
            WORD wCount = (WORD)nCount;
            const DWORD* pClient = &vec[0];
            if (pMsg->GetPayloadSize() + 4 * nCount < MAX_MULTI_SIZE)
            {
                CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
                pOut->SetOpcode(MSG_MULTI_CLIENT);
                pOut->WriteBytes(pPayload, wPayload);
                pOut->WriteBytes(pClient, (WORD)(4 * nCount));
                pOut->WriteBytes(&wCount, 2);
                pOut->WriteBytes(&wOpcode, 2);
                g_pBSNet->SendMsg(dwSession, pOut);
                pOut->SkipRemaining();
                g_pBSNet->ReleaseMsg(pOut);
            }
            else
            {
                // The counter is the WORD of the original (compared signed).
                short nLeft = (short)nCount;
                for (;;)
                {
                    WORD wChunk;
                    if (nLeft > MAX_LIST_CHUNK)
                    {
                        wChunk = MAX_LIST_CHUNK;
                    }
                    else
                    {
                        wChunk = (WORD)nLeft;
                        if (nLeft <= 0)
                            BSAssertFail();
                    }
                    CMsg* pList = g_pBSNet->AllocMsg(FALSE);
                    pList->SetOpcode(MSG_CLIENT_LIST_ADD);
                    pList->WriteBytes(&wOpcode, 2);
                    pList->WriteBytes(&wChunk, 2);
                    pList->WriteBytes(pClient, (WORD)(4 * wChunk));
                    g_pBSNet->SendMsg(dwSession, pList);
                    g_pBSNet->ReleaseMsg(pList);
                    nLeft = (short)(nLeft - wChunk);
                    if (nLeft <= 0)
                        break;
                    // BUG(GS-004): the list pointer advances by 2 bytes per client instead of
                    // 4; the second and later chunks repeat clients of the first and skip the
                    // rest.
                    pClient = (const DWORD*)((const BYTE*)pClient + 2 * (short)wChunk);
                }
                CMsg* pOut = g_pBSNet->AllocMsg(FALSE);
                pOut->SetOpcode(MSG_CLIENT_LIST);
                pOut->WriteBytes(pPayload, wPayload);
                g_pBSNet->SendMsg(dwSession, pOut);
                pOut->SkipRemaining();
                g_pBSNet->ReleaseMsg(pOut);
            }
            vec.resize(0);
        }
        ++i;
    }
    while (i < m_nUsedSessions);
    m_nUsedSessions = 0;
}
