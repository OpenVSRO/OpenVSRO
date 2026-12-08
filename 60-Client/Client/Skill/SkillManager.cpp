#include "SkillManager.h"
#include "Client/Object/CIDamageText.h"                        // SpawnHitNumberEffect (0xA47BF0)
#include <stdio.h>                              // swprintf_s
#include <intrin.h>                             // __debugbreak
#include "BSLib/BSDebug.h"                      // BSAssertDialog (0x49E490)
#include "Client/Net/MsgStreamBuffer.h"
#include "Client/Object/Character/CICharactor.h"
#include "Client/Object/Character/CICPlayer.h"                          // g_pLocalPlayer (0x00EEF5EC)
#include "Client/Object/Deco/CIDecoSkill.h"
#include "Client/Object/CIDPHawk.h"
#include "Client/Object/Deco/CIDecoMoveObj.h"
#include "Client/Character/SHealthUpdate.h"                      // g_poolHealthUpdate (0x0110A8D8)
#include "SSkillResult.h"


// 0x0110A8C8
SkillInstanceMap g_mapSkillInstances;

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\SkillManager.cpp";

    // HandleSkillActionPacket: the type byte.
    enum
    {
        ACTION_PACKET = 1,   // the action packet of the skill follows (ApplyActionPacketState)
        ACTION_CANCEL = 2,   // the cast is cancelled
    };
    // FinishSkillActionById results.
    const DWORD FINISH_FOUND        = 1;
    const DWORD FINISH_LOCAL_PLAYER = 3;

    typedef CClassLink<CIDecoMoveObj> MoveObjLink;

    // The projectile of a CIDecoMoveObj list link (CIDecoMoveObj::m_link at +0x134).
    CIDecoMoveObj* MoveObjFromLink(MoveObjLink* pLink)
    {
        return reinterpret_cast<CIDecoMoveObj*>(reinterpret_cast<BYTE*>(pLink) - FIELD_OFFSET(CIDecoMoveObj, m_link));
    }

    // Every hit of vecHits on dwVictimGID that holds no health update yet takes a reference on pUpdate.
    void AttachUpdateToHits(LVector<SSkillResult>::Type& vecHits, DWORD dwVictimGID, SHealthUpdate* pUpdate)
    {
        for (LVector<SSkillResult>::Type::iterator it = vecHits.begin(); it != vecHits.end(); ++it)
        {
            if (it->dwTargetGID == dwVictimGID && !it->pRef)
            {
                it->pRef = pUpdate;
                ++pUpdate->nPendingHits;
            }
        }
    }
}

// 0xA55D30
void TriggerFatalError()
{
    *static_cast<volatile int*>(NULL) = 0;
}

// 0xA56460
BOOL IsSkillInstance(DWORD dwInstanceId, CIDecoSkill* pDeco)
{
    SkillInstanceMap::iterator it = g_mapSkillInstances.find(dwInstanceId);
    if (it == g_mapSkillInstances.end())
        return FALSE;

    // The casters of the new and of the registered decoration, for whoever looks at the crash.
    // BUG(CL-1973): the character names are used as the format strings.
    wchar_t szNewCaster[256];
    wchar_t szOldCaster[256];
    if (pDeco && pDeco->m_pCaster)
        swprintf_s(szNewCaster, 256, pDeco->m_pCaster->m_strName.c_str());
    if (CICharactor* pOldCaster = it->second->m_pCaster)
        swprintf_s(szOldCaster, 256, pOldCaster->m_strName.c_str());
    TriggerFatalError();
    return TRUE;
}

// 0xA565B0
CIDecoSkill* FindSkillActionById(DWORD dwInstanceId)
{
    SkillInstanceMap::iterator it = g_mapSkillInstances.find(dwInstanceId);
    if (it == g_mapSkillInstances.end())
        return NULL;
    return it->second;
}

// 0xA56600
DWORD GetSkillActionSkillId(DWORD dwInstanceId)
{
    CIDecoSkill* pDeco = FindSkillActionById(dwInstanceId);
    if (!pDeco)
        return 0;
    return (DWORD)pDeco->m_nSkillId;
}

