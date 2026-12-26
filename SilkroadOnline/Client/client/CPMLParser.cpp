#include "CPMLParser.h"
#include "gfx/gfxmainframe/StringProcessW.h"
#include "gfx/gfxmainframe/StringLineReaderW.h"
#include "__PML_DATA_OUTPUT.h"
#include "PMLTagPools.h"      // the tag pools and the tag types
#include <stdlib.h>   // _countof

// 0x9B3A30
CPMLParser::CPMLParser()
    : m_pDocument(NULL)
{
    // The vftable and the two list sentinels are made by the compiler / the list constructors.
}

// 0x9B2D60
CPMLParser::~CPMLParser()
{
    // The original empties both lists (the open-tag list twice) and frees their sentinels: the list
    // destructors do that.
    m_pDocument = NULL;
}

// 0x9B2DC0
BOOL CPMLParser::ParseAttributes(__PML_TAG_COMMAND* pTag, CStringProcessW* pReader)
{
    // One set for the whole loop: from the second attribute on, re-adding the separators sets chLast
    // to '=' before each name is read (as in the original).
    STRING_SEPARATORS_W separators;
    while (pReader->m_nPos < pReader->m_nLen)
    {
        separators.AddSeparator(L'\0').AddSeparator(L' ').AddSeparator(L'=');
        LWString strName;
        pReader->ReadToken(&strName, &separators, false, false);
        if (separators.chLast != L' ' && separators.chLast != L'=')
            return separators.chLast == 0;   // the end of the tag: TRUE; anything else: malformed

        // Over to the opening quote of the value.
        for (;;)
        {
            int nPos = pReader->m_nPos;
            if (nPos >= pReader->m_nLen || pReader->m_pszLine[nPos] == 0)
                return FALSE;
            if (pReader->m_pszLine[nPos] == L'"')
                break;
            pReader->m_nPos = nPos + 1;
        }
        if (pReader->m_nPos < pReader->m_nLen)
            ++pReader->m_nPos;

        int nAttrId = ClassifyAttribute(pTag->m_dwTagId, strName);
        if (!nAttrId)
            return TRUE;   // an attribute the tag does not take ends the list
        pTag->ParseAttribute(this, nAttrId, pReader);

        // Over the blanks before the next attribute.
        int nBlanks = pReader->CountConsecutiveCharacter(L' ');
        if (nBlanks)
        {
            pReader->m_nPos += nBlanks;
            if (pReader->m_nPos >= pReader->m_nLen)
                pReader->m_nPos = 0;
        }
    }
    return TRUE;
}

// 0x9B20F0
int CPMLParser::FindTagStart(const LWString& strText)
{
    LWString::size_type nFirst = strText.find(L'<');
    if (nFirst == LWString::npos)
        return -1;
    LWString::size_type nAfter = strText.find_first_not_of(L'<', nFirst);
    if (nAfter == LWString::npos)
        return -1;
    return (int)nAfter - 1;
}

// 0x9B2140
int CPMLParser::FindTagEnd(const LWString& strText)
{
    return (int)strText.find(L'>');
}

// 0x9B2160
int CPMLParser::ClassifyTag(const LWString& strName, BYTE* pbyKind, DWORD* pdwTagId)
{
    struct STagName
    {
        const wchar_t* pszName;
        BYTE           byKind;
        DWORD          dwTagId;
    };
    static const STagName s_aTags[] =
    {
        { L"sml2",   0,  2 },
        { L"br",     0,  3 },
        { L"p",      0,  4 },
        { L"left",   0,  6 },
        { L"center", 0,  5 },
        { L"right",  0,  7 },
        { L"font",   0,  8 },
        { L"strong", 0,  9 },
        { L"table",  0, 10 },
        { L"tr",     0, 11 },
        { L"td",     0, 12 },
        { L"img",    1, 13 },
        { L"layer",  2, 14 },
    };
    for (int i = 0; i < _countof(s_aTags); ++i)
    {
        if (strName == s_aTags[i].pszName)
        {
            *pbyKind  = s_aTags[i].byKind;
            *pdwTagId = s_aTags[i].dwTagId;
            return 2;
        }
    }
    *pbyKind  = 0;
    *pdwTagId = 0;
    return 0;
}

