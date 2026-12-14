#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LList / LString / LWString

struct SNGFont;
struct SNGFontChar;

// CNGFontTexture (RTTI .?AVCNGFontTexture@@, vftable 0x00E17A4C, 1 slot = scalar deleting destructor
// 0x475A70; sizeof 0x6C -- the NIF text boards embed it at +0x0C). A laid-out line of text of the NIF
// font path, the twin of CGFontTexture (CGFontTexture.h) with one more field (+0x40, the wide
// background box): the glyphs of the text (acquired from the glyph cache of g_NGFontCharManager
// 0x0115E170) in a list, the wrap width / line spacing, the text extent, a colour and a style word per
// window state (normal / hover / selected / disabled) and the current colour / style. The style
// selects the face of the font (bold / italic) and the shadow of the glyph draw; changing it lays the
// text out again. DrawTextAt draws the glyphs (on an optional background box), RenderAtPosition draws
// a label centred on a screen position, Render highlights a glyph range (the IME conversion target).
class CNGFontTexture
{
public:
    // The style word bits (m_nStyle, m_adwMaskSlot).
    enum
    {
        STYLE_SHADOW = 0x01,   // the glyphs are drawn with a shadow (CNGFontCharManager::DrawScaledGlyph)
        STYLE_BOLD   = 0x02,   // the bold face of the font
        STYLE_ITALIC = 0x40    // the italic face of the font
    };
    // The slots of SetColorSlot / SetMaskSlot / AddMaskSlot / ClearMaskSlot / HasMaskInSlot / SelectState.
    enum
    {
        SLOT_NORMAL   = 0,     // also the current one (SetColorSlot)
        SLOT_HOVER    = 1,
        SLOT_SELECTED = 2,
        SLOT_DISABLED = 3,
        SLOT_CURRENT  = 4,     // the current colour / style only
        SLOT_ALL      = 5      // every state slot and the current one
    };
    // The extent of a text (MeasureText / UpdateTextExtent).
    struct SExtent16 { short cx; short cy; };

    // 0x4759D0: an empty glyph list, the defaults of ResetStyle(NULL).
    CNGFontTexture();
    // 0x475AD0: an empty glyph list, ResetStyle(pFont).
    explicit CNGFontTexture(SNGFont* pFont);
    // 0x475B30 (vtable slot 0 = scalar deleting destructor 0x475A70): the glyphs back to the glyph
    // cache; the list frees its nodes.
    virtual ~CNGFontTexture();

    // 0x475BB0: the defaults (scale 1, one line, no wrap, line spacing 5, every colour -1, no background,
    // small box, empty extent), the font pFont; with a font every style word 0 (and the text laid out
    // again), without one the style words cleared directly. Underline off.
    void ResetStyle(SNGFont* pFont);

    SNGFont* GetFont() const { return m_pFont; }
    // 0x475CC0 (dead in the original): the font of the following layouts.
    void SetFont(SNGFont* pFont) { m_pFont = pFont; }
    // 0x475D00 (dead in the original): the colour of the box drawn behind the text (0 = none).
    void SetBackColor(DWORD dwColor) { m_dwBackColor = dwColor; }
    // 0x475E40: the wrap width of the following layouts (-1 = no wrap); no layout is redone.
    void SetMaxWidth(int nWidth);
    // 0x475E60 (dead in the original): the pixels between two laid-out lines.
    void SetLineSpacing(int nSpacing) { m_nLineSpacing = nSpacing; }
    // 0x4773D0 (dead in the original): nonzero underlines the drawn glyphs.
    void SetUnderline(DWORD dwUnderline) { m_dwUnderline = dwUnderline; }
    int  GetLineCount() const { return m_nLineCount; }
    // 0x477740 (inlined accessor): the laid-out text size in pixels.
    short GetTextWidth() const  { return m_nTextWidth; }
    short GetTextHeight() const { return m_nTextHeight; }
    bool  HasText() const       { return !m_listGlyphs.empty(); }
    // 0x476230: the face height of the current style (the font's text metrics).
    int  GetFaceHeight();

