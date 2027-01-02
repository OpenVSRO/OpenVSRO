#include "CNGFontTexture.h"
#include "client/renderer/GfxBuffer.h"
#include "CNGFontCharManager.h"   // g_NGFontCharManager (0x0115E170): the glyph cache, SNGFont, SNGFontChar
#include "CRStateMgr.h"           // g_RStateMgr (0x01112428): the render-state cache and the device
#include "ISNGDynVB.h"            // the dynamic vertex-buffer ring g_pFontDynVB_EECD74
#include "StringConvert.h"        // MultiToWide / WideToMulti (sriflib copies 0x497B80 / 0x497D50)

namespace
{
    const DWORD kFontFVF      = D3DFVF_XYZRHW | D3DFVF_TEX1;   // 0x104
    const wchar_t kEllipsis[] = L"...";

    // The face of the style word: bold before italic, else the regular one (the original inlines this
    // into every layout through HasMaskInSlot(SLOT_CURRENT, ...)).
    BYTE FaceOf(DWORD dwStyle)
    {
        if ( dwStyle & CNGFontTexture::STYLE_BOLD )
            return SNGFont::STYLE_BOLD;
        return (dwStyle & CNGFontTexture::STYLE_ITALIC) ? SNGFont::STYLE_ITALIC : SNGFont::STYLE_REGULAR;
    }

    // The glyph cache key: the character in the low word, the face in byte 2, the font's first word
    // (its registration index) in byte 3.
    SNGFontChar* AcquireGlyph(SNGFont* pFont, wchar_t ch)
    {
        const DWORD dwKey = (WORD)ch | ((((DWORD)pFont->height << 8) | pFont->curStyle) << 16);
        return g_NGFontCharManager.m_cache.Acquire(&dwKey);
    }

    void ReleaseGlyph(SNGFontChar* pGlyph)
    {
        const DWORD dwKey = pGlyph->dwChar;
        g_NGFontCharManager.m_cache.Release(&dwKey);
    }

    // The glyph metrics are signed words.
    int     GlyphWidth(const SNGFontChar* pGlyph)  { return (short)pGlyph->wAdvance; }
    int     GlyphOrigin(const SNGFontChar* pGlyph) { return (short)pGlyph->wOriginX; }
    wchar_t GlyphChar(const SNGFontChar* pGlyph)   { return (wchar_t)LOWORD(pGlyph->dwChar); }
}

// 0x4759D0 (the defaults are stored inline, as ResetStyle(NULL))
CNGFontTexture::CNGFontTexture()
{
    ResetStyle(NULL);
}

// 0x475AD0
CNGFontTexture::CNGFontTexture(SNGFont* pFont)
{
    ResetStyle(pFont);
}

// 0x475B30 (the glyph list is released by its own destructor)
CNGFontTexture::~CNGFontTexture()
{
    ClearGlyphs();
}

// 0x475BB0
void CNGFontTexture::ResetStyle(SNGFont* pFont)
{
    m_fScale = 1.0f;
    m_nLineCount = 1;
    m_nMaxWidth = -1;
    m_nLineSpacing = 5;
    m_by08 = 4;
    m_dwDefaultColor = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_NORMAL] = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_HOVER] = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_SELECTED] = 0xFFFFFFFF;
    m_adwColorSlot[SLOT_DISABLED] = 0xFFFFFFFF;
    m_dwBackColor = 0;
    m_bWideBackBox = 0;
    m_nTextWidth = 0;
    m_nTextHeight = 0;
    m_pFont = pFont;
    if ( pFont )
    {
        SetMaskSlot(SLOT_ALL, 0);
    }
    else
    {
        m_nStyle = 0;
        m_adwMaskSlot[SLOT_NORMAL] = 0;
        m_adwMaskSlot[SLOT_HOVER] = 0;
        m_adwMaskSlot[SLOT_SELECTED] = 0;
        m_adwMaskSlot[SLOT_DISABLED] = 0;
    }
    m_dwUnderline = 0;
}

// 0x475E40
void CNGFontTexture::SetMaxWidth(int nWidth)
{
    m_nMaxWidth = nWidth;
}

// 0x476230
int CNGFontTexture::GetFaceHeight()
{
    m_pFont->curStyle = FaceOf(m_nStyle);
    return m_pFont->tm[m_pFont->curStyle].tmHeight;
}

