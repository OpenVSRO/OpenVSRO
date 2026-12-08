#include "GameWorldCommon.h"

#include "BSNet/Msg/Msg.h"

// ---------------------------------------------------------------------------------------------
// sGameWorldCreateParam

sGameWorldCreateParam::sGameWorldCreateParam()
{
    m_dw0 = 0;
    m_b4 = 1;
    m_dw8 = 0;
    m_b12 = 0;
    m_b13 = 0;
    m_dwDuration = 0;
    m_dwEmptyRemainTime = 0;
    m_b24 = 0;
    m_vecParam.clear();
}

void sGameWorldCreateParam::CopyTo(sGameWorldCreateParam& dst) const
{
    dst.m_dw0 = m_dw0;
    dst.m_b4 = m_b4;
    dst.m_dw8 = m_dw8;
    dst.m_b12 = m_b12;
    dst.m_b13 = m_b13;
    dst.m_dwDuration = m_dwDuration;
    dst.m_dwEmptyRemainTime = m_dwEmptyRemainTime;
    dst.m_b24 = m_b24;
    // BUG(SM-102): nothing is copied for an empty vector, dst keeps its old values.
    size_t nCount = m_vecParam.size();
    if (nCount)
    {
        dst.m_vecParam.resize(nCount);
        for (size_t i = 0; i < nCount; ++i)
            dst.m_vecParam.at(i) = m_vecParam.at(i);
    }
}

void sGameWorldCreateParam::ReadFromMsg(CMsg* pMsg)
{
    *pMsg >> m_dw0 >> m_b4 >> m_dw8 >> m_b12 >> m_b13 >> m_dwDuration >> m_dwEmptyRemainTime;
    WORD wCount;
    *pMsg >> wCount;
    if (wCount)
    {
        m_vecParam.resize(wCount);
        for (DWORD i = 0; i < wCount; ++i)
            *pMsg >> m_vecParam.at(i);
    }
}

void sGameWorldCreateParam::WriteToMsg(CMsg* pMsg) const
{
    pMsg->WriteBytes(&m_dw0, 4);
    pMsg->WriteBytes(&m_b4, 1);
    pMsg->WriteBytes(&m_dw8, 4);
    pMsg->WriteBytes(&m_b12, 1);
    pMsg->WriteBytes(&m_b13, 1);
    pMsg->WriteBytes(&m_dwDuration, 4);
    pMsg->WriteBytes(&m_dwEmptyRemainTime, 4);
    WORD wCount = (WORD)m_vecParam.size();
    pMsg->WriteBytes(&wCount, 2);
    for (DWORD i = 0; i < wCount; ++i)
        pMsg->WriteBytes(&m_vecParam.at(i), 4);
}

// ---------------------------------------------------------------------------------------------
// GameWorldContext

GameWorldContext::GameWorldContext()
{
    m_wWorldID = 1;
    m_wLayerID = 1;
    m_fZ = 0.0f;
    m_fY = 0.0f;
    m_fX = 0.0f;
    m_dw08 = 0;
    m_dw0C = 0;
    m_wRegionID = 0;
    m_dwCreateTime = 0;
}

void GameWorldContext::Write(CMsg* pMsg) const
{
    pMsg->WriteBytes(&m_wWorldID, 4);
    pMsg->WriteBytes(&m_wRegionID, 2);
    pMsg->WriteBytes(&m_fX, 4);
    pMsg->WriteBytes(&m_fY, 4);
    pMsg->WriteBytes(&m_fZ, 4);
}

void GameWorldContext::Read(CMsg* pMsg)
{
    DWORD dwWorldLayer;
    pMsg->Read(dwWorldLayer);
    m_wWorldID = LOWORD(dwWorldLayer);
    m_wLayerID = HIWORD(dwWorldLayer);
    pMsg->Read(m_wRegionID);
    pMsg->Read(m_fX);
    pMsg->Read(m_fY);
    pMsg->Read(m_fZ);
}
