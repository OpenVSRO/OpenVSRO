#include "CQuestData.h"

#include <stdlib.h>                             // _wtol
#include "gfxmainframe/String/StringProcessW.h"    // CStringProcessW::ReadInt / ReadToken
#include "Client/Data/RefDataString.h"                      // SetRefDataString

namespace
{
    // questcontentsdata.txt: the empty reference list column, and the separator of the code names.
    const wchar_t s_szNoReference[] = L"xxx";
    const wchar_t QUEST_REF_SEPARATOR = L',';      // 0xD8C364
    // The text columns of a questcontentsdata.txt row after the second flag (read and dropped).
    const int QUESTCONTENTS_DROPPED_TEXTS = 8;
}

// 0x97E870
CQuestData::CQuestData()
{
    // The six LWString members and m_listReferrerIds default-construct first (member init) - that is
    // the original's sub_97E7B0 helper, the compiler's inlined empty-string / list-head setup. The
    // ctor body then only sets the two byte defaults below (m_dwId, m_byFlagA and the pad bytes are
    // left uninitialized, exactly as in the binary; the loaders always write them).
    m_byFlagB = 0xFF;
    m_byFlagC = 0;
}

// 0x97E780
CQuestData::~CQuestData()
{
    // The vftable reset and the member teardown (original sub_97E660: list clear + pool-free the head
    // node, then the six LWString dtors in reverse order) are compiler-emitted from the member set.
}

// 0x97E470: id, code name, type, a dropped column, two texts, a dropped column, three texts.
DWORD CQuestData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;
    m_dwId = (DWORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_strCodeName, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_byType = (BYTE)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);     // not used
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_str1, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_str2, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);     // not used
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_str3, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_str4, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_str5, strToken.c_str(), REFDATA_FOLDER_NONE);
    return m_dwId;
}

// 0x97E890
DWORD CQuestData::ParseContents(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators, QuestRefMap* pRefs)
{
    LWString strToken;
    pLine->ReadToken(&strToken, pSeparators, true, false);     // not used
    m_byFlagA = (BYTE)pLine->ReadInt(NULL, true);

    // The code names this quest refers to: a comma list, "xxx" for none. Each piece (cut at the
    // separator and taken up to its first nul) is filed under this quest's id.
    pLine->ReadToken(&strToken, pSeparators, true, false);
    if (strToken != s_szNoReference)
    {
        LWString strRest(strToken);
        size_t nOffset = 0;
        size_t nPos = strRest.find(QUEST_REF_SEPARATOR, 0);
        if (nPos == LWString::npos)
        {
            pRefs->insert(QuestRefMap::value_type(LWString(strToken.c_str()), m_dwId));
        }
        else
        {
            do
            {
                strRest.erase(nPos, strRest.size() - nPos);
                pRefs->insert(QuestRefMap::value_type(LWString(strRest.c_str()), m_dwId));
                strRest = strToken;
                nOffset += nPos + 1;
                strRest.erase(0, nOffset);
                nPos = strRest.find(QUEST_REF_SEPARATOR, 0);
            }
            while (nPos != LWString::npos);
            pRefs->insert(QuestRefMap::value_type(LWString(strRest.c_str()), m_dwId));
        }
    }

    m_byFlagB = (BYTE)pLine->ReadInt(NULL, true);
    LWString strDropped;
    for (int i = 0; i < QUESTCONTENTS_DROPPED_TEXTS; ++i)
    {
        pLine->ReadToken(&strToken, pSeparators, true, false);
        SetRefDataString(&strDropped, strToken.c_str(), REFDATA_FOLDER_NONE);
    }
    pLine->ReadToken(&strToken, pSeparators, true, false);
    m_byFlagC = (BYTE)_wtol(strToken.c_str());
    return m_dwId;
}

// 0x97EF70
void CQuestData::AssignReferenceList(LList<DWORD>::Type listIds)
{
    m_listReferrerIds = listIds;
}
