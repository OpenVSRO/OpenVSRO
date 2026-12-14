#include "EDA_SpawnGObj.h"
#include "BSNet/Msg.h"

// The event daemon's object-spawn action (ED_Job.cpp of the original; the game server keeps its own
// copy). The client build has no asserts in these paths.

namespace
{

// Inlined in Write: the region, then x, y, z.
void WritePos(const ED_POS* pPos, CMsg* pMsg)
{
    pMsg->WriteBytes(&pPos->wRegion, 2);
    pMsg->WriteBytes(&pPos->x, 4);
    pMsg->WriteBytes(&pPos->y, 4);
    pMsg->WriteBytes(&pPos->z, 4);
}

// Inlined in Read.
void ReadPos(ED_POS* pPos, CMsg* pMsg)
{
    *pMsg >> pPos->wRegion;
    *pMsg >> pPos->x;
    *pMsg >> pPos->y;
    *pMsg >> pPos->z;
}

}  // namespace

// 0x4EE840 (slot 0)
BOOL EDA_SpawnGObj::Write(CMsg* pMsg)
{
    WritePos(&m_Pos, pMsg);
    pMsg->WriteBytes(&m_byKind, 1);
    pMsg->WriteBytes(&m_by19, 1);
    switch (m_byKind)
    {
    case 0:
        break;
    case 1:
        pMsg->WriteBytes(&m_dw270, 4);
        pMsg->WriteBytes(&m_by274, 1);
        pMsg->WriteBytes(&m_w276, 2);
        pMsg->WriteBytes(&m_by278, 1);
        return TRUE;
    default:
        return FALSE;
    }

    pMsg->WriteBytes(&m_dwMode, 4);
    switch (m_dwMode)
    {
    case 0:
        pMsg->WriteBytes(&m_byCount, 1);
        pMsg->WriteBytes(&m_by25, 1);
        pMsg->WriteBytes(&m_by20, 1);
        break;
    case 1:
        pMsg->WriteBytes(&m_byCount, 1);
        for (int i = 0; i < m_byCount; ++i)
            pMsg->WriteBytes(&m_adwRefObj[i], 4);
        break;
    default:
        return FALSE;
    }

    pMsg->WriteBytes(&m_byPosMode, 1);
    if (!m_byPosMode)
        WritePos(&m_Pos2, pMsg);
    pMsg->WriteBytes(&m_by26C, 1);
    pMsg->WriteBytes(&m_w26E, 2);
    return TRUE;
}

// 0x4EED80 (slot 1)
BOOL EDA_SpawnGObj::Read(CMsg* pMsg)
{
    ReadPos(&m_Pos, pMsg);
    *pMsg >> m_byKind;
    *pMsg >> m_by19;
    switch (m_byKind)
    {
    case 0:
        break;
    case 1:
        *pMsg >> m_dw270;
        *pMsg >> m_by274;
        *pMsg >> m_w276;
        *pMsg >> m_by278;
        return TRUE;
    default:
        return FALSE;
    }

    *pMsg >> m_dwMode;
    switch (m_dwMode)
    {
    case 0:
        *pMsg >> m_byCount;
        *pMsg >> m_by25;
        *pMsg >> m_by20;
        break;
    case 1:
        *pMsg >> m_byCount;
        // More than the 140 entries of the array is refused, as by the game server (the original
        // reads them all).
        if (m_byCount > MAX_REF_OBJ)
            return FALSE;
        for (int i = 0; i < m_byCount; ++i)
            *pMsg >> m_adwRefObj[i];
        break;
    default:
        return FALSE;
    }

    *pMsg >> m_byPosMode;
    if (!m_byPosMode)
        ReadPos(&m_Pos2, pMsg);
    *pMsg >> m_by26C;
    *pMsg >> m_w26E;
    return TRUE;
}
