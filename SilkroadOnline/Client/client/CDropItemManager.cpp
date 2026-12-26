#include "CDropItemManager.h"
#include "CCOSDataMgr.h"        // CCOSDataMgr, SCOSInfo (real COS record and its named fields)
#include "CGInterface.h"        // g_pCGInterface
#include "CIFCOSManager.h"      // the command bar of a pet
#include "CIFCOSCommand.h"
#include "CICPlayer.h"          // g_pLocalPlayer (the local character)
#include "CCharacterDependentData.h"  // g_charDependentData (the local party)
#include "MsgStreamBuffer.h"    // CMsgStreamBuffer (real, ported) for the 0x70C5 pickup packet
#include "CGame.h"              // SendNetMessage (0x8418D0) / BeginNetRequest (0x841780)
#include <string.h>             // memcpy (real CRT)
#include "CObj.h"               // CObj::IsKindOf
#include "BSLib/BSDebug.h"      // BSAssertDialog (0x49E490)
#include <intrin.h>             // __debugbreak
#include "SGWndRuntimeClass.h"
#include "TypeID.h"             // STypeID::IsGold (0x871DE0)
#include "CIGIDObject.h"        // CIGIDObject::GetGidObject (0x9C3220)
#include "CIItem.h"             // g_CIItemRuntimeClass, CIItem::m_dwPickerGID
#include "CICCos.h"                             // g_CICCosRuntimeClass
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)

// ---- globals (addresses in comments; real pooled std::map, real pool) ----------------------------
CMemPool<0x5331303030310000ui64, stDropItemData, 100, 1> g_poolDropItemData;   // 0xEEDCC0
CDropItemManager g_DropItemManager;                                            // 0xEEDD14

// ---- foreign helpers (index names are sub_*; owner free/unported, typed externs for readability) --
// Party manager (0xEEEBD8) membership test. The original inlines a scan of the party member list
// (member id at +0x44) when the party is active and in mode 1; modeled here as one typed membership
// query because the party manager class is not yet ported.

// BSAssert dialog (ported) used where the original asserts dwGIDItem != 0.

// ---- ctor / dtor ---------------------------------------------------------------------------------
CDropItemManager::CDropItemManager()
{
    // vftable installed by the compiler; m_mapDropItems default-constructs (empty).
}

CDropItemManager::~CDropItemManager()
{
    ClearAll();   // pool-free every record before the map tears its nodes down
}

// ---- ClearAll (0x8AF2E0) -------------------------------------------------------------------------
void CDropItemManager::ClearAll()
{
    for (DropItemMap::iterator it = m_mapDropItems.begin(); it != m_mapDropItems.end(); ++it)
        g_poolDropItemData.FreeRaw(it->second);   // POD record: raw free (CheckFree + push free list)
    m_mapDropItems.clear();
}

// ---- AddItem (0x8AF420) --------------------------------------------------------------------------
void CDropItemManager::AddItem(DWORD dwGID, int nTimerMs, const SDropSpawnPos* pPos,
                               WORD wTypeId, DWORD dwOwnerId)
{
    // quirk: signed test - a non-positive server timer is ignored.
    if (nTimerMs <= 0)
        return;

    // The one skipped item category (equipment avatar sub-type the drop list does not track).
    if (!(wTypeId & 2) && (wTypeId & 0x1C) == 0xC && (wTypeId & 0x60) == 0x60 && (wTypeId & 0x780) == 0x400)
        return;

    // Ownership: id 0 means "nobody owns it"; otherwise an active party checks membership, and a solo
    // player checks against its own UID.
    bool bOwned;
    if (dwOwnerId == 0)
        bOwned = false;
    else if (g_charDependentData.HasPartyMember(dwOwnerId))   // active party, mode 1: owner is a party member
        bOwned = true;
    else
        bOwned = (dwOwnerId == g_pLocalPlayer->GetAccountId());

    DropItemMap::iterator it = m_mapDropItems.find(dwGID);
    stDropItemData* pRec;
    if (it == m_mapDropItems.end())
    {
        pRec = g_poolDropItemData.AllocRaw();   // POD, uninitialised
        m_mapDropItems.insert(DropItemMap::value_type(dwGID, pRec));
        pRec->dwFlags = 0;
        if (STypeID(wTypeId).IsGold())
            pRec->dwFlags |= 0x8;
        else if (STypeID(wTypeId).IsItem() && STypeID(wTypeId).GetTID2() == 1)   // 0x4E8DD0 equipment
            pRec->dwFlags |= 0x10;
    }
    else
    {
        pRec = it->second;   // existing record: refresh lifetime/position, OR the owned bit below
    }

    pRec->dwLifeTimeMs = (DWORD)nTimerMs + 60000;   // +60 s grace
    pRec->wRegionID = pPos->wRegionID;
    pRec->fPosX = pPos->fPosX;
    pRec->fPosY = pPos->fPosY;
    pRec->fPosZ = pPos->fPosZ;
    if (bOwned)
        pRec->dwFlags |= 0x1;
    // quirk: dwPickupLockMs (+0x18) is left as-is (stale pool bytes) until a lock timer arms it.
}