    // 0x475CE0: every colour slot and the current colour to dwColor.
    void SetAllColorSlots(DWORD dwColor);
    // 0x475D10: the colour of slot nSlot (SLOT_NORMAL also sets the current one).
    void SetColorSlot(int nSlot, DWORD dwColor);
    // 0x477430 / 0x4774F0 / 0x477690: set / add / remove style bits of slot nSlot; a change of the
    // current style lays the text out again.
    void SetMaskSlot(int nSlot, DWORD dwMask);
    void AddMaskSlot(int nSlot, DWORD dwMask);
    void ClearMaskSlot(int nSlot, DWORD dwMask);
    // 0x4775B0: any of the bits dwMask set in slot nSlot (SLOT_ALL: in every state slot).
    bool HasMaskInSlot(int nSlot, DWORD dwMask) const;
    // 0x475DD0: the colour and style of state nState (0..3) become the current ones; another value
    // changes nothing. The text is laid out again when the style changed.
    void SelectState(int nState);

    // 0x475C20: drop the laid-out glyphs (each back to the glyph cache); the extent 0.
    void ClearGlyphs();
    // 0x476350: lay out pszText (nothing without a font).
    void SetText(const wchar_t* pszText);
    // 0x476960: lay out the narrow text strText (converted to wide). 1.
    char SetTextAnsi(const LString& strText);
    // 0x476170: lay the current text out again (after a style change).
    void RefreshText();
    // 0x476580: lay out pszText up to the wrap width: the first line only. Without bBreakAnywhere the
    // line ends after its last space. Returns where the next line starts, NULL when the whole text fitted.
    const wchar_t* LayoutText(const wchar_t* pszText, int bBreakAnywhere);
    // 0x476430: lay out pszText cut to nWidth pixels with "..." appended when it did not fit (with
    // bReplaceTail the last three laid-out characters make room for it). Returns where the cut text went
    // on (NULL when it fitted).
    const wchar_t* SetTruncatedText(const wchar_t* pszText, int nWidth, int nUnused, int bReplaceTail);
    // 0x477800: the laid-out text into *pOut.
    void GetText(LWString* pOut);
    // 0x477750: the laid-out text, converted to narrow, into *pOut.
    void GetTextAnsi(LString* pOut);

    // 0x4762A0: the extent of the glyph ch in the face of the style nStyle: the width in the high word,
    // the height in the low word (0 when the glyph cannot be made).
    DWORD MeasureGlyph(int nStyle, wchar_t ch);
    // 0x475E70: the position {cx, cy} after the first nGlyphs laid-out glyphs (wrapped at m_nMaxWidth,
    // char 10 breaks a line).
    SExtent16* MeasureText(SExtent16* pOut, int nGlyphs);
    // 0x476090: recount the lines and the text extent of the laid-out glyphs; *pOut = the width of the
    // last line and the text height.
    SExtent16* UpdateTextExtent(SExtent16* pOut);

