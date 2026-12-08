#include "Landscape/MapEngine/SWorld.h"          // g_World: m_resourceCache (first: winsock2.h)
#include "ModelResourceCache.h"
#include "Client/Object/ICompoundObj.h"
#include "Client/Object/CCompoundObj.h"
#include "Client/Object/CGlobalObj.h"                   // g_GlobalObj: the resource manager (accessor 0xBBDA50)
#include "Client/Resource/ResourceMgr.h"                  // CResourceMgr (DestroyCompoundObject)

// 0x9EF2F0
ICompoundObj* AnimInstance_Acquire(LString* pPath, DWORD dwOption, int bPrepare)
{
    // The cache's loader (SWorld::LoadObjectResource) reads the options from g_World while it runs.
    g_World.m_dwResourceModelOption = dwOption;
    g_World.m_bResourceModelPrepare = bPrepare;
    int nRefCount;
    int bWasRetired;
    CCompoundObj* pModel = g_World.m_resourceCache.AcquireByName(pPath->c_str(), &nRefCount, &bWasRetired);
    g_World.m_dwResourceModelOption = 0;
    g_World.m_bResourceModelPrepare = 1;
    if (!pModel)
        return NULL;
    // The cached model is in use already (or was retired): this user gets an instance of its own.
    if (nRefCount > 1 || bWasRetired)
        return g_World.LoadObjectModel(*pPath, dwOption, bPrepare);
    return pModel;
}

// 0x9EF0C0
void AnimInstance_Release(ICompoundObj* pAnim, LString* pKey)
{
    const LString* pName = pKey ? pKey : pAnim->GetResourceCacheKey();
    g_World.m_resourceCache.ReleaseByName(pName->c_str());
    if (g_World.m_resourceCache.FindValue(*pName) != pAnim)
        g_GlobalObj.GetResourceManager()->DestroyCompoundObject(pAnim);
}