// 0xA56620
DWORD FinishSkillActionById(DWORD dwInstanceId, DWORD* pdwSkillId)
{
    CIDecoSkill* pDeco = FindSkillActionById(dwInstanceId);
    if (!pDeco)
    {
        *pdwSkillId = 0;
        return 0;
    }
    const DWORD dwResult = pDeco->m_pCaster == g_pLocalPlayer ? FINISH_LOCAL_PLAYER : FINISH_FOUND;
    *pdwSkillId = (DWORD)pDeco->m_nSkillId;
    if (pDeco->m_nState == CIDecoSkill::STATE_SERVER)
        pDeco->AutoCancelSkillAction();
    else
        pDeco->FinishSkillAction();
    return dwResult;
}

// 0xA56680
int HandleSkillActionPacket(CMsgStreamBuffer* pMsg)
{
    BYTE byType;
    *pMsg >> byType;
    if (byType != ACTION_PACKET)
    {
        WORD wUnused;
        *pMsg >> wUnused;
    }
    DWORD dwInstanceId;
    *pMsg >> dwInstanceId;

    CIDecoSkill* pDeco = FindSkillActionById(dwInstanceId);
    if (!pDeco)
    {
        pMsg->m_nRead = pMsg->m_nWritten;   // the rest of the message is skipped
        return 0;
    }
    if (byType == ACTION_PACKET)
    {
        pDeco->ApplyActionPacketState(pMsg, 0, 0);
        pDeco->ExecuteFinalEffectGroup();
    }
    else if (byType == ACTION_CANCEL)
    {
        pDeco->AutoCancelSkillAction();
    }
    return 1;
}

// 0xA56720
void HandleSkillActionPacket2(CMsgStreamBuffer* pMsg)
{
    DWORD dwInstanceId;
    DWORD dwTargetGID;
    WORD  wDamage;
    *pMsg >> dwInstanceId;
    *pMsg >> dwTargetGID;
    *pMsg >> wDamage;
    if (CIDecoSkill* pDeco = FindSkillActionById(dwInstanceId))
    {
        // The entity the decoration launched is its hawk.
        if (CIEntity* pHawk = pDeco->FindOwnedEntity())
            static_cast<CIDPHawk*>(pHawk)->SetAttackTarget(dwTargetGID, wDamage);
    }
}

// 0xA569B0
void RegisterSkillInstance(DWORD dwInstanceId, CIDecoSkill* pDeco)
{
    if (IsSkillInstance(dwInstanceId, pDeco) && !BSAssertDialog(192, s_szSourceFile, "IsSkillInstance(dwInst,pObj) == FALSE"))
        __debugbreak();
    g_mapSkillInstances[dwInstanceId] = pDeco;
}

// 0xA56570
void UnregisterSkillInstance(DWORD dwInstanceId)
{
    g_mapSkillInstances.erase(dwInstanceId);
}

// 0xA56230
void AttachHandleToActorActions(CICharactor* pCharactor, int nHealth, int nDelta)
{
    if (nDelta)
    {
        SSkillResult hit;
        hit.dwTargetGID = 0;
        hit.byKilled    = 0;
        hit.byType      = 0;
        hit.byFlags     = 1;
        hit.nDamage     = nDelta;
        hit.pRef        = NULL;
        SpawnHitNumberEffect(pCharactor, &hit, 1, 0);
    }

    SHealthUpdate* pUpdate = g_poolHealthUpdate.AllocRaw();
    pUpdate->dwHealth     = (DWORD)nHealth;
    pUpdate->nPendingHits = 0;
    pUpdate->dwOwnerGID   = pCharactor->m_dwGID;
    const DWORD dwVictimGID = pCharactor->m_dwGID;

    // The result groups of the running skill decorations.
    for (SkillInstanceMap::iterator it = g_mapSkillInstances.begin(); it != g_mapSkillInstances.end(); ++it)
    {
        LVector<LVector<SSkillResult>::Type>::Type& vecGroups = it->second->m_vecResultGroups;
        for (LVector<LVector<SSkillResult>::Type>::Type::iterator itGroup = vecGroups.begin();
             itGroup != vecGroups.end(); ++itGroup)
            AttachUpdateToHits(*itGroup, dwVictimGID, pUpdate);
    }
    // The hits the flying projectiles still carry.
    for (MoveObjLink* pLink = MoveObjLink::IterFirst(); pLink; pLink = MoveObjLink::IterNext())
        AttachUpdateToHits(MoveObjFromLink(pLink)->m_vecHits, dwVictimGID, pUpdate);

    pCharactor->QueueHealthUpdate(pUpdate);
}
