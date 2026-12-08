#include "CResChar.h"
#include "BSLib/BSDebug.h"               // BSAssertDialog (0x49E490)
#include "GFXFileManager/JArchiveFm.h"   // CJArchiveFm

// 0xC1EF10
CResChar::CResChar()
{
    m_generalInfo.packedType = 0x20000;
    m_attachInfo.nAttachKind = 13;
}

// 0xC1EF50
CResChar::~CResChar()
{
    CResChar::Clear();
}

// slot 6 (0xC1EF40)
void CResChar::Clear()
{
    CResObject::Clear();
}

// slot 7 (0xC1EFD0)
int CResChar::ReadFromArchive(CJArchiveFm* pAr, const SResFileHeader* pHeader, const int* pnMaterialSet)
{
    int nResult = CResAttachable::ReadFromArchive(pAr, pHeader, pnMaterialSet);
    if (!nResult)
        return nResult;

    int nComboNum = 0;
    pAr->ReadValue(nComboNum);
    if (nComboNum
        && !BSAssertDialog(36,
                "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\ResChar.cpp",
                "nComboNum == 0"))
        __debugbreak();
    return 1;
}

// slot 8 (0xC1F040)
int CResChar::WriteToArchive(CJArchiveFm* pAr)
{
    int nResult = CResAttachable::WriteToArchive(pAr);
    if (!nResult)
        return nResult;
    pAr->WriteValue(0);
    return 1;
}