// ---- ClearItemFlags (0x8AF620) -------------------------------------------------------------------
void CDropItemManager::ClearItemFlags(DWORD dwGID, DWORD dwMask)
{
    DropItemMap::iterator it = m_mapDropItems.find(dwGID);
    if (it != m_mapDropItems.end())
        it->second->dwFlags &= ~dwMask;   // quirk: silently does nothing when the GID is absent
}

// ---- UpdateItemTimers (0x8AF680) -----------------------------------------------------------------
void CDropItemManager::UpdateItemTimers(int nDtMs)
{
    for (DropItemMap::iterator it = m_mapDropItems.begin(); it != m_mapDropItems.end(); )
    {
        stDropItemData* pRec = it->second;

        // Pickup lock: age it down; drop the lock flag when it reaches zero.
        if (pRec->dwFlags & 0x4)
        {
            if ((int)pRec->dwPickupLockMs <= nDtMs)
            {
                pRec->dwPickupLockMs = 0;
                pRec->dwFlags &= ~0x4;
            }
            else
            {
                pRec->dwPickupLockMs -= nDtMs;
            }
        }

        // Lifetime: expire (erase + pool-free) when elapsed, else age it down.
        if ((int)pRec->dwLifeTimeMs <= nDtMs)
        {
            DropItemMap::iterator itErase = it++;
            g_poolDropItemData.FreeRaw(pRec);
            m_mapDropItems.erase(itErase);
        }
        else
        {
            pRec->dwLifeTimeMs -= nDtMs;
            ++it;
        }
    }
}

// ---- FindNearestPickupItem (0x8AF7F0) ------------------------------------------------------------
bool CDropItemManager::FindNearestPickupItem(BYTE byPickupMask, WORD wRegion, const float* pPos,
                                             DWORD* pdwOutGid)
{
    double fBest = -1.0;   // quirk: sentinel; the "closer" test is (fBest > dist) || (fBest < 0.0)
    DWORD  dwBestGid = 0;
    bool   bFound = false;

    for (DropItemMap::iterator it = m_mapDropItems.begin(); it != m_mapDropItems.end(); ++it)
    {
        stDropItemData* pRec = it->second;
        const DWORD dwFlags = pRec->dwFlags;

        if (dwFlags & 0x6)            // pet-requested or locked items are not candidates
            continue;
        if (!((byPickupMask & 0x40) || (dwFlags & 0x1)))   // must be ownable/owned unless forced
            continue;
        // kind filter: gold / typeID(3,1) / "ordinary" per the mask.
        if (!(((byPickupMask & 0x1) && (dwFlags & 0x8)) ||
              ((byPickupMask & 0x2) && (dwFlags & 0x10)) ||
              ((byPickupMask & 0x4) && !(dwFlags & 0x18))))
            continue;

        // Reject an item that some character is already picking up.
        CIGIDObject* pObj = CIGIDObject::GetGidObject(it->first);
        if (pObj && pObj->IsKindOf(&g_CIItemRuntimeClass) && static_cast<CIItem*>(pObj)->m_dwPickerGID != 0)
            continue;

        const float itemPos[3] = { pRec->fPosX, pRec->fPosY, pRec->fPosZ };
        double fDist = ComputeRegionDistanceSquared(&wRegion, pPos, &pRec->wRegionID, itemPos, NULL);
        if (fDist >= 250000.0)       // 500-unit pickup radius, squared
            continue;

        if (fBest > fDist || fBest < 0.0)
        {
            fBest = fDist;
            dwBestGid = it->first;
            bFound = true;
        }
    }

    *pdwOutGid = dwBestGid;
    return bFound;
}

