#include "MsgBlockTerrain.h"

#include <algorithm>
#include <new>

#include "BSLib/BSDebug.h"
#include "BSNet/IBSNet.h"
#include "BSNet/Msg/Msg.h"
#include "ClientNet/MassiveMsg.h"         // g_pBSNet
#include "SR_GameServer/AgentMsg.h"
#include "SR_GameServer/Shop/FleaMarket.h"              // CGObjPC::GetClientContext
#include "EngineCommon/EngineMath.h"                // Vector3::Normalize
#include "SR_GameServer/Object/GObjRelationMgr.h"
#include "SR_GameServer/Object/GObj.h"
#include "SR_GameServer/Object/GObjChar.h"                // m_pCmdSource
#include "SR_GameServer/Object/GObjPC.h"
#include "SR_GameServer/Object/GObjPCProvidedB.h"         // g_PCDataBuffer
#include "MapFind.h"
#include "SR_GameServer/Item/InstanceItem.h"
#include "Region.h"
#include "RgnTerrain.h"

namespace
{

// sub_537800: the direction lists of g_avecTerrainBlockDirs, once.
const int s_anTerrainDirs[] =
{
    0, 1, 2, 3, 5,
    0, 1, 2,
    0, 1, 2, 4, 7,
    0, 3, 5,
    2, 4, 7,
    0, 3, 5, 6, 7,
    5, 6, 7,
    2, 4, 5, 6, 7,
    0, 1, 2, 3, 4, 5, 6, 7,
};

const int s_anTerrainDirCount[9] = { 5, 3, 5, 3, 3, 5, 3, 5, 8 };

void InitTerrainBlockDirs()
{
    if (!g_avecTerrainBlockDirs[0].empty())
        return;
    const int* pDir = s_anTerrainDirs;
    for (int nList = 0; nList < 9; ++nList)
    {
        for (int i = 0; i < s_anTerrainDirCount[nList]; ++i)
            g_avecTerrainBlockDirs[nList].push_back(*pDir++);
    }
}

}  // namespace

int CMsgBlock::GetExtraLinkCount()
{
    return (int)m_vecLinked.size() - 8;
}

// ---------------------------------------------------------------------------------------------
// CMsgBlockTerrain

void TERRAIN_QUAD::SetCorners(const Vector3* pCorners)
{
    for (int i = 0; i < 4; ++i)
        avCorner[i] = pCorners[i];
    Plane::FromPoints(&plane, &avCorner[0], &avCorner[1], &avCorner[2]);
}

CMsgBlockTerrain::CMsgBlockTerrain()
{
    m_Quad.plane.d = 0.0f;
    m_Quad.plane.c = 0.0f;
    m_Quad.plane.b = 0.0f;
    m_Quad.plane.a = 0.0f;
    InitTerrainBlockDirs();
}

BOOL CMsgBlockTerrain::Initialize(CRegion* pRegion, DWORD dwID, WORD wLayerCount)
{
    BOOL bResult = CMsgBlock::Initialize(pRegion, dwID, wLayerCount);
    if (!bResult)
        return bResult;
    float fX = (float)((double)HIWORD(dwID) * 320.0);
    float fZ = (float)((double)LOWORD(dwID) * 320.0);
    float fX0 = (float)(fX + 0.0);
    float fY = (float)(0.0 + 0.0);
    float fZ0 = (float)(fZ + 0.0);
    float fZ1 = (float)(fZ + 320.0);
    float fX1 = (float)(fX + 320.0);
    Vector3 avCorner[4] =
    {
        { fX0, fY, fZ0 },
        { fX0, fY, fZ1 },
        { fX1, fY, fZ1 },
        { fX1, fY, fZ0 },
    };
    m_Quad.SetCorners(avCorner);
    return TRUE;
}

BOOL CMsgBlockTerrain::Contains(GOBJ_PLACE place)
{
    return (int)(place.x / 320.0) == HIWORD(m_dwID) && (int)(place.z / 320.0) == LOWORD(m_dwID);
}

WORD CMsgBlockTerrain::SendToLayer(WORD wLayerID, CMsg* pMsg)
{
    return CMsgBlock::SendToLayer(wLayerID, pMsg);
}

BOOL CMsgBlockTerrain::LinkObjectBlock(CMsgBlock* pBlock)
{
    for (UINT i = 0; i < m_vecLinked.size(); ++i)
    {
        CMsgBlock* pLinked = m_vecLinked[i];
        pLinked->Link(pBlock);
        pBlock->Link(pLinked);
        CRegion* pRegion = pLinked->m_pRegion;
        if (pRegion->m_nType == -1)
            BSAssertFail();
        if ((DWORD)pRegion->m_nType < 2 || pLinked->GetExtraLinkCount() <= 0)
            continue;
        for (UINT k = 8; ; )
        {
            CMsgBlock* pExtra;
            if (pLinked->m_vecLinked.size() <= 8 || k >= pLinked->m_vecLinked.size())
            {
                BSAssertFail();
                pExtra = NULL;
                BSAssertFail();
            }
            else
            {
                pExtra = pLinked->m_vecLinked[k];
                if (!pExtra)
                    BSAssertFail();
            }
            // A NULL entry is used after the asserts like in the original.
            if (pExtra != pBlock)
            {
                pExtra->Link(pBlock);
                pBlock->Link(pExtra);
            }
            ++k;
            if ((int)(k - 8) >= pLinked->GetExtraLinkCount())
                break;
        }
    }
    pBlock->Link(this);
    Link(pBlock);
    return TRUE;
}