// 0x475CE0
void CNGFontTexture::SetAllColorSlots(DWORD dwColor)
{
    m_adwColorSlot[SLOT_NORMAL] = dwColor;
    m_adwColorSlot[SLOT_HOVER] = dwColor;
    m_adwColorSlot[SLOT_SELECTED] = dwColor;
    m_adwColorSlot[SLOT_DISABLED] = dwColor;
    m_dwDefaultColor = dwColor;
}

// 0x475D10
void CNGFontTexture::SetColorSlot(int nSlot, DWORD dwColor)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
        m_adwColorSlot[SLOT_NORMAL] = dwColor;
        m_dwDefaultColor = dwColor;
        break;
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwColorSlot[(BYTE)nSlot] = dwColor;
        break;
    case SLOT_CURRENT:
        m_dwDefaultColor = dwColor;
        break;
    case SLOT_ALL:
        SetColorSlot(SLOT_NORMAL, dwColor);
        SetColorSlot(SLOT_HOVER, dwColor);
        SetColorSlot(SLOT_SELECTED, dwColor);
        SetColorSlot(SLOT_DISABLED, dwColor);
        break;
    }
}

// 0x477430
void CNGFontTexture::SetMaskSlot(int nSlot, DWORD dwMask)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwMaskSlot[(BYTE)nSlot] = dwMask;
        break;
    case SLOT_CURRENT:
        m_nStyle = dwMask;
        RefreshText();
        break;
    case SLOT_ALL:
        m_nStyle = dwMask;
        SetMaskSlot(SLOT_NORMAL, dwMask);
        SetMaskSlot(SLOT_HOVER, dwMask);
        SetMaskSlot(SLOT_SELECTED, dwMask);
        SetMaskSlot(SLOT_DISABLED, dwMask);
        RefreshText();
        break;
    }
}

// 0x4774F0
void CNGFontTexture::AddMaskSlot(int nSlot, DWORD dwMask)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwMaskSlot[(BYTE)nSlot] |= dwMask;
        break;
    case SLOT_CURRENT:
        m_nStyle |= dwMask;
        RefreshText();
        break;
    case SLOT_ALL:
        AddMaskSlot(SLOT_NORMAL, dwMask);
        AddMaskSlot(SLOT_HOVER, dwMask);
        AddMaskSlot(SLOT_SELECTED, dwMask);
        AddMaskSlot(SLOT_DISABLED, dwMask);
        m_nStyle |= dwMask;
        RefreshText();
        break;
    }
}

// 0x477690
void CNGFontTexture::ClearMaskSlot(int nSlot, DWORD dwMask)
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_adwMaskSlot[(BYTE)nSlot] &= ~dwMask;
        break;
    case SLOT_CURRENT:   // not in the original (the call did nothing)
        m_nStyle &= ~dwMask;
        RefreshText();
        break;
    case SLOT_ALL:
        ClearMaskSlot(SLOT_NORMAL, dwMask);
        ClearMaskSlot(SLOT_HOVER, dwMask);
        ClearMaskSlot(SLOT_SELECTED, dwMask);
        ClearMaskSlot(SLOT_DISABLED, dwMask);
        m_nStyle &= ~dwMask;
        RefreshText();
        break;
    }
}

// 0x4775B0
bool CNGFontTexture::HasMaskInSlot(int nSlot, DWORD dwMask) const
{
    switch ( (BYTE)nSlot )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        return (dwMask & m_adwMaskSlot[(BYTE)nSlot]) != 0;
    case SLOT_CURRENT:
        return (dwMask & m_nStyle) != 0;
    case SLOT_ALL:
        return HasMaskInSlot(SLOT_NORMAL, dwMask) && HasMaskInSlot(SLOT_HOVER, dwMask)
            && HasMaskInSlot(SLOT_SELECTED, dwMask) && HasMaskInSlot(SLOT_DISABLED, dwMask);
    default:
        return false;
    }
}

// 0x475DD0
void CNGFontTexture::SelectState(int nState)
{
    DWORD dwStyle;
    switch ( (BYTE)nState )
    {
    case SLOT_NORMAL:
    case SLOT_HOVER:
    case SLOT_SELECTED:
    case SLOT_DISABLED:
        m_dwDefaultColor = m_adwColorSlot[(BYTE)nState];
        dwStyle = m_adwMaskSlot[(BYTE)nState];
        break;
    default:
        // An unknown state changes nothing (the original takes the state number as the style).
        return;
    }
    if ( m_nStyle != dwStyle )
    {
        m_nStyle = dwStyle;
        RefreshText();
    }
}