// 0x9B23E0
int CPMLParser::ClassifyAttribute(DWORD dwTagId, const LWString& strName)
{
    switch (dwTagId)
    {
    case 4:     // p
        if (strName == L"line_margin")  return 12;
        if (strName == L"align")        return 7;
        return strName == L"abs_pos" ? 9 : 0;
    case 8:     // font
        if (strName == L"index")        return 13;
        if (strName == L"color")        return 14;
        if (strName == L"style")        return 15;
        if (strName == L"bgcolor")      return 4;
        return strName == L"abs_pos" ? 9 : 0;
    case 10:    // table
        if (strName == L"width")        return 2;
        if (strName == L"height")       return 3;
        if (strName == L"bgcolor")      return 4;
        if (strName == L"border")       return 16;
        if (strName == L"bordercolor")  return 17;
        if (strName == L"cellpadding")  return 18;
        if (strName == L"align")        return 7;
        return strName == L"valign" ? 8 : 0;
    case 11:    // tr
        if (strName == L"height")       return 3;
        break;
    case 12:    // td
        if (strName == L"width")        return 2;
        if (strName == L"height")       return 3;
        if (strName == L"colspan")      return 19;
        if (strName == L"rowspan")      return 20;
        break;
    case 13:    // img
        if (strName == L"src")          return 21;
        if (strName == L"uv")           return 22;
        if (strName == L"width")        return 2;
        if (strName == L"height")       return 3;
        if (strName == L"set_id")       return 5;
        return strName == L"abs_pos" ? 9 : 0;
    case 14:    // layer
        if (strName == L"area")         return 23;
        if (strName == L"target_id")    return 6;
        return strName == L"like_text" ? 24 : 0;
    default:
        return 0;
    }
    // tr / td: the cell colour and alignment
    if (strName == L"bgcolor")          return 4;
    if (strName == L"align")            return 7;
    return strName == L"valign" ? 8 : 0;
}

// 0x9B3090
DWORD CPMLParser::ParseFontStyle(CStringProcessW* pReader)
{
    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'|').AddSeparator(L'"');

    LWString strWord;
    DWORD dwStyle = 0;
    for (;;)
    {
        pReader->ReadToken(&strWord, &separators, false, false);
        if (pReader->m_nPos < pReader->m_nLen)
            ++pReader->m_nPos;      // over the separator

        if (strWord == L"shadow")
            dwStyle |= 0x01;
        else if (strWord == L"bold")
            dwStyle |= 0x02;
        else if (strWord == L"blur")
            dwStyle |= 0x04;
        else if (strWord == L"outline")
            dwStyle |= 0x08;
        else if (strWord == L"underline")
            dwStyle |= 0x10;
        else if (strWord == L"glow")
            dwStyle |= 0x20;
        else if (strWord == L"italic")
            dwStyle |= 0x40;
        else
            break;

        if (separators.chLast != L'|')
            break;
    }
    return dwStyle;
}

// 0x9B3AA0
BOOL CPMLParser::IsSml2Text(const LWString& strText)
{
    if (strText.size() <= 13)
        return FALSE;
    // The find() test is always true here, so a text without an exact "</sml2>" passes too. Keep it:
    // hundreds of the shipped texts miss the closing tag or misspell it ("</ sml2>", "</Sml2>").
    return strText.substr(0, 6) == L"<sml2>" && strText.find(L"</sml2>") != 0;
}

// 0x9B3B60
void CPMLParser::NormalizeMarkupWhitespace(LWString* pstrText)
{
    // The line reader works in place on the string's own buffer.
    CStringLineReaderW reader(FALSE, TRUE);
    reader.Attach(const_cast<wchar_t*>(pstrText->c_str()), (int)pstrText->size());

    STRING_SEPARATORS_W separators;
    // 0x9B3C07..0x9B3C1E: NUL is the first delimiter, so EOF clears chLast.
    separators.AddSeparator(L'\0').AddSeparator(L'\r').AddSeparator(L'\t').AddSeparator(L'\n');

    LWString strResult;
    LWString strPiece;
    CStringProcessW* pLine = reader.NextNonEmptyLine();
    while (pLine)
    {
        pLine->ReadToken(&strPiece, &separators, false, false);
        if (pLine->m_nPos < pLine->m_nLen)
            ++pLine->m_nPos;        // over the separator
        strResult.append(strPiece);
        if (separators.chLast != L'\t' && separators.chLast != L'\n' && separators.chLast != L'\r')
            pLine = reader.NextNonEmptyLine();
    }
    *pstrText = strResult;
}

