#include "Launcher/StdAfx.h"

#include "HTMLDrawer.h"

#include <mbstring.h>
#include <stdlib.h>

#include "Launcher/LauncherConfig.h"
#include "Launcher/TextStringManager.h"

namespace
{
    // g_nLanguage of English: lines break at spaces (CutLastWord).
    const int LANGUAGE_ENGLISH = 4;

    // Alignments of the atoms (<p align>, <center>).
    enum
    {
        ALIGN_LEFT      = 0,
        ALIGN_CENTER    = 1,
        ALIGN_RIGHT     = 2,
    };

    // A <li> becomes this bullet (code page 949).
    const char BULLET[] = "\xA1\xDC";

    struct COLOR_NAME
    {
        const char* pszName;
        const char* pszValue;
    };

    // The colour names <font color> knows, in the order the original compares them (it groups
    // the comparisons alphabetically; every name is reachable).
    // BUG(LD-162): Khaki is #F0E86C (the HTML value is #F0E68C), Moccasin is spelled Mocassin.
    const COLOR_NAME COLOR_NAMES[] =
    {
        { "AliceBlue",            "#F0F8FF" },
        { "AntiqueWhite",         "#FAEBD7" },
        { "Aqua",                 "#00FFFF" },
        { "Aquamarine",           "#7FFFD4" },
        { "Azure",                "#F0FFFF" },
        { "Beige",                "#F5F5DC" },
        { "Black",                "#000000" },
        { "BlanchedAlmond",       "#FFEBCD" },
        { "Blue",                 "#0000FF" },
        { "BlueViolet",           "#8A2BE2" },
        { "Brown",                "#A52A2A" },
        { "Bisque",               "#FFE4C4" },
        { "BurlyWood",            "#DEB887" },
        { "CadetBlue",            "#5F9EA0" },
        { "Chartreuse",           "#7FFF00" },
        { "Chocolate",            "#D2691E" },
        { "Coral",                "#FF7F50" },
        { "CornflowerBlue",       "#6495ED" },
        { "CornSilk",             "#FFF8DC" },
        { "Crimson",              "#DC143C" },
        { "Cyan",                 "#00FFFF" },
        { "DarkBlue",             "#00008B" },
        { "DarkCyan",             "#008B8B" },
        { "DarkGoldenrod",        "#B8860B" },
        { "DarkGray",             "#A9A9A9" },
        { "DarkGreen",            "#006400" },
        { "DarkKhaki",            "#BDB76B" },
        { "DarkMagenta",          "#8B008B" },
        { "DarkOliveGreen",       "#556B2F" },
        { "DarkOrange",           "#FF8C00" },
        { "DarkOrchid",           "#9932CC" },
        { "DarkRed",              "#8B0000" },
        { "DarkSalmon",           "#E9967A" },
        { "DarkSeaGreen",         "#8FBC8F" },
        { "DarkSlateBlue",        "#483D8B" },
        { "DarkSlateGray",        "#2F4F4F" },
        { "DarkTurquoise",        "#00CED1" },
        { "DarkViolet",           "#9400D3" },
        { "DeepPink",             "#FF1493" },
        { "DeepSkyBlue",          "#00BFFF" },
        { "DimGray",              "#696969" },
        { "DodgerBlue",           "#1E90FF" },
        { "FireBrick",            "#B22222" },
        { "FloralWhite",          "#FFFAF0" },
        { "ForestGreen",          "#228B22" },
        { "Fuchsia",              "#FF00FF" },
        { "Gainsboro",            "#DCDCDC" },
        { "GhostWhite",           "#F8F8FF" },
        { "Gold",                 "#FFD700" },
        { "Goldenrod",            "#DAA520" },
        { "Gray",                 "#808080" },
        { "Green",                "#008000" },
        { "GreenYellow",          "#ADFF2F" },
        { "Honeydew",             "#F0FFF0" },
        { "HotPink",              "#FF69B4" },
        { "IndianRed",            "#CD5C5C" },
        { "Indigo",               "#4B0082" },
        { "Ivory",                "#FFFFF0" },
        { "Khaki",                "#F0E86C" },
        { "Lavender",             "#E6E6FA" },
        { "LavenderBlush",        "#FFF0F5" },
        { "LawnGreen",            "#7CFC00" },
        { "LemonChiffon",         "#FFFACD" },
        { "LightBlue",            "#ADD8E6" },
        { "LightCoral",           "#F08080" },
        { "LightCyan",            "#E0FFFF" },
        { "LightGoldenrodYellow", "#FAFAD2" },
        { "LightGray",            "#D3D3D3" },
        { "LightGreen",           "#90EE90" },
        { "LightPink",            "#FFB6C1" },
        { "LightSalmon",          "#FFA07A" },
        { "LightSkyBlue",         "#87CEFA" },
        { "LightSeaGreen",        "#20B2AA" },
        { "LightSlateGray",       "#778899" },
        { "LightSteelBlue",       "#B0C4DE" },
        { "LightYellow",          "#FFFFE0" },
        { "Lime",                 "#00FF00" },
        { "LimeGreen",            "#32CD32" },
        { "Linen",                "#FAF0E6" },
        { "Magenta",              "#FF00FF" },
        { "Maroon",               "#800000" },
        { "MediumAquamarine",     "#66CDAA" },
        { "MediumBlue",           "#0000CD" },
        { "MediumOrchid",         "#BA55D3" },
        { "MediumPurple",         "#9370DB" },
        { "MediumSeaGreen",       "#3CB371" },
        { "MediumSlateBlue",      "#7B68EE" },
        { "MediumSpringGreen",    "#00FA9A" },
        { "MediumTurquoise",      "#48D1CC" },
        { "MediumVioletRed",      "#C71585" },
        { "MidnightBlue",         "#191970" },
        { "MintCream",            "#F5FFFA" },
        { "MistyRose",            "#FFE4E1" },
        { "Mocassin",             "#FFE4B5" },
        { "NavajoWhite",          "#FFDEAD" },
        { "Navy",                 "#000080" },
        { "OldLace",              "#FDF5E6" },
        { "Olive",                "#808000" },
        { "OliveDrab",            "#6B8E23" },
        { "Orange",               "#FFA500" },
        { "OrangeRed",            "#FF4500" },
        { "Orchid",               "#DA70D6" },
        { "PaleGoldenrod",        "#EEE8AA" },
        { "PaleGreen",            "#98FB98" },
        { "PaleTurquoise",        "#AFEEEE" },
        { "PaleVioletRed",        "#DB7093" },
        { "PapayaWhip",           "#FFEFD5" },
        { "PeachPuff",            "#FFDAB9" },
        { "Peru",                 "#CD853F" },
        { "Pink",                 "#FFC0CB" },
        { "Plum",                 "#DDA0DD" },
        { "PowderBlue",           "#B0E0E6" },
        { "Purple",               "#800080" },
        { "Red",                  "#FF0000" },
        { "RosyBrown",            "#BC8F8F" },
        { "RoyalBlue",            "#4169E1" },
        { "SaddleBrown",          "#8b4513" },
        { "Salmon",               "#FA8072" },
        { "SandyBrown",           "#F4A460" },
        { "SeaGreen",             "#2E8B57" },
        { "SeaShell",             "#FFF5EE" },
        { "Sienna",               "#A0522D" },
        { "Silver",               "#C0C0C0" },
        { "SpringGreen",          "#00FF7F" },
        { "SkyBlue",              "#87CEEB" },
        { "SlateBlue",            "#6A5ACD" },
        { "SlateGray",            "#708090" },
        { "Snow",                 "#FFFAFA" },
        { "SteelBlue",            "#4682B4" },
        { "Tan",                  "#D2B48C" },
        { "Teal",                 "#008080" },
        { "Tomato",               "#FF6347" },
        { "Turquoise",            "#40E0D0" },
        { "Thistle",              "#D8BFD8" },
        { "Violet",               "#EE82EE" },
        { "Wheat",                "#F5DEB3" },
        { "White",                "#FFFFFF" },
        { "WhiteSmoke",           "#F5F5F5" },
        { "Yellow",               "#FFFF00" },
        { "YellowGreen",          "#9ACD32" },
    };
}

