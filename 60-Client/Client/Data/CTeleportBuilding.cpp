#include "CTeleportBuilding.h"

#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W

// 0x976770
CTeleportBuilding::CTeleportBuilding()
{
    // m_record (SObjectDefinition base) constructs itself; dwTeleportParam left uninitialised to
    // match the original (quirk 2).
}

// 0x9766F0 (dtor body); vslot-0 deleting dtor 0x976740 runs this then free(this) when flagged.
CTeleportBuilding::~CTeleportBuilding()
{
}

// 0x976700
DWORD CTeleportBuilding::Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_record.ParseObjectDefinition(pLine, pSeparators);         // 0x972910 shared
    m_record.dwTeleportParam = (DWORD)pLine->ReadInt(NULL, true);
    return m_record.dwID;                                        // leftover; the caller ignores it
}