// 0x9B3E40
BOOL CPMLParser::ExtractNextMarkupToken(LWString* pstrText, LWString* pstrToken)
{
    int nStart = FindTagStart(*pstrText);
    if (nStart == 0)
    {
        int nEnd = FindTagEnd(*pstrText);
        if (nEnd != -1)
        {
            *pstrToken = pstrText->substr(1, nEnd - 1);
            pstrText->erase(0, nEnd + 1);
            return TRUE;
        }
    }
    else if (nStart != -1)
    {
        *pstrToken = pstrText->substr(0, nStart);
        pstrText->erase(0, nStart);
        return FALSE;
    }
    *pstrToken = *pstrText;
    pstrText->clear();
    return FALSE;
}

// The id the next tag of the document gets: one after the last tag's, 1 for the first.
static DWORD NextTagId(const __PML_DATA_OUTPUT* pDocument)
{
    if (pDocument->m_listTags.empty())
        return 1;
    return pDocument->m_listTags.back()->m_dwId + 1;
}

// 0x9B4BD0
DWORD CPMLParser::AddTextTag(const LWString* pText)
{
    if (pText->empty())
        return 0;

    __PML_TAG_STRING* pTag = g_pmlStringTagPool.New();   // the pool's New leaves the BASIC words to us
    pTag->m_btType = 1;
    pTag->m_dwId = 0;
    pTag->m_strText.assign(*pText, 0, LWString::npos);
    pTag->m_dwId = NextTagId(m_pDocument);
    m_pDocument->m_listTags.push_back(pTag);
    return pTag->m_dwId;
}

// 0x9B4C90
void CPMLParser::ProcessTableRow(const __PML_TAG_COMMAND* pTag)
{
    if (m_pDocument->m_mapTables.empty())
        return;
    SPMLTableInfo* pInfo = m_pDocument->FindTable(m_tableStack.front());
    if (!pInfo)
        return;

    if (pTag->m_btClosing)
    {
        // </tr>: the widest row so far gives the column count.
        LMap<short, short>::Type::iterator it = pInfo->mapRowCells.find(pInfo->nCurrentRow);
        if (it != pInfo->mapRowCells.end() && pInfo->nColumnCount < it->second)
            pInfo->nColumnCount = it->second;
    }
    else
    {
        // <tr>: the next row, no cells yet.
        ++pInfo->nCurrentRow;
        pInfo->mapRowCells.insert(std::make_pair(pInfo->nCurrentRow, (short)0));
    }
}

// 0x9B4D60
void CPMLParser::ProcessTableCell(const __PML_TAG_COMMAND* pTag)
{
    if (m_pDocument->m_mapTables.empty())
        return;
    SPMLTableInfo* pInfo = m_pDocument->FindTable(m_tableStack.front());
    if (!pInfo || pTag->m_btClosing)
        return;

    int nColSpan = 1;
    int nRowSpan = 1;
    LMap<DWORD, DWORD>::Type::const_iterator itAttr = pTag->m_mapAttrs.find(19);
    if (itAttr != pTag->m_mapAttrs.end())
        nColSpan = itAttr->second;
    itAttr = pTag->m_mapAttrs.find(20);
    if (itAttr != pTag->m_mapAttrs.end())
        nRowSpan = itAttr->second;

    LMap<short, short>::Type::iterator itRow = pInfo->mapRowCells.find(pInfo->nCurrentRow);
    if (itRow == pInfo->mapRowCells.end())
        return;
    ++itRow->second;   // the cell itself

    if (nColSpan > 1 || nRowSpan > 1)
    {
        // Every further cell the spans cover counts in its row (rows below are made on demand).
        unsigned short nRow = (unsigned short)pInfo->nCurrentRow;
        for (int r = 0; r < nRowSpan; ++r, ++nRow)
        {
            LMap<short, short>::Type::iterator itSpan = pInfo->mapRowCells.find((short)nRow);
            if (itSpan == pInfo->mapRowCells.end())
            {
                pInfo->mapRowCells.insert(std::make_pair((short)nRow, (short)0));
                itSpan = pInfo->mapRowCells.find((short)nRow);
            }
            for (int c = 0; c < nColSpan; ++c)
                if (r || c)
                    ++itSpan->second;
        }
    }
}