CHTMLAtom::CHTMLAtom()
{
    m_nLine = 0;
    m_nAscent = 0;
    m_wAlign = 0;
    m_bHover = false;
}

CHTMLAtom::CHTMLAtom(const CHTMLAtom& atom)
    : CObject()
{
    m_strText = atom.m_strText;
    m_Font = atom.m_Font;
    m_rc.left = atom.m_rc.left;
    m_rc.top = atom.m_rc.top;
    m_rc.right = atom.m_rc.right;
    m_rc.bottom = atom.m_rc.bottom;
    m_nAscent = atom.m_nAscent;
    m_wAlign = atom.m_wAlign;
    m_nLine = atom.m_nLine;
    m_strLink = atom.m_strLink;
    m_bHover = atom.m_bHover;
}

CHTMLDrawer::CHTMLDrawer()
{
}

CHTMLDrawer::~CHTMLDrawer()
{
    DeleteAtoms(&m_arrLines);
}

int CHTMLDrawer::ParseNumber(char* pszText)
{
    char* p = pszText;
    while (*p == ' ' || *p == '\t')
        ++p;
    char chFirst = *p;
    char* pszEnd;
    int nValue = strtol(p, &pszEnd, 10);
    if (nValue == 0 && chFirst != '0')
        return 0;
    p = pszEnd;
    while (*p == ' ' || *p == '\t')
        ++p;
    return *p == 0 ? nValue : 0;
}

void CHTMLDrawer::OffsetAtoms(CObArray* pAtoms, int nBaseline, int nFirst)
{
    for (int i = nFirst; i < pAtoms->GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)pAtoms->GetAt(i);
        if (pAtom->m_nAscent != nBaseline)
            OffsetRect(&pAtom->m_rc, 0, nBaseline - pAtom->m_nAscent);
    }
}