// 0x475C20
void CNGFontTexture::ClearGlyphs()
{
    m_nTextHeight = 0;
    m_nTextWidth = 0;
    for ( LList<SNGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        if ( *it )
            ReleaseGlyph(*it);
    }
    m_listGlyphs.clear();
}

// 0x476350
void CNGFontTexture::SetText(const wchar_t* pszText)
{
    ClearGlyphs();
    SNGFont* pFont = m_pFont;
    if ( !pFont )
        return;
    pFont->curStyle = FaceOf(m_nStyle);
    for ( const wchar_t* p = pszText; *p; ++p )
        m_listGlyphs.push_back(AcquireGlyph(pFont, *p));

    SExtent16 extent;
    UpdateTextExtent(&extent);
}

// 0x476960
char CNGFontTexture::SetTextAnsi(const LString& strText)
{
    LWString strWide;
    MultiToWide(strText.c_str(), &strWide);
    SetText(strWide.c_str());
    return 1;
}

// 0x476170
void CNGFontTexture::RefreshText()
{
    LWString strText;
    GetText(&strText);
    SetText(strText.c_str());
}

// 0x477800
void CNGFontTexture::GetText(LWString* pOut)
{
    pOut->clear();
    // A character without a glyph (NULL) is skipped, as in the other walks (the original reads
    // through it).
    for ( LList<SNGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        if ( *it )
            pOut->append(1, GlyphChar(*it));
    }
}

// 0x477750
void CNGFontTexture::GetTextAnsi(LString* pOut)
{
    LWString strText;
    GetText(&strText);
    WideToMulti(strText.c_str(), pOut);
}

// 0x476580
const wchar_t* CNGFontTexture::LayoutText(const wchar_t* pszText, int bBreakAnywhere)
{
    ClearGlyphs();
    SNGFont* pFont = m_pFont;
    pFont->curStyle = FaceOf(m_nStyle);

    LList<SNGFontChar*>::Type::iterator itLastSpace = m_listGlyphs.end();
    const wchar_t* pszAfterSpace = NULL;
    const wchar_t* pszNext = pszText;
    unsigned int nLineWidth = 0;
    for ( wchar_t ch = *pszText; ch; ch = *pszNext )
    {
        SNGFontChar* pGlyph = AcquireGlyph(pFont, ch);
        if ( pGlyph )
        {
            const unsigned int nNewWidth = GlyphWidth(pGlyph) + GlyphOrigin(pGlyph) + nLineWidth;
            // The first glyph of the line always goes in.
            if ( (unsigned int)m_nMaxWidth < nNewWidth && nNewWidth != (unsigned int)GlyphWidth(pGlyph) )
            {
                ReleaseGlyph(pGlyph);
                if ( !bBreakAnywhere )
                {
                    // Back to the last space: the glyphs after it go to the next line.
                    if ( itLastSpace != m_listGlyphs.end() )
                    {
                        LList<SNGFontChar*>::Type::iterator it = itLastSpace;
                        for ( ++it; it != m_listGlyphs.end(); )
                        {
                            ReleaseGlyph(*it);
                            it = m_listGlyphs.erase(it);
                        }
                    }
                    if ( pszAfterSpace )
                        pszNext = pszAfterSpace;
                }
                break;
            }
            nLineWidth = nNewWidth;
        }
        m_listGlyphs.push_back(pGlyph);
        ++pszNext;
        if ( !bBreakAnywhere && ch == L' ' )
        {
            itLastSpace = --m_listGlyphs.end();
            pszAfterSpace = pszNext;
        }
    }

    SExtent16 extent;
    UpdateTextExtent(&extent);
    return *pszNext ? pszNext : NULL;
}

// 0x476430
const wchar_t* CNGFontTexture::SetTruncatedText(const wchar_t* pszText, int nWidth, int /*nUnused*/,
                                                int bReplaceTail)
{
    LWString strText;
    const int nSavedWidth = m_nMaxWidth;
    m_nMaxWidth = nWidth;
    const wchar_t* pszRest = LayoutText(pszText, 1);
    GetText(&strText);
    if ( pszRest )
    {
        if ( bReplaceTail )
            strText = strText.substr(0, strText.size() - 3);   // a text under 3 characters stays whole
        strText.append(kEllipsis, 3);
    }
    m_nMaxWidth = nSavedWidth;
    LayoutText(strText.c_str(), 1);
    return pszRest;
}

