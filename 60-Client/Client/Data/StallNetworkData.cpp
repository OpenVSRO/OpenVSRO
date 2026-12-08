#include "StallNetworkData.h"

#include "gfxmainframe/String/StringProcessW.h"

// 0x6D56D0
CStallNetworkData::CStallNetworkData()
{
}

// 0x6D56C0
CStallNetworkData::~CStallNetworkData()
{
}

// 0x6D5500
SFmnCategoryTreeRecord* CStallNetworkData::GetCategoryData()
{
    return &m_Category;
}

// 0x6D5510
SFmnTidGroupMapRecord* CStallNetworkData::GetTidGroupData()
{
    return &m_TidGroup;
}

// 0x6D5720: two local strings, the first never used (state 0 / 1 of the EH frame); every column
// goes through strToken and is then assigned. The result is copy-constructed from the key after
// the reads.
LWString CStallNetworkData::ReadCategoryTree(CStringProcessW* pLine,
                                             STRING_SEPARATORS_W* pSeparators)
{
    LWString strUnused;
    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Category.strColumn2 = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Category.strNameStrID = strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_Category.strColumn4 = strToken;
    m_Category.dwColumn5 = pLine->ReadInt(NULL, true);
    m_Category.byClassCount = (BYTE)pLine->ReadInt(NULL, true);
    return m_Category.strNameStrID;
}

// 0x6D5570: 16-bit arithmetic in the binary (movzx ax / add ax, ax); type IDs 1 .. 3 are read
// back from the object, type ID 4 is the last read value.
WORD CStallNetworkData::ReadTidGroupMap(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    m_TidGroup.nTidGroupID = pLine->ReadInt(NULL, true);
    m_TidGroup.byTypeID1 = (BYTE)pLine->ReadInt(NULL, true);
    m_TidGroup.byTypeID2 = (BYTE)pLine->ReadInt(NULL, true);
    m_TidGroup.byTypeID3 = (BYTE)pLine->ReadInt(NULL, true);
    BYTE byTypeID4 = (BYTE)pLine->ReadInt(NULL, true);
    m_TidGroup.byTypeID4 = byTypeID4;
    WORD wKey = (WORD)(((WORD)byTypeID4 << 4) | (WORD)(m_TidGroup.byTypeID3 & 0x0F));
    wKey = (WORD)((wKey << 2) | (WORD)(m_TidGroup.byTypeID2 & 0x03));
    wKey = (WORD)((wKey << 3) | (WORD)(m_TidGroup.byTypeID1 & 0x07));
    return (WORD)(wKey << 2);
}