bool CHTMLDrawer::GetLinkAt(const POINT* ppt, CHTMLAtom** ppAtom)
{
    for (int i = 0; i < m_arrLinks.GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)m_arrLinks.GetAt(i);
        *ppAtom = pAtom;
        CRect rc(pAtom->m_rc);
        if (PtInRect(&rc, *ppt))
            return true;
    }
    return false;
}

bool CHTMLDrawer::SetHover(CHTMLAtom* pAtom, LPRECT prcDirty)
{
    bool bChanged = false;
    for (int i = 0; i < m_arrLinks.GetSize(); ++i)
    {
        CHTMLAtom* pLink = (CHTMLAtom*)m_arrLinks.GetAt(i);
        if (pLink == pAtom)
        {
            if (pLink->m_bHover)
                continue;
            pLink->m_bHover = true;
        }
        else
        {
            if (!pLink->m_bHover)
                continue;
            pLink->m_bHover = false;
        }
        UnionRect(prcDirty, prcDirty, &pLink->m_rc);
        bChanged = true;
    }
    return bChanged;
}

bool CHTMLDrawer::GetLineRect(int nLine, LPRECT prc)
{
    for (int i = 0; i < m_arrLines.GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)m_arrLines.GetAt(i);
        if (pAtom->m_nLine == nLine)
        {
            prc->left = pAtom->m_rc.left;
            prc->top = pAtom->m_rc.top;
            prc->right = pAtom->m_rc.right;
            prc->bottom = pAtom->m_rc.bottom;
            return true;
        }
    }
    return false;
}

void CHTMLDrawer::DrawAtoms(CDC* pDC, int nLine, CObArray* pAtoms, COLORREF crHover,
                            bool bUnderline)
{
    CFont* pFont = NULL;
    CFont* pOldFont = NULL;
    // BUG(LD-146): set by the first atom drawn, but restored also when none was.
    COLORREF crOld;
    pDC->SetBkMode(TRANSPARENT);

    RECT rcLine;
    if (!GetLineRect(nLine, &rcLine))
        return;
    int nScroll = rcLine.top - m_rcView.top;
    // The atoms are taken from index nLine on.
    for (int i = nLine; i < pAtoms->GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)pAtoms->GetAt(i);
        if (pAtom->m_nLine < nLine)
            continue;

        CHTMLFont font(pAtom->m_Font);
        if (pAtom->m_bHover)
        {
            font.m_crColor = crHover;
            font.m_bUnderline = bUnderline;
        }
        CFont* pNewFont = font.CreateFont(pDC);
        if (pFont)
        {
            pDC->SelectObject(pNewFont);
            delete pFont;
            pFont = pNewFont;
            pDC->SetTextColor(font.m_crColor);
        }
        else
        {
            pFont = pNewFont;
            pOldFont = pDC->SelectObject(pNewFont);
            crOld = pDC->SetTextColor(font.m_crColor);
        }

        RECT rc;
        CopyRect(&rc, &pAtom->m_rc);
        rc.top -= nScroll;
        rc.bottom -= nScroll;
        if (m_rcView.bottom > rc.bottom)
            pDC->DrawText(pAtom->m_strText, pAtom->m_strText.GetLength(), &rc,
                          DT_SINGLELINE | DT_NOPREFIX);
    }

    pDC->SelectObject(pOldFont);
    pDC->SetTextColor(crOld);
    if (pFont)
        delete pFont;
}

void CHTMLDrawer::Draw(CDC* pDC, int nLine, COLORREF crHover, bool bUnderline)
{
    DrawAtoms(pDC, nLine, &m_arrLines, crHover, bUnderline);
}

// ---------------------------------------------------------------------------------------------
// CHTMLFont

CHTMLFont::CHTMLFont()
{
    m_crColor = RGB(0, 0, 0);
    m_nSizeLevel = 3;
    m_strFace = g_TextStringManager.GetText("UIC_STT_FONTNAME").c_str();
    m_dSize = 6.0;
    m_bBold = false;
    m_bItalic = false;
    m_bUnderline = false;
    m_wCharSet = DEFAULT_CHARSET;
}

CHTMLFont::CHTMLFont(const CHTMLFont& font)
    : CObject()
{
    Copy(font);
}

CHTMLFont& CHTMLFont::operator=(const CHTMLFont& font)
{
    if (this != &font)
        Copy(font);
    return *this;
}

void CHTMLFont::Copy(const CHTMLFont& font)
{
    m_strFace = font.m_strFace;
    m_dSize = font.m_dSize;
    m_bBold = font.m_bBold;
    m_bItalic = font.m_bItalic;
    m_bUnderline = font.m_bUnderline;
    m_wCharSet = font.m_wCharSet;
    m_crColor = font.m_crColor;
    m_nSizeLevel = font.m_nSizeLevel;
}