// 0x4762A0
DWORD CNGFontTexture::MeasureGlyph(int nStyle, wchar_t ch)
{
    SNGFont* pFont = m_pFont;
    pFont->curStyle = FaceOf((BYTE)nStyle);
    SNGFontChar* pGlyph = AcquireGlyph(pFont, ch);
    if ( !pGlyph )
        return 0;
    const DWORD dwExtent = ((DWORD)GlyphWidth(pGlyph) << 16) | (DWORD)pGlyph->tex.GetSlotHeight();
    ReleaseGlyph(pGlyph);
    return dwExtent;
}

// 0x475E70
CNGFontTexture::SExtent16* CNGFontTexture::MeasureText(SExtent16* pOut, int nGlyphs)
{
    pOut->cx = 0;
    pOut->cy = 0;
    const int nLineHeight = m_pFont->pointSize;
    unsigned int nLineWidth = 0;
    int nIndex = 0;
    for ( LList<SNGFontChar*>::Type::iterator it = m_listGlyphs.begin();
          it != m_listGlyphs.end() && nIndex < nGlyphs; ++it, ++nIndex )
    {
        const SNGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        nLineWidth += GlyphWidth(pGlyph) + GlyphOrigin(pGlyph);
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            nLineWidth = GlyphWidth(pGlyph);
            pOut->cy += (short)(nLineHeight + m_nLineSpacing);
            pOut->cx = 0;
        }
        if ( GlyphChar(pGlyph) == L'\n' )
        {
            nLineWidth = 0;
            pOut->cy += (short)(nLineHeight + m_nLineSpacing);
            pOut->cx = 0;
        }
        else
        {
            pOut->cx += GlyphOrigin(pGlyph) + GlyphWidth(pGlyph);
        }
    }
    return pOut;
}

// 0x476090
CNGFontTexture::SExtent16* CNGFontTexture::UpdateTextExtent(SExtent16* pOut)
{
    m_nLineCount = 1;
    m_nTextWidth = 0;
    const short nLineHeight = (short)m_pFont->pointSize;
    m_nTextHeight = m_listGlyphs.empty() ? 0 : (short)(nLineHeight + m_nLineSpacing);

    unsigned int nLineWidth = 0;
    for ( LList<SNGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        const SNGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        nLineWidth += GlyphWidth(pGlyph) + GlyphOrigin(pGlyph);
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            ++m_nLineCount;
            nLineWidth = GlyphWidth(pGlyph);
            m_nTextHeight += (short)(nLineHeight + m_nLineSpacing);
        }
        if ( GlyphChar(pGlyph) == L'\n' )
        {
            ++m_nLineCount;
            nLineWidth = 0;
            m_nTextHeight += (short)(nLineHeight + m_nLineSpacing);
        }
        if ( m_nTextWidth <= (int)nLineWidth )
            m_nTextWidth = (short)nLineWidth;
    }
    pOut->cx = (short)nLineWidth;
    pOut->cy = m_nTextHeight;
    return pOut;
}

