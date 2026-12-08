#include "CEFCBAN.h"

#include "EFGlobal.h"         // AcquireEFAnimationByName
#include "Client/Effect/Engine/IEESaveArchive.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xE0F92C
const SEERuntimeClass CEFCBAN::classCEFCBAN =
    { "CEFCBAN", sizeof(CEFCBAN), &CEFCBAN::CreateObject, &CEFController::classCEFController };

// 0xCBEDA0
CEFCBAN::CEFCBAN()
{
}

// 0xCBF5C0
CEEObject* CEFCBAN::CreateObject()
{
    return new CEFCBAN;
}

// 0xCB95A0
const SEERuntimeClass* CEFCBAN::GetRuntimeClass()
{
    return &classCEFCBAN;
}

// 0xCBB780
void CEFCBAN::Save(IEESaveArchive* pArchive)
{
    int nCount = (int)m_animationNames.size();
    pArchive->Write(&nCount, 4);
    for (int i = 0; i < nCount; ++i)
        pArchive->WriteString(m_animationNames[i]);
}

// 0xCC0B70
void CEFCBAN::Load(CJArchiveFm* pArchive)
{
    int nCount;
    pArchive->ReadValue(nCount);
    m_animationNames.resize(nCount, LString());
    for (int i = 0; i < nCount; ++i)
        pArchive->ReadString(m_animationNames[i]);
}

// 0xCBEE10
void CEFCBAN::ApplyLinks()
{
    LVector<CPrimAnimation*>::Type* pAnimations =
        static_cast<LVector<CPrimAnimation*>::Type*>(m_pOwner->m_globalData.GetOrCreateValue("BSAnimation"));
    pAnimations->resize(m_animationNames.size(), NULL);
    for (size_t i = 0; i < pAnimations->size(); ++i)
        (*pAnimations)[i] = AcquireEFAnimationByName(m_animationNames[i]);
}
