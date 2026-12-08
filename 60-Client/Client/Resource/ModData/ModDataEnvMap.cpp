#include "ModDataEnvMap.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm (the archive the SModDataArchive view aliases)

static inline CJArchiveFm* AsArchive(SModDataArchive* ar) { return reinterpret_cast<CJArchiveFm*>(ar); }

// 0xC03BD0: empty body - no members to free, the base vptr reset is compiler-emitted.
ModDataEnvMap::~ModDataEnvMap()
{
}

// 0xC5C430 (vslot 3): the four words are the inlined WriteValue pattern (Flush when the buffer is short).
int ModDataEnvMap::Serialize(SModDataArchive* ar)
{
    if ( !IModData::Serialize(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->WriteValue(m_param1);
    fm->WriteValue(m_param2);
    fm->WriteValue(m_param3);
    fm->WriteValue(m_param4);
    return 1;
}

// 0xC5C4E0 (vslot 4): the four words are the inlined ReadValue pattern (Refill when the buffer is short).
int ModDataEnvMap::DeserializePayload(SModDataArchive* ar)
{
    if ( !IModData::DeserializePayload(ar) )
        return 0;

    CJArchiveFm* fm = AsArchive(ar);
    fm->ReadValue(m_param1);
    fm->ReadValue(m_param2);
    fm->ReadValue(m_param3);
    fm->ReadValue(m_param4);
    return 1;
}
