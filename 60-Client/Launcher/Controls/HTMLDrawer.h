#pragma once

// The small HTML renderer of the notice window (CArticleWindow): the notice text is laid out
// into atoms (runs of text in one font, with their rectangle and line) and drawn from a line on.
// Atoms that are links also sit in a second array; the window highlights them under the mouse
// and opens their URL on a click.
//
// Layout (SetText): the text is cut at its tags into atoms (Tokenize; <b> <strong> <i> <em> <u>,
// <br>, <p align=...>, <center>, <a href=...>, <font face size color>, the entities &quot;
// &lt; &gt; &amp;, <li> as a bullet), then the atoms are broken into lines that fit the view
// (LayoutAtoms).

// Font of an atom (vftable 0x49659c: CObject's GetRuntimeClass and Serialize, 0x20 bytes). The
// font stack of the layout keeps them in a CObArray.
class CHTMLFont : public CObject
{
public:
    // 0x44fda0: face UIC_STT_FONTNAME, 6 points, size level 3, DEFAULT_CHARSET, black.
    CHTMLFont();
    // 0x44fe80
    CHTMLFont(const CHTMLFont& font);
    // 0x44fc40 (deleting 0x44fc70): the generated one.
    // 0x44ff00
    CHTMLFont& operator=(const CHTMLFont& font);

    // 0x44fce0: a new CFont of this font for pDC (the caller deletes it).
    CFont* CreateFont(CDC* pDC) const;
    // 0x44cea0
    void SetFace(LPCSTR pszFace);

protected:
    // 0x44fc90: copies every member.
    void Copy(const CHTMLFont& font);

public:
    CString     m_strFace;          // +4
    double      m_dSize;            // +8   points
    bool        m_bBold;            // +10
    bool        m_bItalic;          // +11
    bool        m_bUnderline;       // +12
    WORD        m_wCharSet;         // +14
    COLORREF    m_crColor;          // +18
    int         m_nSizeLevel;       // +1C  HTML font size 1..7 (<font size>)
};

C_ASSERT(FIELD_OFFSET(CHTMLFont, m_dSize) == 0x08);
C_ASSERT(FIELD_OFFSET(CHTMLFont, m_wCharSet) == 0x14);
C_ASSERT(FIELD_OFFSET(CHTMLFont, m_crColor) == 0x18);
C_ASSERT(FIELD_OFFSET(CHTMLFont, m_nSizeLevel) == 0x1C);
C_ASSERT(sizeof(CHTMLFont) == 0x20);

// One run of text (vftable 0x4959bc: CObject's GetRuntimeClass and Serialize; 0x50 bytes, the
// size the layout allocates).
class CHTMLAtom : public CObject
{
public:
    // 0x44b750. The rectangle is left uninitialised.
    CHTMLAtom();
    // 0x44b960
    CHTMLAtom(const CHTMLAtom& atom);
    // 0x44b800 (deleting 0x44b8a0): the generated one.

    CString     m_strText;          // +4
    CHTMLFont   m_Font;             // +8
    CRect       m_rc;               // +28  in the layout's coordinates
    int         m_nAscent;          // +38  font ascent (OffsetAtoms aligns the line to it)
    WORD        m_wAlign;           // +3C  0 left, 1 center, 2 right (<p align>, <center>);
                                    //      kept, not used by the layout
    int         m_nLine;            // +40
    CString     m_strLink;          // +44  URL of a link atom
    bool        m_bHover;           // +48  link under the mouse
};

C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_Font) == 0x08);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_rc) == 0x28);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_nLine) == 0x40);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_nAscent) == 0x38);
C_ASSERT(FIELD_OFFSET(CHTMLAtom, m_bHover) == 0x48);
C_ASSERT(sizeof(CHTMLAtom) == 0x50);

// The renderer (vftable 0x4959cc, 0x3C bytes), a member of CArticleWindow.
class CHTMLDrawer
{
public:
    // 0x44bc30
    CHTMLDrawer();
    // 0x44ba80 (deleting 0x44bc90): deletes the atoms of m_arrLines.
    virtual ~CHTMLDrawer();

    // 0x44fb10: lays strText out in prcView with pFont as the base font and wAlign as the
    // default alignment. Returns Layout's height.
    int SetText(CDC* pDC, const CString& strText, CHTMLFont* pFont, LPCRECT prcView, WORD wAlign);

