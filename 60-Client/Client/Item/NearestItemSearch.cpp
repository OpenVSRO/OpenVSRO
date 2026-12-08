#include "NavMesh_New/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other CIGIDObject users)
#include "NearestItemSearch.h"
#include <math.h>                           // sqrt
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/CIItem.h"                         // g_CIItemRuntimeClass, m_dwPickerGID
#include "Client/Object/Character/CICPlayer.h"                      // g_pLocalPlayer

namespace
{
    const float PICKUP_SEARCH_RANGE = 50.0f;
}

// 0x9E18F0
DWORD FindNearestItemId()
{
    const D3DXVECTOR3 vPlayer = g_pLocalPlayer->m_vWorldPos;
    float fNearest = PICKUP_SEARCH_RANGE;
    DWORD dwNearestId = 0;
    typedef CClassLink<CIGIDObject> GidLink;
    for ( GidLink* pLink = GidLink::IterFirst(); pLink; pLink = GidLink::IterNext() )
    {
        CIGIDObject* pObject = CONTAINING_RECORD(pLink, CIGIDObject, m_gidLink);
        if ( !pObject || !pObject->IsKindOf(&g_CIItemRuntimeClass) )
            continue;
        CIItem* pItem = static_cast<CIItem*>(pObject);
        if ( pItem->m_dwPickerGID )
            continue;
        const D3DXVECTOR3 vDelta = pItem->m_vWorldPos - vPlayer;
        const float fDistance = (float)sqrt(vDelta.y * vDelta.y + vDelta.x * vDelta.x + vDelta.z * vDelta.z);
        if ( fNearest > fDistance && pItem->m_dwGID )
        {
            fNearest = fDistance;
            dwNearestId = pItem->m_dwGID;
        }
    }
    return dwNearestId;
}