CFont* CHTMLFont::CreateFont(CDC* pDC) const
{
    CFont* pFont = new CFont;
    HDC hDC = pDC->m_hAttribDC;
    double dPixels;
    if (hDC)
        dPixels = (double)GetDeviceCaps(hDC, LOGPIXELSY) * m_dSize;
    else
        dPixels = m_dSize * 90.0;
    pFont->Attach(::CreateFontA((int)-(dPixels / 72.0), 0, 0, 0, m_bBold ? FW_SEMIBOLD : FW_NORMAL,
                              m_bItalic, m_bUnderline, FALSE, (BYTE)m_wCharSet, 0, 0, 0, 0,
                              m_strFace));
    return pFont;
}

void CHTMLFont::SetFace(LPCSTR pszFace)
{
    m_strFace = pszFace;
}

// ---------------------------------------------------------------------------------------------
// CHTMLDrawer: layout

void CHTMLDrawer::DeleteAtoms(CObArray* pAtoms)
{
    for (int i = 0; i < pAtoms->GetSize(); ++i)
    {
        CObject* pObject = pAtoms->GetAt(i);
        if (pObject)
            delete pObject;
    }
    pAtoms->RemoveAll();
}

int CHTMLDrawer::SetText(CDC* pDC, const CString& strText, CHTMLFont* pFont, LPCRECT prcView,
                         WORD wAlign)
{
    m_rcView.left = prcView->left;
    m_rcView.top = prcView->top;
    m_rcView.right = prcView->right;
    m_rcView.bottom = prcView->bottom;
    DeleteAtoms(&m_arrLines);
    m_arrLinks.RemoveAll();
    return Layout(pDC, strText, pFont, prcView, wAlign, &m_arrLines, &m_arrLinks);
}

int CHTMLDrawer::Layout(CDC* pDC, const CString& strText, CHTMLFont* pFont, LPCRECT prcView,
                        WORD wAlign, CObArray* pLines, CObArray* pLinks)
{
    CObArray arrWords;
    Tokenize(strText, pFont, &arrWords, wAlign);
    if (arrWords.GetSize() == 0)
        return 0;

    LayoutAtoms(pDC, &arrWords, pLines, prcView, pLinks);
    DeleteAtoms(&arrWords);

    int nBottom = 0;
    for (int i = 0; i < pLines->GetSize(); ++i)
    {
        CHTMLAtom* pAtom = (CHTMLAtom*)pLines->GetAt(i);
        if (pAtom->m_rc.bottom > nBottom)
            nBottom = pAtom->m_rc.bottom;
    }
    // Half of the space left below the text is added to the height; the atoms stay where
    // they are.
    int nHeight = prcView->bottom - prcView->top;
    int nMargin = 0;
    if (nBottom < nHeight)
        nMargin = (nHeight - nBottom) / 2;
    return nBottom + nMargin;
}

void CHTMLDrawer::Tokenize(const CString& strText, CHTMLFont* pFont, CObArray* pAtoms,
                           WORD wAlign)
{
    CString str(strText);
    CHTMLFont font(*pFont);
    CObArray arrFontStack;
    WORD wCurAlign = wAlign;
    bool bLineStart = true;
    CString strLink;

    str.Replace("<li>", BULLET);
    while (str.GetLength() > 0)
    {
        const unsigned char* pszText = (const unsigned char*)(LPCSTR)str;
        const unsigned char* pOpen = _mbschr(pszText, '<');
        if (!pOpen)
            break;
        int nOpen = (int)(pOpen - pszText);
        if (nOpen == -1 || nOpen < 0 || nOpen >= str.GetLength())
            break;
        const unsigned char* pClose = _mbschr(pszText + nOpen, '>');
        if (!pClose)
            break;
        int nClose = (int)(pClose - pszText);
        if (nClose == -1)
            break;

        if (AddAtom(pAtoms, str.Left(nOpen), font, wCurAlign, strLink))
            bLineStart = false;

        CString strTag = str.Mid(nOpen + 1, nClose - nOpen - 1);
        bool bBreak = false;
        ParseTag(&strTag, &font, &arrFontStack, &bBreak, &wCurAlign, wAlign, bLineStart,
                 &strLink);
        str = str.Mid(nClose + 1);
        if (bBreak)
        {
            AddAtom(pAtoms, CString("\r\n"), font, wCurAlign, strLink);
            bLineStart = true;
        }
    }
    if (str.GetLength() != 0)
        AddAtom(pAtoms, str, font, wCurAlign, strLink);

    DeleteAtoms(&arrFontStack);
}

