#include "ModDataSound.h"

#include <ctype.h>

#include "GFXFileManager/JArchiveFm.h"
#include "Client/Sound/SndSet.h"

// The SModDataArchive the slots receive is the IModData view of a CJArchiveFm (shared +0x20 cursor /
// +0x24 end), as in ModDataParticle.
static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// 0xC0B310
ModDataSound::ModDataSound()
{
    m_header = 0xFFFFFFFF;
    m_value  = 0.5f;
    m_word1  = 1;
    m_word2  = 16;
    m_word3  = 0xFFFFFFFF;
    m_word4  = 1;
    m_word5  = 0;
    m_byte1  = 0;
    m_byte2  = 0;
    m_byte3  = 0;
    m_byte4  = 0;
}

// 0xC634B0 (scalar deleting thunk 0xC0B3D0): the map itself is torn down by its own destructor.
ModDataSound::~ModDataSound()
{
    for (SetMap::iterator it = m_sets.begin(); it != m_sets.end(); ++it)
        g_poolSndSet.Delete(it->second);
}

// 0xC5FA20
SndSet* ModDataSound::FindSndSet(const LString& strKey, int bFallbackToFirst)
{
    SetMap::iterator it = m_sets.find(strKey);
    if (it != m_sets.end())
        return it->second;
    if (!bFallbackToFirst || m_sets.begin() == m_sets.end())
        return NULL;
    return m_sets.begin()->second;
}

// 0xC64090 (vslot 2)
char ModDataSound::CopyPayload(const IModData* src)
{
    char result = IModData::CopyPayload(src);
    const ModDataSound* pSource = static_cast<const ModDataSound*>(src);

    for (SetMap::const_iterator it = pSource->m_sets.begin(); it != pSource->m_sets.end(); ++it)
    {
        LString strName(it->first);
        SndSet* pSet = g_poolSndSet.New();
        pSet->CopyFrom(it->second);
        m_sets[strName] = pSet;
    }
    return result;
}

// 0xC604C0 (vslot 3)
int ModDataSound::Serialize(SModDataArchive* ar)
{
    int result = IModData::Serialize(ar);
    if (!result)
        return result;

    CJArchiveFm* pArchive = AsArchive(ar);
    int nSetCount = (int)m_sets.size();
    pArchive->WriteValue(nSetCount);
    if (nSetCount)
    {
        m_desc.Write(pArchive);
        for (SetMap::iterator it = m_sets.begin(); it != m_sets.end(); ++it)
        {
            // The set name goes out lower-cased.
            LString strName(it->first);
            LString strLowered;
            strLowered.resize(strName.size());
            for (size_t i = 0; i < strName.size(); ++i)
                strLowered[i] = (char)::tolower((unsigned char)strName[i]);
            pArchive->WriteString(strLowered);
            it->second->Save(pArchive);
        }
    }
    return 1;
}

// 0xC63F30 (vslot 4)
int ModDataSound::DeserializePayload(SModDataArchive* ar)
{
    if (!IModData::DeserializePayload(ar))
        return 0;

    CJArchiveFm* pArchive = AsArchive(ar);
    int nSetCount;
    pArchive->ReadValue(nSetCount);
    if (nSetCount <= 0)
        return 1;

    m_desc.Read(pArchive);
    LString strName;
    for (int i = 0; i < nSetCount; ++i)
    {
        pArchive->ReadString(strName);
        SndSet* pSet = g_poolSndSet.New();
        if (!pSet->Load(pArchive, &m_desc))
        {
            g_poolSndSet.Delete(pSet);
            return 0;
        }
        m_sets[strName] = pSet;
    }
    return 1;
}