    // 0x44c120: the atoms of m_arrLines from nLine on, links under the mouse in crHover (and
    // underlined when bUnderline).
    void Draw(CDC* pDC, int nLine, COLORREF crHover, bool bUnderline);
    // 0x44be10: rectangle of the atom of line nLine.
    bool GetLineRect(int nLine, LPRECT prc);
    // 0x44bd10: the link atom under *ppt (*ppAtom is the last one tested).
    bool GetLinkAt(const POINT* ppt, CHTMLAtom** ppAtom);
    // 0x44bda0: marks pAtom (NULL: none) as the hovered link; the rectangles of the links that
    // changed are added to *prcDirty. True when one changed.
    bool SetHover(CHTMLAtom* pAtom, LPRECT prcDirty);

    // 0x44bb00: pszText as a decimal number when it is nothing else (spaces and tabs around
    // allowed), else 0.
    static int ParseNumber(char* pszText);
    // 0x44bcb0: moves the atoms from nFirst on down by nBaseline - their ascent.
    static void OffsetAtoms(CObArray* pAtoms, int nBaseline, int nFirst);
    // 0x44fbf0: deletes the objects of pAtoms (atoms or fonts) and empties it.
    static void DeleteAtoms(CObArray* pAtoms);

protected:
    // Layout. The original's functions are free (__cdecl) functions; they are static members
    // here.

    // 0x44f9f0: Tokenize, then LayoutAtoms into pLines / pLinks. Returns the bottom of the
    // lowest atom plus half the space left below it in prcView (0 when the text has no atom).
    static int Layout(CDC* pDC, const CString& strText, CHTMLFont* pFont, LPCRECT prcView,
                      WORD wAlign, CObArray* pLines, CObArray* pLinks);
    // 0x44ee00: the atoms of strText (one per run between tags, "\n" atoms for the line
    // breaks), in the fonts the tags give.
    static void Tokenize(const CString& strText, CHTMLFont* pFont, CObArray* pAtoms, WORD wAlign);
    // 0x44cee0: applies the tag strTag (trimmed in place): font changes to *pFont (<font> pushes
    // a copy on pFontStack, </font> pops it), *pbBreak for a line break, *pwAlign, *pstrLink.
    static void ParseTag(CString* pstrTag, CHTMLFont* pFont, CObArray* pFontStack, bool* pbBreak,
                         WORD* pwAlign, WORD wDefaultAlign, bool bLineStart, CString* pstrLink);
    // 0x44c5f0: the name=value pairs of strAttributes (values in double quotes or up to a space).
    static void ParseAttributes(CString strAttributes, CStringArray* pNames,
                                CStringArray* pValues);
    // 0x44cd50: strHex (trimmed) as a hexadecimal number; other characters count as 0 digits.
    static int ParseHex(CString strHex);
    // 0x44fb70: scale of the HTML font size nLevel (3 is 1.0).
    static double GetSizeScale(int nLevel);
    // 0x44e8d0: an atom of strText with its entities replaced, unless strText is empty. True when
    // an atom was added.
    static bool AddAtom(CObArray* pAtoms, const CString& strText, const CHTMLFont& font,
                        WORD wAlign, const CString& strLink);
    // 0x44f1c0: breaks the atoms of pWords into lines of prcView's width (pWords gets the parts
    // of atoms that hold a line break); the placed atoms go to pLines, the links also to pLinks.
    static void LayoutAtoms(CDC* pDC, CObArray* pWords, CObArray* pLines, LPCRECT prcView,
                            CObArray* pLinks);
    // 0x44cac0: strText without its last character, or for English up to its last space.
    static void CutLastWord(CString* pstrText);
    // 0x44ec70: ends the line that starts at atom *pnFirst: *pnY goes below it (an empty line
    // gets a space atom), *pnFirst to the end of pLines.
    static void NewLine(CDC* pDC, CObArray* pLines, int* pnFirst, int* pnY, int nLine);

    // 0x44bee0
    void DrawAtoms(CDC* pDC, int nLine, CObArray* pAtoms, COLORREF crHover, bool bUnderline);

public:
    CRect       m_rcView;           // +4   set by SetText
    CObArray    m_arrLines;         // +14  all atoms (owned)
    CObArray    m_arrLinks;         // +28  the link atoms
};

C_ASSERT(FIELD_OFFSET(CHTMLDrawer, m_arrLines) == 0x14);
C_ASSERT(FIELD_OFFSET(CHTMLDrawer, m_arrLinks) == 0x28);
C_ASSERT(sizeof(CHTMLDrawer) == 0x3C);
