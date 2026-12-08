#include "GhachaNpcData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x745500
CGhachaNpcData::CGhachaNpcData()
{
    m_byService = 0;
    m_dwNpcID = 0;
    m_bySelectionGachaID = 0;
    m_byWasteGachaID = 0;
}

// 0x745520
CGhachaNpcData::~CGhachaNpcData()
{
}

// 0x745530: the Service test is on the stored byte (al); the result is read back from +08.
DWORD CGhachaNpcData::Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_byService = (BYTE)pLine->ReadInt(NULL, true);
    if (!m_byService)
        return 0;
    m_dwNpcID = pLine->ReadInt(NULL, true);
    m_bySelectionGachaID = (BYTE)pLine->ReadInt(NULL, true);
    m_byWasteGachaID = (BYTE)pLine->ReadInt(NULL, true);
    return m_dwNpcID;
}

// 0x745590
BYTE CGhachaNpcData::GetSelectionGachaID()
{
    return m_bySelectionGachaID;
}
