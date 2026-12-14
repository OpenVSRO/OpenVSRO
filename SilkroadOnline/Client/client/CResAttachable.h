#pragma once

#include "CResObject.h"
#include "SAttachmentInfo.h"

// CResAttachable (RTTI .?AVCResAttachable@@, vftable 0x00E0B5FC, 10 slots): a resource object with an
// attachment block (the attachable parts of a character). sizeof 0x330; pooled (g_poolResAttachable,
// "S00072"). Packed type 0x20005. Constructor 0xBE6620, destructor 0xBE6030.
class CResAttachable : public CResObject
{
public:
    // 0xBE6620
    CResAttachable();
    // 0xBE6030 (slot 0 scalar deleting destructor 0xBE6680)
    virtual ~CResAttachable();

    // slot 3 (0xBE60E0): the attachment block.
    virtual const SAttachmentInfo* GetAttachmentInfo();
    // slot 6 (0xBE4B80): CResObject::Clear.
    virtual void        Clear();
    // slot 7 (0xBE4B90): the resource sections, then the attachment block (three ids and the entries).
    virtual int         ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet);
    // slot 8 (0xBDA070)
    virtual int         WriteToArchive(CJArchiveFm* pAr);
    // slot 9 (0xBD56C0): CResObject::RemovePrimitive; a mesh also drops its attachment entry.
    virtual void        RemovePrimitive(short nKind, int nKey, CPrim* pPrimitive);

public:
    SAttachmentInfo     m_attachInfo;   // +0x314
};
C_ASSERT(offsetof(CResAttachable, m_attachInfo) == (sizeof(void*) == 8 ? 1072 : 0x314));
C_ASSERT(sizeof(CResAttachable) == (sizeof(void*) == 8 ? 1112 : 0x330));