void CHTMLDrawer::ParseTag(CString* pstrTag, CHTMLFont* pFont, CObArray* pFontStack,
                           bool* pbBreak, WORD* pwAlign, WORD wDefaultAlign, bool bLineStart,
                           CString* pstrLink)
{
    CString& strTag = *pstrTag;
    strTag.TrimLeft();
    strTag.TrimRight();
    const unsigned char* pszTag = (const unsigned char*)(LPCSTR)strTag;

    // Font styles
    if (!_mbsicmp(pszTag, (const unsigned char*)"b"))
    {
        pFont->m_bBold = true;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"strong"))
    {
        pFont->m_bBold = true;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/b"))
    {
        pFont->m_bBold = false;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/strong"))
    {
        pFont->m_bBold = false;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"i"))
    {
        pFont->m_bItalic = true;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/i"))
    {
        pFont->m_bItalic = false;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"em"))
    {
        pFont->m_bItalic = true;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/em"))
    {
        pFont->m_bItalic = false;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"u"))
    {
        pFont->m_bUnderline = true;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/u"))
    {
        pFont->m_bUnderline = false;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"br"))
    {
        *pbBreak = true;
        return;
    }

    // Paragraphs. Every tag that starts with "p" is a paragraph.
    if (!_mbsicmp((const unsigned char*)(LPCSTR)strTag.Left(1), (const unsigned char*)"p"))
    {
        if (!bLineStart)
            *pbBreak = true;
        if (strTag.GetLength() == 1)
            return;

        CStringArray arrNames;
        CStringArray arrValues;
        ParseAttributes(strTag.Mid(2), &arrNames, &arrValues);
        for (int i = 0; i < arrNames.GetSize(); ++i)
        {
            if (_mbsicmp((const unsigned char*)(LPCSTR)arrNames.GetAt(i),
                         (const unsigned char*)"align"))
                continue;
            CString strValue = arrValues.GetAt(i);
            const unsigned char* pszValue = (const unsigned char*)(LPCSTR)strValue;
            if (!_mbsicmp(pszValue, (const unsigned char*)"left"))
                *pwAlign = ALIGN_LEFT;
            else if (!_mbsicmp(pszValue, (const unsigned char*)"center"))
                *pwAlign = ALIGN_CENTER;
            else if (!_mbsicmp(pszValue, (const unsigned char*)"right"))
                *pwAlign = ALIGN_RIGHT;
        }
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/p"))
    {
        if (!bLineStart)
            *pbBreak = true;
        *pwAlign = wDefaultAlign;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"center"))
    {
        if (!bLineStart)
            *pbBreak = true;
        *pwAlign = ALIGN_CENTER;
        return;
    }
    if (!_mbsicmp(pszTag, (const unsigned char*)"/center"))
    {
        if (!bLineStart)
            *pbBreak = true;
        *pwAlign = wDefaultAlign;
        return;
    }

    // Links. Every tag that starts with "a" is a link.
    if (!_mbsicmp((const unsigned char*)(LPCSTR)strTag.Left(1), (const unsigned char*)"a"))
    {
        if (strTag.GetLength() == 1)
            return;

        CStringArray arrNames;
        CStringArray arrValues;
        ParseAttributes(strTag.Mid(2), &arrNames, &arrValues);
        for (int i = 0; i < arrNames.GetSize(); ++i)
        {
            if (!_mbsicmp((const unsigned char*)(LPCSTR)arrNames.GetAt(i),
                          (const unsigned char*)"href"))
                *pstrLink = arrValues.GetAt(i);
        }
        return;
    }
    if (!_mbsicmp((const unsigned char*)(LPCSTR)strTag.Left(2), (const unsigned char*)"/a"))
    {
        pstrLink->Empty();
        return;
    }

    // Fonts
    if (!_mbsicmp((const unsigned char*)(LPCSTR)strTag.Left(4), (const unsigned char*)"font"))
    {
        pFontStack->Add(new CHTMLFont(*pFont));

        CStringArray arrNames;
        CStringArray arrValues;
        ParseAttributes(strTag.Mid(4), &arrNames, &arrValues);
        for (int i = 0; i < arrNames.GetSize(); ++i)
        {
            CString strValue = arrValues.GetAt(i);
            if (strValue.IsEmpty())
                continue;
            CString strName = arrNames.GetAt(i);
            const unsigned char* pszName = (const unsigned char*)(LPCSTR)strName;
            if (!_mbsicmp(pszName, (const unsigned char*)"face"))
            {
                pFont->SetFace(strValue);
            }
            else if (!_mbsicmp(pszName, (const unsigned char*)"size"))
            {
                // A size level 1..7 or a step from the current one; the point size follows the
                // ratio of the levels' scales.
                int nOldLevel = pFont->m_nSizeLevel;
                int nNewLevel;
                if (strValue[0] == '+')
                {
                    CString strNumber = strValue.Mid(1);
                    nNewLevel = nOldLevel + ParseNumber((LPSTR)(LPCSTR)strNumber);
                }
                else if (strValue[0] == '-')
                {
                    CString strNumber = strValue.Mid(1);
                    nNewLevel = nOldLevel - ParseNumber((LPSTR)(LPCSTR)strNumber);
                }
                else
                {
                    nNewLevel = ParseNumber((LPSTR)(LPCSTR)strValue);
                }
                double dSize = pFont->m_dSize;
                pFont->m_nSizeLevel = nNewLevel;
                dSize = dSize / GetSizeScale(nOldLevel);
                pFont->m_dSize = GetSizeScale(nNewLevel) * dSize;
            }
            else if (!_mbsicmp(pszName, (const unsigned char*)"color"))
            {
                for (int n = 0; n < (int)_countof(COLOR_NAMES); ++n)
                {
                    if (!_mbsicmp((const unsigned char*)(LPCSTR)strValue,
                                  (const unsigned char*)COLOR_NAMES[n].pszName))
                    {
                        strValue = COLOR_NAMES[n].pszValue;
                        break;
                    }
                }
                // "#RRGGBB"; shorter values are padded with zeros in front. Anything else is
                // ignored.
                if (strValue[0] == '#')
                {
                    strValue = strValue.Mid(1);
                    if (strValue.GetLength() < 6)
                    {
                        CString strPadded;
                        strPadded.Format("%0*d%s", 6 - strValue.GetLength(), 0,
                                         (LPCSTR)strValue);
                        strValue = strPadded;
                    }
                    int nRed = ParseHex(strValue.Left(2));
                    int nGreen = ParseHex(strValue.Mid(2, 2));
                    int nBlue = ParseHex(strValue.Mid(4, 2));
                    pFont->m_crColor = RGB((BYTE)nRed, (BYTE)nGreen, (BYTE)nBlue);
                }
            }
        }
        return;
    }
    if (!_mbsicmp((const unsigned char*)(LPCSTR)strTag.Left(5), (const unsigned char*)"/font"))
    {
        if (pFontStack->GetSize() > 0)
        {
            CHTMLFont* pTop = (CHTMLFont*)pFontStack->GetAt(pFontStack->GetSize() - 1);
            *pFont = *pTop;
            if (pTop)
                delete pTop;
            pFontStack->SetSize(pFontStack->GetSize() - 1);
        }
    }
}