// ---- HandlePickupResult (0x8AF960) ---------------------------------------------------------------
void CDropItemManager::HandlePickupResult(DWORD dwCosId, WORD wResult, DWORD dwGID)
{
    // 0x8AF967..0x8AF98A: no COS id, or a COS the local player does not own, ends here.
    if (dwCosId == 0)
        return;
    CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
    SCOSInfo* pCos = pCosMgr ? pCosMgr->FindCos(dwCosId) : 0;
    if (!pCos)
        return;
    pCos->dwField163B4 &= ~1;   // clear the "pickup in flight" bit

    if (wResult == 1 && dwGID == 0)
        return;
    if (dwGID == 0)
    {
        // assert dwGIDItem (DropItemManager.cpp:357); a dismissed dialog goes on to the lookup.
        if (!BSAssertDialog(357, "DropItemManager.cpp", "dwGIDItem"))
            __debugbreak();
    }

    DropItemMap::iterator it = m_mapDropItems.find(dwGID);
    if (it == m_mapDropItems.end())
        return;

    stDropItemData* pRec = it->second;

    // Original bug, fixed here: 0x8AF998 reads only the low byte of the result and 0x8AFA12
    // compares it to 16-bit error codes, so only the results 1..3 were handled. After any other
    // error the item kept flag 0x2 and the pet never asked for it again.
    switch (wResult)
    {
    case 1:         // 0x8AFA75: taken or gone
    case 2:
    case 3:
    case 0x1812:    // 0x8AFA30: owned by another
    case 0x1839:    // 0x8AFA37: cannot be picked
    case 0x18B1:    // speciality goods are not for pets
        g_poolDropItemData.FreeRaw(pRec);
        m_mapDropItems.erase(it);
        break;

    case 0x1813:    // 0x8AFA3E: not this item for now
    case 0x1899:
        pRec->dwFlags = (pRec->dwFlags & ~0x2) | 0x4;
        pRec->dwPickupLockMs = 5000;
        break;

    case 0x18B4:    // 0x8AFA98: no room; the auto pickup of the pet goes off
    case 0x18B5:
    {
        pRec->dwFlags &= ~0x2;
        CIFCOSManager* pManager = static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd());
        CIFCOSCommand* pCommand = pManager ? pManager->FindCOSControlWindow(dwCosId) : NULL;
        if (pCommand)
            pCommand->SetPickupEnabled(1);
        pCos->dwField163B4 |= 0x2;
        pCos->dwField163C8 = 1000;
        break;
    }

    case 0x189C:    // 0x8AFAE6: the pet gave it up
    case 0x4414:
        pRec->dwFlags &= ~0x2;
        pCos->dwField163B4 |= 0x2;
        pCos->dwField163C8 = 3000;
        break;
    }
}

