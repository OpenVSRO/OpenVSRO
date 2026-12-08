#include "NavMesh_New/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other CIGIDObject users)
#include "PickObjectAtScreenPosition.h"
#include <d3dx9math.h>                          // D3DXVECTOR3
#include "Client/Object/CIGIDObject.h"
#include "Client/Object/Character/CICharactor.h"                        // g_CICharactorRuntimeClass, the active states, the rider
#include "Client/Object/Character/CICMonster.h"                         // g_CICMonsterRuntimeClass
#include "Client/Object/Character/CICCos.h"                             // g_CICCosRuntimeClass
#include "Client/Object/Character/CICPlayer.h"                          // g_pLocalPlayer
#include "Client/Graphics/Device/CD3DApplication.h"                    // g_fBackBufferWidth / g_fBackBufferHeight
#include "Client/Object/CCObjAnimation.h"                     // ScreenToWorldRay (0xA5ADE0)

namespace
{
    const int   RAY_GRID_SIDE   = 3;
    const int   RAY_COUNT       = RAY_GRID_SIDE * RAY_GRID_SIDE;
    const int   RAY_CENTRE      = 4;
    const float RAY_GRID_STEP   = 0.016f;       // of the back buffer size
    const float NO_HIT_DISTANCE = 1e38f;
    const WORD  STATE_0_ACTIVE  = 0x0001;       // CICharactor::m_wActiveStates bit of state 0

    // A character, monster or COS that may be picked only while its state 0 is active (see the header).
    bool NeedsActiveState(CIGIDObject* pObject, int nFlags)
    {
        if ( nFlags )
            return pObject->IsKindOf(&g_CICMonsterRuntimeClass) || pObject->IsKindOf(&g_CICCosRuntimeClass);
        return pObject->IsKindOf(&g_CICharactorRuntimeClass) != 0;
    }
}

// 0x78EE20
CIGIDObject* PickObjectAtScreenPosition(int x, int y, int nFlags)
{
    // The 3 x 3 ray grid, row by row (the original first casts the centre ray into slot 0, which the
    // grid then overwrites).
    D3DXVECTOR3 avOrigin[RAY_COUNT];
    D3DXVECTOR3 avFar[RAY_COUNT];
    const float fStepX = g_fBackBufferWidth * RAY_GRID_STEP;
    const float fStepY = RAY_GRID_STEP * g_fBackBufferHeight;
    int nRay = 0;
    for ( int nRow = 0; nRow < RAY_GRID_SIDE; ++nRow )
    {
        for ( int nColumn = 0; nColumn < RAY_GRID_SIDE; ++nColumn, ++nRay )
        {
            ScreenToWorldRay((int)((double)(nColumn - 1) * fStepX + (float)x),
                             (int)((double)(nRow - 1) * fStepY + (float)y),
                             avOrigin[nRay], avFar[nRay]);
        }
    }

    float fBestDistance = NO_HIT_DISTANCE;
    int nBestRay = -1;
    CIGIDObject* pBest = NULL;
    typedef CClassLink<CIGIDObject> GidLink;
    for ( GidLink* pLink = GidLink::IterFirst(); pLink; pLink = GidLink::IterNext() )
    {
        CIGIDObject* pObject = CONTAINING_RECORD(pLink, CIGIDObject, m_gidLink);
        if ( pObject->IsInactive() )
            continue;
        if ( !nFlags )
        {
            if ( pObject == g_pLocalPlayer
                 || (g_pLocalPlayer && g_pLocalPlayer->GetRideObject() == pObject) )
                continue;
        }
        if ( NeedsActiveState(pObject, nFlags)
             && !(static_cast<CICharactor*>(pObject)->m_wActiveStates & STATE_0_ACTIVE) )
            continue;

        for ( int nTest = 0; nTest < RAY_COUNT; ++nTest )
        {
            const float fDistance = pObject->IntersectRay(&avOrigin[nTest], &avFar[nTest]);
            if ( fDistance >= 0.0f
                 && (fBestDistance > fDistance || (nBestRay != RAY_CENTRE && nTest == RAY_CENTRE)) )
            {
                fBestDistance = fDistance;
                nBestRay = nTest;
                pBest = pObject;
            }
        }
    }

    if ( !pBest || !pBest->IsKindOf(&g_CICharactorRuntimeClass) )
        return pBest;
    CICharactor* pRider = static_cast<CICharactor*>(pBest)->GetRiderObject();
    return pRider ? pRider : pBest;
}