void CHTMLDrawer::ParseAttributes(CString strAttributes, CStringArray* pNames,
                                  CStringArray* pValues)
{
    CString& str = strAttributes;
    while (str.GetLength() > 0)
    {
        const unsigned char* pszText = (const unsigned char*)(LPCSTR)str;
        const unsigned char* pEqual = _mbschr(pszText, '=');
        if (!pEqual)
            break;
        int nEqual = (int)(pEqual - pszText);
        if (nEqual == -1)
            break;

        CString strName = str.Left(nEqual);
        strName.TrimLeft();
        strName.TrimRight();
        str = str.Mid(nEqual + 1);
        while (str[0] == ' ')
            str = str.Mid(1);

        CString strValue;
        if (str[0] == '"')
        {
            // Without the closing quote the value stays empty and the text is kept.
            if (str.GetLength() > 1)
            {
                pszText = (const unsigned char*)(LPCSTR)str;
                const unsigned char* pQuote = _mbschr(pszText + 1, '"');
                if (pQuote)
                {
                    int nQuote = (int)(pQuote - pszText);
                    if (nQuote != -1)
                    {
                        strValue = str.Mid(1, nQuote - 1);
                        str = str.Mid(nQuote + 1);
                    }
                }
            }
        }
        else
        {
            const unsigned char* pSpace = NULL;
            int nSpace = -1;
            if (str.GetLength() > 0)
            {
                pszText = (const unsigned char*)(LPCSTR)str;
                pSpace = _mbschr(pszText, ' ');
                if (pSpace)
                    nSpace = (int)(pSpace - pszText);
            }
            if (nSpace != -1)
            {
                strValue = str.Left(nSpace);
                str = str.Mid(nSpace + 1);
            }
            else
            {
                strValue = str;
                str.Empty();
            }
        }

        pNames->Add(strName);
        pValues->Add(strValue);
    }
}

int CHTMLDrawer::ParseHex(CString strHex)
{
    strHex.TrimRight();
    strHex.TrimLeft();
    int nValue = 0;
    int nPlace = 1;
    for (int i = strHex.GetLength() - 1; i >= 0; --i)
    {
        char c = strHex[i];
        if (c >= '0' && c <= '9')
            nValue += (c - '0') * nPlace;
        else if (c >= 'A' && c <= 'F')
            nValue += (c - 'A' + 10) * nPlace;
        else if (c >= 'a' && c <= 'f')
            nValue += (c - 'a' + 10) * nPlace;
        nPlace *= 16;
    }
    return nValue;
}

double CHTMLDrawer::GetSizeScale(int nLevel)
{
    switch (nLevel)
    {
    case 1:
        return 0.625;
    case 2:
        return 0.8;
    case 3:
        return 1.0;
    case 4:
        return 1.125;
    case 5:
        return 1.5;
    case 6:
        return 2.0;
    case 7:
        return 3.0;
    default:
        if (nLevel <= 7)
            return 1.0;
        return (double)nLevel / 7.0 * 3.0;
    }
}

