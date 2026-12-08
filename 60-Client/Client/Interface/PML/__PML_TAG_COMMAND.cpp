#include "__PML_TAG_COMMAND.h"
#include "CPMLParser.h"                         // ParseAttributes / ParseFontStyle / ProcessTable*
#include "gfxmainframe/String/StringProcessW.h"   // CStringProcessW + STRING_SEPARATORS_W (ported reader)
#include <stdlib.h>                             // CRT free (the scalar-deleting quirk below)

namespace
{
    // 0x9B1E40 ParseColor(reader) -> packed ARGB. Four comma-separated integers, terminated by the
    // closing quote; packed (a<<24)|(r<<16)|(g<<8)|b.
    DWORD ParseColor(CStringProcessW* pReader)
    {
        bool bValid;
        int a = pReader->ReadInt(&bValid, true);
        pReader->SkipTo(L',', true);
        int r = pReader->ReadInt(&bValid, true);
        pReader->SkipTo(L',', true);
        int g = pReader->ReadInt(&bValid, true);
        pReader->SkipTo(L',', true);
        int b = pReader->ReadInt(&bValid, true);
        pReader->SkipTo(L'"', true);
        return ((DWORD)(a & 0xFF) << 24) | ((DWORD)(r & 0xFF) << 16) | ((DWORD)(g & 0xFF) << 8) | (DWORD)(b & 0xFF);
    }

    // 0x9B1C10 ParseIntegerPair(out[2], reader): two comma-separated integers, terminated by the
    // closing quote.
    void ParseIntegerPair(int out[2], CStringProcessW* pReader)
    {
        bool bValid;
        out[0] = pReader->ReadInt(&bValid, true);
        pReader->SkipTo(L',', true);
        out[1] = pReader->ReadInt(&bValid, true);
        pReader->SkipTo(L'"', true);
    }

    // 0x9B33F0 ParseAlignment(reader) -> 0..3. The alignment keyword up to the closing quote:
    // top = 1, center/middle = 2, right = 3, anything else (incl. left/bottom) = 0.
    int ParseAlignment(CStringProcessW* pReader)
    {
        STRING_SEPARATORS_W sep;
        sep.AddSeparator(L'"');
        LWString strWord;
        pReader->ReadToken(&strWord, &sep, true, false);
        if (strWord == L"top")
            return 1;
        if (strWord == L"center" || strWord == L"middle")
            return 2;
        if (strWord == L"right")
            return 3;
        return 0;
    }
}

// 0x9B5250: BASIC init (m_btType 0 then 2, m_dwId 0), COMMAND vftable, empty attribute map, cleared
// kind/tag-id/closing. The original's trailing "if (map size) clear()" is dead and omitted.
__PML_TAG_COMMAND::__PML_TAG_COMMAND()
{
    m_btType = 2;
    m_dwId = 0;
    m_btKind = 0;
    m_btClosing = 0;
    m_wPad = 0;
    m_dwTagId = 0;
}

// 0x9B5140 (teardown) / 0x9B5180 (scalar deleting dtor). The real std::map frees its own nodes on
// clear(); its sentinel is released by the implicit C++ destructor. bFree releases the object with
// CRT free, matching the scalar-deleting thunk.
void __PML_TAG_COMMAND::Destroy(BOOL bFree)
{
    m_mapAttrs.clear();
    if (bFree)
        free(this);   // quirk: the object was pool-allocated yet the deleting path uses CRT free
}

// slot 0 (0x9B6000).
BOOL __PML_TAG_COMMAND::ParseCommand(CPMLParser* pParser, int nTagId, BOOL bClosing, CStringProcessW* pReader)
{
    m_btKind = 0;
    m_dwTagId = nTagId;

    if (!bClosing)
    {
        m_btClosing = 0;
        switch (nTagId)
        {
        case 2:   // sml2
        case 5:   // center
        case 6:   // left
        case 7:   // right
        case 9:   // strong
            return TRUE;
        case 3:   // br
            m_btClosing = 2;
            return TRUE;
        case 4:   // p
        case 8:   // font
            return pParser->ParseAttributes(this, pReader);
        case 10:  // table
            pParser->ParseAttributes(this, pReader);
            pParser->ProcessTableTag(this);
            return TRUE;
        case 11:  // tr
            pParser->ParseAttributes(this, pReader);
            pParser->ProcessTableRow(this);
            return TRUE;
        case 12:  // td
            pParser->ParseAttributes(this, pReader);
            pParser->ProcessTableCell(this);
            return TRUE;
        default:
            return FALSE;
        }
    }

    // Closing tag: record it, fold the matching table element, and always accept.
    m_btClosing = 1;
    switch (nTagId)
    {
    case 10: pParser->ProcessTableTag(this);  break;
    case 11: pParser->ProcessTableRow(this);  break;
    case 12: pParser->ProcessTableCell(this); break;
    default: break;
    }
    return TRUE;
}

// slot 1 (0x9B6600): store the parsed attribute value in m_mapAttrs under its attribute id.
void __PML_TAG_COMMAND::ParseAttribute(CPMLParser* /*pParser*/, int nAttrId, CStringProcessW* pReader)
{
    switch (nAttrId)
    {
    case 2:  case 3:  case 5:  case 6:  case 12: case 13:
    case 16: case 18: case 19: case 20: case 24:
        {
            bool bValid;
            int nValue = pReader->ReadInt(&bValid, true);
            pReader->SkipTo(L'"', true);
            m_mapAttrs[nAttrId] = (DWORD)nValue;
        }
        break;

    case 4:   // bgcolor
    case 14:  // color
    case 17:  // bordercolor
        m_mapAttrs[nAttrId] = ParseColor(pReader);
        break;

    case 7:   // align
    case 8:   // valign
        m_mapAttrs[nAttrId] = (DWORD)ParseAlignment(pReader);
        break;

    case 9:   // abs_pos -> x,y stored under keys 10 and 11
        {
            int xy[2];
            ParseIntegerPair(xy, pReader);
            m_mapAttrs[10] = (DWORD)xy[0];
            m_mapAttrs[11] = (DWORD)xy[1];
        }
        break;

    case 15:  // style
        m_mapAttrs[nAttrId] = CPMLParser::ParseFontStyle(pReader);
        break;

    default:
        break;   // unlisted ids are silently ignored (original behaviour)
    }
}