// 0x9B4F70
void CPMLParser::PushOpenTag(__PML_TAG_COMMAND* pTag)
{
    m_openTags.push_front(pTag);
}

// 0x9B5070
__PML_TAG_COMMAND* CPMLParser::PopOpenTag()
{
    if (m_openTags.empty())
        return NULL;
    __PML_TAG_COMMAND* pTag = m_openTags.front();
    m_openTags.pop_front();
    return pTag;
}

// 0x9B5600
DWORD CPMLParser::ParseMarkupTag(const LWString* pToken)
{
    if (pToken->empty())
        return 0;

    // The tag name: up to the first blank (the blanks after it skipped).
    LWString strName;
    CStringProcessW reader;
    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'\0').AddSeparator(L' ');
    reader.Attach(const_cast<wchar_t*>(pToken->c_str()));
    reader.ReadToken(&strName, &separators, false, false);
    if (separators.chLast == L' ')
    {
        reader.m_nPos += reader.CountRepeatedCharacter();
        if (reader.m_nPos >= reader.m_nLen)
            reader.m_nPos = 0;
    }

    BOOL bClosing = FALSE;
    if (!strName.empty() && strName[0] == L'/')
    {
        bClosing = TRUE;
        strName = strName.substr(1);
    }

    BYTE byKind = 0;
    DWORD dwTagId = 0;
    if (ClassifyTag(strName, &byKind, &dwTagId) != 2)
        return 0;

    __PML_TAG_COMMAND* pTag;
    switch (byKind)
    {
    case 0:  pTag = g_pmlCommandTagPool.New(); break;
    case 1:  pTag = g_pmlImageTagPool.New();   break;
    case 2:  pTag = g_pmlLayerTagPool.New();   break;
    default: return 0;
    }
    pTag->m_dwId = NextTagId(m_pDocument);

    if (!pTag->ParseCommand(this, dwTagId, bClosing, &reader))
    {
        pTag->Destroy(TRUE);   // 0x9B5180 with the free flag (the pool block goes to CRT free)
        return 0;
    }

    if (pTag->m_btClosing == 0)
    {
        PushOpenTag(pTag);
    }
    else if (pTag->m_btClosing == 1)
    {
        // A closing tag records the id of the tag it closes (attribute 1) - the innermost open one,
        // whatever its name.
        __PML_TAG_COMMAND* pOpenTag = PopOpenTag();
        if (!pOpenTag)
        {
            pTag->Destroy(TRUE);   // an unmatched closing tag goes back, as a tag that fails to parse
            return 0;
        }
        pTag->m_mapAttrs[1] = pOpenTag->m_dwId;
    }
    m_pDocument->m_listTags.push_back(pTag);
    return pTag->m_dwId;
}

// 0x9B59A0
char CPMLParser::ParseDocument(LWString* pText, __PML_DATA_OUTPUT* pDocument)
{
    if (!pDocument)
        return 0;
    m_pDocument = pDocument;
    if (!IsSml2Text(*pText))
        return 0;
    NormalizeMarkupWhitespace(pText);

    LWString strRest(*pText);
    m_openTags.clear();
    m_tableStack.clear();
    LWString strToken;
    while (!strRest.empty())
    {
        DWORD dwId;
        if (ExtractNextMarkupToken(&strRest, &strToken))
        {
            dwId = ParseMarkupTag(&strToken);
        }
        else
        {
            if (strToken.empty())
                return 0;
            dwId = AddTextTag(&strToken);
        }
        if (!dwId)
            return 0;
    }
    return 1;
}

// 0x9B5EE0
void CPMLParser::ProcessTableTag(const __PML_TAG_COMMAND* pTag)
{
    if (pTag->m_btClosing)
    {
        m_tableStack.pop_front();
        return;
    }
    // Not in the original (fix): the table is looked up and stored by its own full id (the original looked it up by
    // the TAG id, always 10, and keyed the map by a char, so a table whose id truncated to 10 made every
    // later <table> be skipped, and ids 256 apart collided).
    if (m_pDocument->FindTable(pTag->m_dwId))
        return;

    SPMLTableInfo info;
    info.dwTagId = pTag->m_dwId;
    m_pDocument->m_mapTables.insert(std::make_pair(pTag->m_dwId, info));
    m_tableStack.push_front(pTag->m_dwId);
}
