#include "SndTrack.h"

#include <ctype.h>

#include "Client/Object/CGlobalObj.h"                    // g_GlobalObj (0x01112FB0): the resource manager, the program type
#include "Client/Resource/Prim/CPrimSound.h"
#include "GFXFileManager/JArchiveFm.h"
#include "Client/Resource/ResourceMgr.h"                   // CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef
#include "Client/Resource/Prim/SPrimSoundDesc.h"

namespace
{
    // The primitive kind of a sound in the resource manager's caches.
    const short kPrimKindSound = 5;
    // CGlobalObj::GetProgramType() of the editor tools: only they load the sounds (the client keeps none).
    const DWORD kProgramTypeTool = 1;
}

// 0x1114678 (static initialiser 0xD7A7E0)
CMemPool<0x5330303032330000ui64, SndTrack, 1000, 1> g_poolSndTrack;

SndTrack::SndTrack()
    : m_id(0), m_pSound(NULL)
{
}

// 0xC5F1B0
SndTrack::~SndTrack()
{
    if (m_pSound)
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_pSound);
    m_pSound = NULL;
}

// 0xC5AD30
void SndTrack::SetAttenuation(LONG lVolume)
{
    if (m_pSound)
        m_pSound->SetAttenuation(lVolume);
}

// 0xC5AD50
void SndTrack::SetDistanceRange(float fMinDistance, float fMaxDistance)
{
    if (m_pSound)
        m_pSound->SetPan(fMinDistance, fMaxDistance);   // CPrimSound::SetPan sets the 3D distances
}

// 0xC60000
int SndTrack::Save(CJArchiveFm* pArchive) const
{
    int bHasSound = m_pSound != NULL;
    pArchive->WriteValue(bHasSound);
    if (bHasSound)
    {
        // The resource key goes out lower-cased.
        const LString& strKey = m_pSound->GetKey();
        LString strLowered;
        strLowered.resize(strKey.size());
        for (size_t i = 0; i < strKey.size(); ++i)
            strLowered[i] = (char)::tolower((unsigned char)strKey[i]);
        pArchive->WriteString(strLowered);

        pArchive->WriteValue(m_id);
        pArchive->WriteString(m_name);
    }
    return 1;
}

// 0xC614B0
int SndTrack::Load(CJArchiveFm* pArchive, SPrimSoundDesc* pDesc)
{
    int nFlag;
    pArchive->ReadValue(nFlag);
    if (nFlag != 1)
        return 0;

    LString strKey;
    pArchive->ReadString(strKey).ReadValue(m_id);
    pArchive->ReadString(m_name);

    if (g_GlobalObj.GetProgramType() == kProgramTypeTool)
    {
        CPrim* pPrim;
        if (!g_GlobalObj.GetResourceManager()->AcquirePrimitive(kPrimKindSound, strKey, pDesc, &pPrim))
        {
            m_pSound = NULL;
            return 0;
        }
        m_pSound = static_cast<CPrimSound*>(pPrim);
    }
    else
    {
        m_pSound = NULL;
    }
    return 1;
}

// 0xC60290
void SndTrack::CopyFrom(const SndTrack* pSource)
{
    if (!pSource->m_pSound)
        return;

    m_id = pSource->m_id;
    m_name = pSource->m_name;

    SPrimSoundDesc desc;
    LString strKey(pSource->m_pSound->GetKey());
    if (g_GlobalObj.GetProgramType() == kProgramTypeTool)
    {
        CPrim* pPrim;
        g_GlobalObj.GetResourceManager()->AcquirePrimitive(kPrimKindSound, strKey, &desc, &pPrim);
        m_pSound = static_cast<CPrimSound*>(pPrim);     // NULL when the acquire failed
    }
    else
    {
        m_pSound = NULL;
    }
}