// ---- UpdatePetPickup (0x8AFB50) ------------------------------------------------------------------
bool CDropItemManager::UpdatePetPickup(int nDtMs)
{
    CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
    if (!pCosMgr)
        return false;

    bool bLast = false;
    for (CCOSDataMgr::CosMap::iterator it = pCosMgr->m_mapCos.begin(); it != pCosMgr->m_mapCos.end(); ++it)
    {
        SCOSInfo* pCos = it->second;

        // 0x8AFBCE..0x8AFBF4: an armed timer consumes elapsed milliseconds and returns to -1.
        if ((int)pCos->dwField163D0 >= 0)
        {
            if (pCos->dwField163CC)
            {
                pCos->dwField163D0 -= (DWORD)nDtMs;
                if ((int)pCos->dwField163D0 <= 0)
                {
                    pCos->dwField163CC = 0;
                    pCos->dwField163D0 = (DWORD)-1;
                }
            }
            else
            {
                pCos->dwField163D0 = (DWORD)-1;
            }
        }

        // Pets with the auto-pickup bit set drive the pickup request below.
        if (pCos->byType != 2)
            continue;
        if ((char)pCos->dwField163A8 >= 0)   // auto-pickup = high bit of the +0x163A8 byte
            continue;

        // Pickup lock countdown while a request is in flight (flag 0x2).
        if (pCos->dwField163B4 & 0x2)
        {
            if (pCos->dwField163C8 > (DWORD)nDtMs)
                pCos->dwField163C8 -= (DWORD)nDtMs;
            else
            {
                pCos->dwField163C8 = 0;
                pCos->dwField163B4 &= ~0x2;   // 0x8AFC2D..0x8AFC36: release the expired pickup lock
            }
        }

        bLast = ((g_pLocalPlayer->m_wActiveStates & 0x2) == 0) && ((pCos->dwField163B4 & 0x3) == 0);
        if (!bLast)
            continue;

        // Resolve the position to search around: the COS's world object if present, else the COS's
        // own last-seen region/pos (CICCos::Despawn).
        WORD  wRegion;
        const float* pSearchPos;
        // 0x8AFC69..0x8AFC70 uses SCOSInfo +4: the live COS ID, not its reference-data ID.
        CICharactor* pCosObj = static_cast<CICharactor*>(CIGIDObject::GetGidObject(pCos->dwCosId));
        if (pCosObj)
        {
            if (pCosObj->m_wActiveStates & 0x400)
                continue;   // 0x8AFC7E..0x8AFC8B: a suppressed live COS does not use the fallback
            if (!pCosObj->IsExactKindOf(&g_CICCosRuntimeClass)
                && !BSAssertDialog(250, "D:\\vss-od\\Silkroad\\Client\\client\\DropItemManager.cpp",
                                   "pObj->IsSame( GFX_RUNTIME_CLASS(CICCos) )"))
                __debugbreak();
            wRegion = pCosObj->m_movement.serverPos.place.wRegionID;
            pSearchPos = &pCosObj->m_movement.serverPos.place.x;
        }
        else
        {
            wRegion = pCos->wLastRegionId;
            pSearchPos = pCos->afLastPos;
        }

        DWORD dwGid = 0;
        BYTE byMode = (BYTE)(pCos->dwField163A8 & 0xFF);   // pickup mode bits
        if (!FindNearestPickupItem(byMode, wRegion, pSearchPos, &dwGid))
            continue;

        if (BeginNetRequest(0x70C5, FALSE))
        {
            CMsgStreamBuffer msg((WORD)0x70C5);
            DWORD dwCos = pCos->dwCosId;
            BYTE  by = 8;
            msg.WriteBytes(&dwCos, 4);
            msg.WriteBytes(&by, 1);
            msg.WriteBytes(&dwGid, 4);
            SendNetMessage(&msg);
        }

        // quirk: 0x8AFD20 jumps here also when BeginNetRequest refuses, so the item and the pet are
        // marked as requested even when nothing was sent. The GID is looked up again; a miss is
        // skipped (the original asserts through 0x8AE900 instead).
        DropItemMap::iterator itItem = m_mapDropItems.find(dwGid);
        if (itItem != m_mapDropItems.end())
        {
            itItem->second->dwFlags |= 0x2;
            pCos->dwField163B4 |= 0x1;
        }
    }

    return bLast;
}

// ---- Update (0x8AFEC0) ---------------------------------------------------------------------------
bool CDropItemManager::Update(int nDtMs)
{
    UpdateItemTimers(nDtMs);
    return UpdatePetPickup(nDtMs);
}