    // 0x476C80: draw the laid-out text with its top-left at (x, y): the background box first (when it
    // has a colour), then every glyph in the current colour with the alpha byAlpha (underlined on demand).
    void DrawTextAt(int x, int y, BYTE byAlpha);
    // 0x476AF0: draw the glyphs nFirst..nLast-1 highlighted at (x, y) (the IME conversion target).
    void Render(int x, int y, int nFirst, int nLast);
    // 0x4771A0: draw the text as a label centred on the screen position *pScreen (alpha-blended, at its
    // depth, opaque), when there is text.
    void RenderAtPosition(const D3DXVECTOR3* pScreen);

public:
    SNGFont*                    m_pFont;           // +0x04 the font (an SNGFont of g_NGFontCharManager)
    BYTE                        m_by08;            // +0x08 4 after ResetStyle (never read)
    BYTE                        m_ab09[3];         // +0x09
    DWORD                       m_dwBackColor;     // +0x0C colour of the box behind the text (0 = none)
    DWORD                       m_dwDefaultColor;  // +0x10 the current colour
    DWORD                       m_adwColorSlot[4]; // +0x14 colour per state (normal, hover, selected, disabled)
    DWORD                       m_dw24;            // +0x24 not used
    int                         m_nLineCount;      // +0x28 laid-out lines
    int                         m_nMaxWidth;       // +0x2C wrap width (unsigned compare: -1 = no wrap)
    int                         m_nLineSpacing;    // +0x30 pixels between laid-out lines
    BYTE                        m_ab34[8];         // +0x34 not used
    float                       m_fScale;          // +0x3C glyph scale of DrawTextAt
    DWORD                       m_bWideBackBox;    // +0x40 nonzero: the background box reaches 8 / 6 pixels
                                                   //       beyond the text (the tooltip box), else 1
    LList<SNGFontChar*>::Type   m_listGlyphs;      // +0x44 the laid-out glyphs (NULL for a missing one)
    short                       m_nTextWidth;      // +0x50 laid-out text width
    short                       m_nTextHeight;     // +0x52 laid-out text height
    DWORD                       m_adwMaskSlot[4];  // +0x54 style word per state
    DWORD                       m_nStyle;          // +0x64 the current style word (STYLE_*)
    DWORD                       m_dwUnderline;     // +0x68 nonzero: underline the glyphs

private:
    CNGFontTexture(const CNGFontTexture&);              // not defined
    CNGFontTexture& operator=(const CNGFontTexture&);   // not defined
};
C_ASSERT(sizeof(CNGFontTexture) == (sizeof(void*) == 8 ? 128 : 0x6C));
C_ASSERT(offsetof(CNGFontTexture, m_pFont) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CNGFontTexture, m_dwBackColor) == (sizeof(void*) == 8 ? 20 : 0x0C));
C_ASSERT(offsetof(CNGFontTexture, m_dwDefaultColor) == (sizeof(void*) == 8 ? 24 : 0x10));
C_ASSERT(offsetof(CNGFontTexture, m_adwColorSlot) == (sizeof(void*) == 8 ? 28 : 0x14));
C_ASSERT(offsetof(CNGFontTexture, m_nLineCount) == (sizeof(void*) == 8 ? 48 : 0x28));
C_ASSERT(offsetof(CNGFontTexture, m_nMaxWidth) == (sizeof(void*) == 8 ? 52 : 0x2C));
C_ASSERT(offsetof(CNGFontTexture, m_nLineSpacing) == (sizeof(void*) == 8 ? 56 : 0x30));
C_ASSERT(offsetof(CNGFontTexture, m_fScale) == (sizeof(void*) == 8 ? 68 : 0x3C));
C_ASSERT(offsetof(CNGFontTexture, m_bWideBackBox) == (sizeof(void*) == 8 ? 72 : 0x40));
C_ASSERT(offsetof(CNGFontTexture, m_listGlyphs) == (sizeof(void*) == 8 ? 80 : 0x44));
C_ASSERT(offsetof(CNGFontTexture, m_nTextWidth) == (sizeof(void*) == 8 ? 96 : 0x50));
C_ASSERT(offsetof(CNGFontTexture, m_adwMaskSlot) == (sizeof(void*) == 8 ? 100 : 0x54));
C_ASSERT(offsetof(CNGFontTexture, m_nStyle) == (sizeof(void*) == 8 ? 116 : 0x64));
C_ASSERT(offsetof(CNGFontTexture, m_dwUnderline) == (sizeof(void*) == 8 ? 120 : 0x68));

// 0x475870 (colour in EAX; CNGFontTexture::DrawTextAt and CNIFEdit::Render: the underline and the caret):
// one pre-transformed line (x1, y1) - (x2, y2) at depth fZ in dwColor (the texture factor), untextured
// (stage 0 colour = the factor), through the render-state cache.
void DrawLine(DWORD dwColor, int nX1, int nY1, int nX2, int nY2, float fZ);