bool CHTMLDrawer::AddAtom(CObArray* pAtoms, const CString& strText, const CHTMLFont& font,
                          WORD wAlign, const CString& strLink)
{
    if (strText.GetLength() == 0)
        return false;

    CString str(strText);
    while (str.GetLength() > 0)
    {
        const unsigned char* pszText = (const unsigned char*)(LPCSTR)str;
        const unsigned char* pAmp = _mbschr(pszText, '&');
        if (!pAmp)
            break;
        int nAmp = (int)(pAmp - pszText);
        if (nAmp == -1 || nAmp < 0 || nAmp >= str.GetLength())
            break;
        const unsigned char* pSemicolon = _mbschr(pAmp, ';');
        if (!pSemicolon)
            break;
        int nSemicolon = (int)(pSemicolon - pszText);
        if (nSemicolon == -1)
            break;

        // The text after the entity is appended again after the replacement, so an entity the
        // replacement forms ("&amp;lt;") is replaced on the next pass. Unknown entities are
        // dropped.
        CString strRest = str.Mid(nSemicolon + 1);
        CString strName = str.Mid(nAmp + 1, nSemicolon - nAmp - 1);
        str = str.Left(nAmp);
        const unsigned char* pszName = (const unsigned char*)(LPCSTR)strName;
        if (!_mbsicmp(pszName, (const unsigned char*)"quot"))
            str += '\'';    // BUG(LD-161): &quot; becomes an apostrophe
        else if (!_mbsicmp(pszName, (const unsigned char*)"lt"))
            str += '<';
        else if (!_mbsicmp(pszName, (const unsigned char*)"gt"))
            str += '>';
        else if (!_mbsicmp(pszName, (const unsigned char*)"amp"))
            str += '&';
        str.Append(strRest, strRest.GetLength());
    }

    CHTMLAtom* pAtom = new CHTMLAtom;
    pAtom->m_strText = (LPCSTR)str;
    pAtom->m_Font = font;
    pAtom->m_wAlign = wAlign;
    pAtom->m_strLink = (LPCSTR)strLink;
    pAtoms->Add(pAtom);
    return true;
}

void CHTMLDrawer::LayoutAtoms(CDC* pDC, CObArray* pWords, CObArray* pLines, LPCRECT prcView,
                              CObArray* pLinks)
{
    int x = prcView->left;
    int y = prcView->top;
    int nRight = prcView->right;
    CFont* pFont = NULL;
    CFont* pOldFont = NULL;
    int nFirst = 0;         // first atom of the current line in pLines
    int nBaseline = 0;
    int nLine = 0;

    for (int i = 0; i < pWords->GetSize(); ++i)
    {
        CHTMLAtom* pWord = (CHTMLAtom*)pWords->GetAt(i);

        // A line break ends the atom; the text after it becomes the next atom.
        bool bLineEnd = false;
        const unsigned char* pszText = (const unsigned char*)(LPCSTR)pWord->m_strText;
        const unsigned char* pBreak = _mbsstr(pszText, (const unsigned char*)"\r\n");
        if (pBreak)
        {
            int nBreak = (int)(pBreak - pszText);
            if (nBreak != -1)
            {
                CString strLeft = pWord->m_strText.Left(nBreak);
                CString strRest = pWord->m_strText.Mid(nBreak + 2);
                if (!strRest.IsEmpty())
                {
                    CHTMLAtom* pRest = new CHTMLAtom(*pWord);
                    pRest->m_strText = (LPCSTR)strRest;
                    pWords->InsertAt(i + 1, pRest, 1);
                }
                pWord->m_strText = (LPCSTR)strLeft;
                bLineEnd = true;
            }
        }

        if (pFont == NULL)
        {
            pFont = pWord->m_Font.CreateFont(pDC);
            pOldFont = pDC->SelectObject(pFont);
        }
        else
        {
            CFont* pNewFont = pWord->m_Font.CreateFont(pDC);
            pDC->SelectObject(pNewFont);
            delete pFont;
            pFont = pNewFont;
        }

        CString strRemain = pWord->m_strText;
        if (!strRemain.IsEmpty())
        {
            do
            {
                SIZE size;
                GetTextExtentPoint32A(pDC->m_hAttribDC, strRemain, strRemain.GetLength(), &size);
                CString strPart = strRemain;
                bool bWrapped = false;
                if (x + size.cx >= nRight)
                {
                    // Shortened until it fits or nothing is left.
                    bWrapped = true;
                    for (;;)
                    {
                        CutLastWord(&strPart);
                        SIZE sizePart;
                        GetTextExtentPoint32A(pDC->m_hAttribDC, strPart, strPart.GetLength(),
                                              &sizePart);
                        if (strPart.IsEmpty())
                            break;
                        if (x + sizePart.cx < nRight)
                            break;
                    }
                }

                if (strPart.IsEmpty() && nFirst == pLines->GetSize())
                {
                    // Nothing fits on an empty line: as many characters as fit, at least one.
                    char szFirst[2];
                    szFirst[0] = strRemain[0];
                    szFirst[1] = 0;
                    strPart = szFirst;
                    for (int n = 1; n < strRemain.GetLength(); ++n)
                    {
                        strPart += strRemain[n];
                        SIZE sizePart;
                        GetTextExtentPoint32A(pDC->m_hAttribDC, strPart, strPart.GetLength(),
                                              &sizePart);
                        if (x + sizePart.cx > nRight)
                        {
                            strPart = strPart.Left(strPart.GetLength() - 1);
                            break;
                        }
                    }
                }

                if (!strPart.IsEmpty())
                {
                    SIZE sizePart;
                    GetTextExtentPoint32A(pDC->m_hAttribDC, strPart, strPart.GetLength(),
                                          &sizePart);
                    int nBottom = y + sizePart.cy;
                    int nPartRight = sizePart.cx + x;
                    TEXTMETRICA tm;
                    GetTextMetricsA(pDC->m_hAttribDC, &tm);

                    CHTMLAtom* pAtom = new CHTMLAtom(*pWord);
                    pAtom->m_strText = (LPCSTR)strPart;
                    pAtom->m_rc.left = x;
                    pAtom->m_rc.top = y;
                    pAtom->m_rc.right = nPartRight;
                    pAtom->m_rc.bottom = nBottom;
                    pAtom->m_nLine = nLine;
                    pAtom->m_nAscent = tm.tmAscent;
                    pLines->Add(pAtom);
                    if (!pAtom->m_strLink.IsEmpty() && pLinks)
                        pLinks->Add(pAtom);

                    strRemain = strRemain.Mid(strPart.GetLength());
                    x = nPartRight;
                    // BUG(LD-160): compares the ascent but keeps the text height.
                    if (tm.tmAscent > nBaseline)
                        nBaseline = sizePart.cy;
                }

                if (bWrapped)
                {
                    // BUG(LD-160): nBaseline is not reset for the next line here.
                    OffsetAtoms(pLines, nBaseline, nFirst);
                    NewLine(pDC, pLines, &nFirst, &y, nLine);
                    x = prcView->left;
                    strRemain.TrimLeft();
                    ++nLine;
                }
            }
            while (!strRemain.IsEmpty());
        }

        if (bLineEnd)
        {
            OffsetAtoms(pLines, nBaseline, nFirst);
            nBaseline = 0;
            NewLine(pDC, pLines, &nFirst, &y, nLine);
            x = prcView->left;
            ++nLine;
        }
    }

    OffsetAtoms(pLines, nBaseline, nFirst);
    if (pOldFont)
        pDC->SelectObject(pOldFont);
    if (pFont)
        delete pFont;
}

