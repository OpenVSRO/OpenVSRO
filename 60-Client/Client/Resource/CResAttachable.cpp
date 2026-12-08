#include "CResAttachable.h"
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm

// 0xBE6620
CResAttachable::CResAttachable()
{
    m_generalInfo.packedType = 0x20005;
}

// 0xBE6030. Clear; the attachment entries free themselves, then the base destructor runs.
CResAttachable::~CResAttachable()
{
    CResAttachable::Clear();
}

// slot 3 (0xBE60E0)
const SAttachmentInfo* CResAttachable::GetAttachmentInfo()
{
    return &m_attachInfo;
}

// slot 6 (0xBE4B80)
void CResAttachable::Clear()
{
    CResObject::Clear();
}

// slot 7 (0xBE4B90)
int CResAttachable::ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet)
{
    int nResult = CResObject::ReadFromArchive(pAr, pHeader, pnMaterialSet);
    if (!nResult)
        return nResult;

    CJArchiveFm& ar = *pAr;
    ar.ReadValue(m_attachInfo.nAttachType);
    ar.ReadValue(m_attachInfo.nAttachKind);
    ar.ReadValue(m_attachInfo.dwFlags);
    int nEntries = 0;
    ar.ReadValue(nEntries);
    m_attachInfo.vecEntries.resize(nEntries, SAttachmentEntry());
    for (int i = 0; i < nEntries; ++i)
    {
        SAttachmentEntry entry;
        ar.ReadValue(entry.nSlot);
        ar.ReadValue(entry.nPrimitiveKey);
        entry.pOwner = &m_attachInfo;
        m_attachInfo.vecEntries[i] = entry;
    }
    return 1;
}

// slot 8 (0xBDA070): the resource sections, then the attachment block as ReadFromArchive reads it.
int CResAttachable::WriteToArchive(CJArchiveFm* pAr)
{
    int nResult = CResObject::WriteToArchive(pAr);
    if (!nResult)
        return nResult;

    CJArchiveFm& ar = *pAr;
    ar.WriteValue(m_attachInfo.nAttachType);
    ar.WriteValue(m_attachInfo.nAttachKind);
    ar.WriteValue(m_attachInfo.dwFlags);
    LVector<SAttachmentEntry>::Type& vecEntries = m_attachInfo.vecEntries;
    int nEntries = (int)vecEntries.size();
    ar.WriteValue(nEntries);
    for (int i = 0; i < nEntries; ++i)
    {
        ar.WriteValue(vecEntries[i].nSlot);
        ar.WriteValue(vecEntries[i].nPrimitiveKey);
    }
    return 1;
}

// slot 9 (0xBD56C0)
void CResAttachable::RemovePrimitive(short nKind, int nKey, CPrim* pPrimitive)
{
    CResObject::RemovePrimitive(nKind, nKey, pPrimitive);
    if (nKind != KIND_MESH)
        return;
    LVector<SAttachmentEntry>::Type& vecEntries = m_attachInfo.vecEntries;
    for (LVector<SAttachmentEntry>::Type::iterator it = vecEntries.begin(); it != vecEntries.end(); ++it)
    {
        if (it->nPrimitiveKey == nKey)
        {
            vecEntries.erase(it);
            return;
        }
    }
}
