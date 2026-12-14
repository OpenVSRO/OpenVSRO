#include "IModData.h"
#include "GFXFileManager/JArchiveFm.h"

// 0xC02B30 (base destructor body; scalar deleting thunk is compiler-emitted for vftable slot 0)
IModData::~IModData()
{
    // vptr reset only; no fields freed, no base.
}

// vftable slot 1 (0xC02B40): empty hook.
void IModData::OnSlot1()
{
}

// 0xC5ACE0 (vslot 2)
char IModData::CopyPayload(const IModData* src)
{
    m_value = src->m_value;
    m_word1 = src->m_word1;
    m_word2 = src->m_word2;
    m_word3 = src->m_word3;
    m_word4 = src->m_word4;
    m_word5 = src->m_word5;
    m_byte1 = src->m_byte1;
    m_byte2 = src->m_byte2;
    m_byte3 = src->m_byte3;
    m_byte4 = src->m_byte4;
    return (char)m_byte4;   // original returns the last byte it copied
}

// 0xC5C130: the class ID followed by the fixed 28-byte resource payload.
int IModData::Serialize(SModDataArchive* ar)
{
    ar->WriteValue(m_header);
    ar->WriteValue(m_value);
    ar->WriteValue(m_word1);
    ar->WriteValue(m_word2);
    ar->WriteValue(m_word3);
    ar->WriteValue(m_word4);
    ar->WriteValue(m_word5);
    ar->WriteValue(m_byte1);
    ar->WriteValue(m_byte2);
    ar->WriteValue(m_byte3);
    ar->WriteValue(m_byte4);
    return 1;
}

// 0xC5C2A0: the caller has already consumed the class ID.
int IModData::DeserializePayload(SModDataArchive* ar)
{
    if (!ar->EnsureBuffered(28)) return 0;
    ar->ReadValue(m_value);
    ar->ReadValue(m_word1);
    ar->ReadValue(m_word2);
    ar->ReadValue(m_word3);
    ar->ReadValue(m_word4);
    ar->ReadValue(m_word5);
    ar->ReadValue(m_byte1);
    ar->ReadValue(m_byte2);
    ar->ReadValue(m_byte3);
    ar->ReadValue(m_byte4);
    return 1;
}