// 0x476C80
void CNGFontTexture::DrawTextAt(int x, int y, BYTE byAlpha)
{
    const float fLeft = (float)x - 0.5f;
    float fX = fLeft;
    float fY = (float)y - 0.5f;

    DWORD dwFog;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &dwFog);
    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);

    const DWORD dwColor = ((DWORD)byAlpha << 24) | (m_dwDefaultColor & 0x00FFFFFF);
    SNGFontVertex* aQuad = g_NGFontCharManager.m_quad;

    // The background box, 1 pixel (the tooltip box: 8 / 6 pixels) around the text.
    if ( m_dwBackColor && m_nTextWidth > 0 )
    {
        g_RStateMgr.SetFVF(kFontFVF);
        const float fPadX = m_bWideBackBox ? 8.0f : 1.0f;
        const float fPadY = m_bWideBackBox ? 6.0f : 1.0f;
        const float fRight = fLeft + m_nTextWidth + fPadX;
        const float fBottom = m_nTextHeight + fY + fPadY;
        const float fBoxLeft = fLeft - fPadX;
        const float fBoxTop = fY - fPadY;
        aQuad[0].x = fBoxLeft;
        aQuad[0].y = fBoxTop;
        aQuad[1].x = fRight;
        aQuad[1].y = fBoxTop;
        aQuad[2].x = fRight;
        aQuad[2].y = fBottom;
        aQuad[3].x = fBoxLeft;
        aQuad[3].y = fBottom;
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, m_dwBackColor);
        int nBaseVertex;
        if ( g_pFontDynVB_EECD74->vtbl->AppendVertices(g_pFontDynVB_EECD74, aQuad, 4 * sizeof(SNGFontVertex),
                                                       &nBaseVertex) )
        {
            GfxVertexBuffer* pBuffer = g_pFontDynVB_EECD74->vtbl->GetVertexBuffer(g_pFontDynVB_EECD74);
            g_RStateMgr.SetStreamSource(0, pBuffer, 0, sizeof(SNGFontVertex));
            g_RStateMgr.DrawPrimitive(D3DPT_TRIANGLEFAN, nBaseVertex, 2);
        }
    }

    // The glyphs, wrapped as laid out.
    const int nLineHeight = m_pFont->pointSize;
    unsigned int nLineWidth = 0;
    for ( LList<SNGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it )
    {
        SNGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        const float fWidth = (float)GlyphWidth(pGlyph) * m_fScale;
        const int nOrigin = GlyphOrigin(pGlyph);
        nLineWidth += (unsigned int)(__int64)fWidth + nOrigin;
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            nLineWidth = (unsigned int)(__int64)fWidth;
            fX = fLeft;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        if ( GlyphChar(pGlyph) == L'\n' )
        {
            fX = fLeft;
            nLineWidth = 0;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        else
        {
            const float fGlyphX = (float)nOrigin + fX;
            g_NGFontCharManager.DrawScaledGlyph(dwColor, pGlyph, fGlyphX, fY, m_nStyle & STYLE_SHADOW, m_fScale);
            if ( m_dwUnderline )
            {
                const int nLineY = (int)(((float)nLineHeight + fY + (float)(unsigned int)m_nLineSpacing) * m_fScale);
                DrawLine(dwColor, (int)(fGlyphX * m_fScale), nLineY, (int)((fWidth + fGlyphX) * m_fScale), nLineY,
                         aQuad[0].z);
                g_RStateMgr.SetFVF(kFontFVF);
            }
            fX = fWidth + fGlyphX;
        }
    }

    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
}

// 0x476AF0
void CNGFontTexture::Render(int x, int y, int nFirst, int nLast)
{
    const float fLeft = (float)x - 0.5f;
    float fX = fLeft;
    float fY = (float)y - 0.5f;

    DWORD dwFog;
    g_RStateMgr.GetRenderState(D3DRS_FOGENABLE, &dwFog);
    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);

    const int nLineHeight = m_pFont->pointSize;
    int nIndex = 0;
    unsigned int nLineWidth = 0;
    for ( LList<SNGFontChar*>::Type::iterator it = m_listGlyphs.begin(); it != m_listGlyphs.end(); ++it, ++nIndex )
    {
        SNGFontChar* pGlyph = *it;
        if ( !pGlyph )
            continue;
        nLineWidth += GlyphWidth(pGlyph) + GlyphOrigin(pGlyph);
        if ( nLineWidth > (unsigned int)m_nMaxWidth )
        {
            fX = fLeft;
            nLineWidth = GlyphWidth(pGlyph);
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        if ( GlyphChar(pGlyph) == L'\n' )
        {
            fX = fLeft;
            nLineWidth = 0;
            fY = (float)(unsigned int)(nLineHeight + m_nLineSpacing) + fY;
        }
        else
        {
            if ( nFirst <= nIndex && nIndex < nLast )
                g_NGFontCharManager.DrawGlyphQuad(pGlyph, fX, fY, (float)GlyphWidth(pGlyph));
            fX = (float)GlyphWidth(pGlyph) + fX;
        }
    }

    if ( dwFog )
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, TRUE);
}

// 0x4771A0
void CNGFontTexture::RenderAtPosition(const D3DXVECTOR3* pScreen)
{
    if ( m_listGlyphs.empty() )
        return;

    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    for ( int i = 0; i < 4; ++i )
        g_NGFontCharManager.m_quad[i].z = pScreen->z;
    DrawTextAt((int)(pScreen->x - (float)(m_nTextWidth / 2)), (int)(pScreen->y - (float)(m_nTextHeight / 2)),
               0xFF);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
}

// 0x475870
void DrawLine(DWORD dwColor, int nX1, int nY1, int nX2, int nY2, float fZ)
{
    // Two D3DFVF_XYZRHW vertices (rhw 0.1).
    struct SLineVertex
    {
        float x, y, z, rhw;
    };
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    const SLineVertex aVertices[2] =
    {
        { (float)nX1, (float)nY1, fZ, 0.1f },
        { (float)nX2, (float)nY2, fZ, 0.1f },
    };
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_LINELIST, 1, aVertices, sizeof(SLineVertex));
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}