void CHTMLDrawer::CutLastWord(CString* pstrText)
{
    CString& str = *pstrText;
    CString strOut;
    int nLength = str.GetLength();
    if (g_nLanguage == LANGUAGE_ENGLISH)
    {
        // Up to the last space before the last character; without a space, all but the last
        // character.
        int nSpace = -1;
        for (int i = 0; i < nLength; nLength = str.GetLength())
        {
            char c = str[i];
            if (c & 0x80)
            {
                if (i + 2 >= nLength)
                {
                    if (nSpace != -1)
                        strOut = str.Left(nSpace);
                    break;
                }
                strOut += c;
                ++i;
                strOut += str[i];
                ++i;
            }
            else
            {
                if (c == ' ')
                    nSpace = i;
                if (i + 1 >= nLength)
                {
                    if (nSpace != -1)
                        strOut = str.Left(nSpace);
                    break;
                }
                strOut += c;
                ++i;
            }
        }
    }
    else
    {
        // All but the last (single or double byte) character.
        for (int i = 0; i < nLength; nLength = str.GetLength())
        {
            char c = str[i];
            if (c & 0x80)
            {
                if (i + 2 >= nLength)
                    break;
                strOut += c;
                ++i;
                strOut += str[i];
                ++i;
            }
            else
            {
                if (i + 1 >= nLength)
                    break;
                strOut += c;
                ++i;
            }
        }
    }
    str = strOut;
}

void CHTMLDrawer::NewLine(CDC* pDC, CObArray* pLines, int* pnFirst, int* pnY, int nLine)
{
    if (*pnFirst == pLines->GetSize())
    {
        // An empty line is a space atom at x 0 in the default font.
        CString str(" ");
        SIZE size;
        GetTextExtentPoint32A(pDC->m_hAttribDC, str, str.GetLength(), &size);
        int nTop = *pnY;
        int nBottom = size.cy + nTop;
        CHTMLAtom* pAtom = new CHTMLAtom;
        pAtom->m_strText = (LPCSTR)str;
        pAtom->m_rc.left = 0;
        pAtom->m_rc.top = nTop;
        pAtom->m_rc.right = size.cx;
        pAtom->m_rc.bottom = nBottom;
        pAtom->m_nLine = nLine;
        pLines->Add(pAtom);
        *pnY = nBottom + 1;
        *pnFirst = (int)pLines->GetSize();
    }
    else
    {
        int nBottom = *pnY;
        for (int i = *pnFirst; i < pLines->GetSize(); ++i)
        {
            CHTMLAtom* pAtom = (CHTMLAtom*)pLines->GetAt(i);
            if (pAtom->m_rc.bottom > nBottom)
                nBottom = pAtom->m_rc.bottom;
        }
        *pnY = nBottom + 1;
        *pnFirst = (int)pLines->GetSize();
    }
}
