#pragma once

#include "CResAttachable.h"

// CResChar (RTTI .?AVCResChar@@, vftable 0x00E0CCB0, 10 slots; objengine\ResChar.cpp): the character
// resource object. No own members (sizeof 0x330); pooled (g_poolResChar, "S00070"). Packed type
// 0x20000, attachment kind 13. Constructor 0xC1EF10, destructor 0xC1EF50.
class CResChar : public CResAttachable
{
public:
    // 0xC1EF10
    CResChar();
    // 0xC1EF50 (slot 0 scalar deleting destructor 0xC1EFB0)
    virtual ~CResChar();

    // slot 6 (0xC1EF40): CResObject::Clear.
    virtual void Clear();
    // slot 7 (0xC1EFD0): the attachable sections, then the combo count (must be 0).
    virtual int  ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet);
    // slot 8 (0xC1F040): the attachable sections, then a zero combo count.
    virtual int  WriteToArchive(CJArchiveFm* pAr);
};
C_ASSERT(sizeof(CResChar) == (sizeof(void*) == 8 ? 1112 : 0x330));
