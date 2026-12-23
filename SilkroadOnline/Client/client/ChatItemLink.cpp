// Not in the original: see ChatItemLink.h.
#include "ChatItemLink.h"
#include "CSOItem.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFChatViewer.h"
#include "CIFWholeChat.h"
#include "CIFTextBox.h"
#include "CIFEdit.h"
#include "CIFHelperBubbleWindow.h"
#include "CGFontTexture.h"
#include "CNGFontCharManager.h"                 // SNGFont (the board's font, its text extent)
#include "CControler.h"                         // g_pControler (the mouse position)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"
#include "StringConvert.h"                      // WideToMulti
#include "TypeID.h"                             // STypeID
#include "Data/RefShopLookups.h"                // SItemRecord
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, RestoreTextureAlphaModes
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>
#include <algorithm>
#include <vector>

SGWndRuntimeClass g_CIFChatLinkSlotRuntimeClass("CIFChatLinkSlot", CIFChatLinkSlot::CreateObject,
                                                CIFChatLinkSlot::DestroyObject, &g_CIFSlotWithHelpRuntimeClass,
                                                sizeof(CIFChatLinkSlot), 0);
SGWndRuntimeClass g_CIFChatLinkDecorRuntimeClass("CIFChatLinkDecor", CIFChatLinkDecor::CreateObject,
                                                 CIFChatLinkDecor::DestroyObject, &g_CIFStaticRuntimeClass,
                                                 sizeof(CIFChatLinkDecor), 0);

namespace
{
    const int   CONTROL_LINK_SLOT   = 9700;     // children of the chat window
    const int   CONTROL_LINK_DECOR  = 9701;
    const int   WND_WHOLE_CHAT      = 56;       // CGInterface's global chat window
    const DWORD SLOT_KIND_INVENTORY = 70;       // the tooltip of an inventory item
    const int   SYSMSG_CHAT         = 0;        // CGInterface::ShowSystemMessageByType
    // CIFListCtrl's alignments (CTextBoard::m_layoutValue2 / m_layoutValue1).
    enum { VALIGN_CENTER = 1, VALIGN_BOTTOM = 2 };
    enum { HALIGN_CENTER = 1, HALIGN_RIGHT = 2 };

    const size_t INPUT_MAX_CHARS    = 100;      // the chat inputs' limit (CIFEInputChatBox, CIFWholeChat)
    const size_t SERVER_MAX_BYTES   = 0x80;     // CGObjChar::ReadChatText cuts longer texts
    const size_t PENDING_MAX        = 8;        // links remembered for the input lines
    const size_t SHOWN_SETS_MAX     = 512;      // lines with links remembered for the boards

    const BYTE  CODE_VERSION        = 1;
    const char  CODE_START[]        = "{L";
    const char  CODE_END            = '}';
    const size_t CODE_MAX_CHARS     = 120;
    const wchar_t NBSP              = 0x00A0;

    const int   HOVER_MARGIN        = 2;        // pixels around a link's name that still hover it

    const wchar_t* const TEXT_TOO_LONG = L"The chat line is too long with the item link.";
    const wchar_t* const TEXT_NO_ROOM  = L"The item link does not fit in the chat line.";

    // ---------------------------------------------------------------- the code

    typedef std::vector<BYTE> Bytes;

    void PutByte(Bytes& out, BYTE b)
    {
        out.push_back(b);
    }

    void PutVar(Bytes& out, unsigned __int64 v)
    {
        do
        {
            BYTE b = (BYTE)(v & 0x7F);
            v >>= 7;
            if ( v )
                b |= 0x80;
            out.push_back(b);
        }
        while ( v );
    }

    struct SReader
    {
        const Bytes& in;
        size_t pos;
        explicit SReader(const Bytes& b) : in(b), pos(0) {}
        bool Byte(BYTE* p)
        {
            if ( pos >= in.size() )
                return false;
            *p = in[pos++];
            return true;
        }
        bool Var(unsigned __int64* p)
        {
            unsigned __int64 v = 0;
            for ( int shift = 0; shift < 64; shift += 7 )
            {
                BYTE b;
                if ( !Byte(&b) )
                    return false;
                v |= (unsigned __int64)(b & 0x7F) << shift;
                if ( !(b & 0x80) )
                {
                    *p = v;
                    return true;
                }
            }
            return false;
        }
        bool Var32(DWORD* p)
        {
            unsigned __int64 v;
            if ( !Var(&v) || v > 0xFFFFFFFFull )
                return false;
            *p = (DWORD)v;
            return true;
        }
    };

    const char BASE64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

    int Base64Value(int ch)
    {
        if ( ch >= 'A' && ch <= 'Z' ) return ch - 'A';
        if ( ch >= 'a' && ch <= 'z' ) return ch - 'a' + 26;
        if ( ch >= '0' && ch <= '9' ) return ch - '0' + 52;
        if ( ch == '-' ) return 62;
        if ( ch == '_' ) return 63;
        return -1;
    }

    LString ToBase64(const Bytes& in)
    {
        LString out;
        unsigned int acc = 0;
        int bits = 0;
        for ( size_t i = 0; i < in.size(); ++i )
        {
            acc = (acc << 8) | in[i];
            bits += 8;
            while ( bits >= 6 )
            {
                bits -= 6;
                out.append(1, BASE64[(acc >> bits) & 0x3F]);
            }
        }
        if ( bits )
            out.append(1, BASE64[(acc << (6 - bits)) & 0x3F]);
        return out;
    }

    bool FromBase64(const wchar_t* psz, size_t nChars, Bytes* pOut)
    {
        unsigned int acc = 0;
        int bits = 0;
        for ( size_t i = 0; i < nChars; ++i )
        {
            const int v = Base64Value(psz[i]);
            if ( v < 0 )
                return false;
            acc = (acc << 6) | (unsigned int)v;
            bits += 6;
            if ( bits >= 8 )
            {
                bits -= 8;
                pOut->push_back((BYTE)(acc >> bits));
            }
        }
        return true;
    }

    // The kinds CSOItem::Read knows (any other one asserts there).
    enum EKind { KIND_NONE, KIND_EQUIP, KIND_TEXT_ITEM, KIND_GOLD, KIND_EXPENDABLE, KIND_GOLD_3231, KIND_COS };

    EKind KindOf(SItemRecord* pRecord)
    {
        if ( !pRecord )
            return KIND_NONE;
        const STypeID type(pRecord->wTypeBits);
        if ( type.IsItem() && type.GetTID2() == 1 )
            return KIND_EQUIP;
        if ( pRecord->IsTypeId_3_3_8() )
            return KIND_TEXT_ITEM;
        if ( type.IsExpendable() )
            return type.IsGold() ? KIND_GOLD : KIND_EXPENDABLE;
        if ( type.IsTypeId_3_2_3_1() )
            return KIND_GOLD_3231;
        if ( type.IsCosItem() )
            return KIND_COS;
        return KIND_NONE;
    }

    // The item's data in the compact form (see ChatItemLink.h).
    bool EncodeItem(CSOItem* pItem, LString* pCode)
    {
        SItemRecord* pRecord = pItem->GetRefObjData();
        const EKind kind = KindOf(pRecord);
        if ( kind == KIND_NONE )
            return false;
        const STypeID type(pRecord->wTypeBits);
        Bytes out;
        PutByte(out, CODE_VERSION);
        PutVar(out, pItem->GetRefItemId());
        switch ( kind )
        {
        case KIND_EQUIP:
        {
            const BYTE byAdvanced = pItem->m_byAdvancedLevel;
            PutByte(out, (BYTE)(pItem->GetOptLevel() - byAdvanced));     // Read adds the advanced plus
            PutVar(out, pItem->GetVariance());
            PutVar(out, type.IsTypeId_3_1_14() ? 0 : pItem->GetDurability());
            CSOItem::MagicParamMap* pParams = pItem->GetMagicParams();
            BYTE byCount = (BYTE)min(pParams->size(), (size_t)CSOItem::MAX_MAGPARAM_PER_ITEM);
            PutByte(out, byCount);
            CSOItem::MagicParamMap::iterator it = pParams->begin();
            for ( BYTE i = 0; i < byCount; ++i, ++it )
            {
                PutVar(out, it->first);
                PutVar(out, it->second);
            }
            PutByte(out, byAdvanced);
            BYTE bySockets = 0;
            for ( int i = 0; i < CSOItem::MAGIC_OPTION_SLOT_COUNT; ++i )
                if ( pItem->m_aMagicOptions[i].dwId != (DWORD)-1 && pItem->m_aMagicOptions[i].dwId != 0 )
                    ++bySockets;
            PutByte(out, bySockets);
            for ( int i = 0; i < CSOItem::MAGIC_OPTION_SLOT_COUNT; ++i )
            {
                const CSOItem::SMagicOptionSlot& slot = pItem->m_aMagicOptions[i];
                if ( slot.dwId == (DWORD)-1 || slot.dwId == 0 )
                    continue;
                PutByte(out, (BYTE)i);
                PutVar(out, slot.dwId);
                PutByte(out, (BYTE)slot.dwValue);
            }
            break;
        }
        case KIND_TEXT_ITEM:
            PutVar(out, pItem->GetOverlapCount());
            break;
        case KIND_GOLD:
        case KIND_GOLD_3231:
            PutVar(out, pItem->m_dwGoldAmount);
            break;
        case KIND_EXPENDABLE:
            PutVar(out, pItem->GetOverlapCount());
            if ( type.IsTypeId_3_3_11_2() || type.IsTypeId_3_3_11_1() )
                PutByte(out, pItem->GetOptLevel());
            if ( type.IsTypeId_3_3_14_2() )
            {
                CSOItem::MagicParamMap* pParams = pItem->GetMagicParams();
                BYTE byCount = (BYTE)min(pParams->size(), (size_t)2);
                PutByte(out, byCount);
                for ( BYTE i = 0; i < byCount; ++i )
                {
                    CSOItem::MagicParamMap::iterator it = pParams->find(i);
                    PutVar(out, it != pParams->end() ? it->second : 0);
                }
            }
            break;
        default:        // a pet item: only the record (an unsummoned pet)
            break;
        }
        *pCode = CODE_START + ToBase64(out) + CODE_END;
        return pCode->size() <= CODE_MAX_CHARS;
    }

    template <class T> void Put(CMsgStreamBuffer& msg, T value)
    {
        msg.WriteBytes(&value, sizeof(T));
    }

    // The code's data (base64url text) as an item: the packet form of CSOItem::Read built from it.
    bool DecodeItem(const wchar_t* pszData, size_t nChars, CSOItem* pItem)
    {
        Bytes in;
        if ( !FromBase64(pszData, nChars, &in) )
            return false;
        SReader r(in);
        BYTE byVersion;
        DWORD dwRefItemId;
        if ( !r.Byte(&byVersion) || byVersion != CODE_VERSION || !r.Var32(&dwRefItemId) || !dwRefItemId )
            return false;
        CSOItem probe;
        probe.SetRefItemId(dwRefItemId);
        SItemRecord* pRecord = probe.GetRefObjData();
        const EKind kind = KindOf(pRecord);
        if ( kind == KIND_NONE )
            return false;
        const STypeID type(pRecord->wTypeBits);

        CMsgStreamBuffer msg(0);
        msg.BeginWrite();
        Put<DWORD>(msg, 0);                 // no rental terms
        Put<DWORD>(msg, dwRefItemId);
        switch ( kind )
        {
        case KIND_EQUIP:
        {
            BYTE byPlus, byCount;
            unsigned __int64 qwVariance;
            DWORD dwDurability;
            if ( !r.Byte(&byPlus) || !r.Var(&qwVariance) || !r.Var32(&dwDurability) || !r.Byte(&byCount)
                 || byCount > CSOItem::MAX_MAGPARAM_PER_ITEM )
                return false;
            Put<BYTE>(msg, byPlus);
            Put<unsigned __int64>(msg, qwVariance);
            Put<DWORD>(msg, dwDurability);  // the time-limited pieces: no time left
            Put<BYTE>(msg, byCount);
            for ( BYTE i = 0; i < byCount; ++i )
            {
                DWORD dwId, dwValue;
                if ( !r.Var32(&dwId) || !r.Var32(&dwValue) )
                    return false;
                Put<DWORD>(msg, dwId);
                Put<DWORD>(msg, dwValue);
            }
            BYTE byAdvanced, bySockets;
            if ( !r.Byte(&byAdvanced) || !r.Byte(&bySockets) || bySockets > CSOItem::MAGIC_OPTION_SLOT_COUNT )
                return false;
            Put<BYTE>(msg, 1);              // ReadOptionData: the sockets
            Put<BYTE>(msg, bySockets);
            for ( BYTE i = 0; i < bySockets; ++i )
            {
                BYTE bySlot, byValue;
                DWORD dwId;
                if ( !r.Byte(&bySlot) || bySlot >= CSOItem::MAGIC_OPTION_SLOT_COUNT || !r.Var32(&dwId)
                     || !r.Byte(&byValue) )
                    return false;
                Put<BYTE>(msg, bySlot);
                Put<DWORD>(msg, byValue);
                Put<DWORD>(msg, dwId);
            }
            Put<BYTE>(msg, 2);              // ReadOptionData: the advanced plus
            Put<BYTE>(msg, byAdvanced ? 1 : 0);
            if ( byAdvanced )
            {
                Put<BYTE>(msg, 0);
                Put<DWORD>(msg, 0);
                Put<DWORD>(msg, byAdvanced);
            }
            break;
        }
        case KIND_TEXT_ITEM:
        {
            DWORD dwQuantity;
            if ( !r.Var32(&dwQuantity) )
                return false;
            Put<WORD>(msg, (WORD)dwQuantity);
            Put<short>(msg, 0);             // its text: empty
            break;
        }
        case KIND_GOLD:
        case KIND_GOLD_3231:
        {
            DWORD dwAmount;
            if ( !r.Var32(&dwAmount) )
                return false;
            Put<DWORD>(msg, dwAmount);
            break;
        }
        case KIND_EXPENDABLE:
        {
            DWORD dwQuantity;
            if ( !r.Var32(&dwQuantity) )
                return false;
            Put<WORD>(msg, (WORD)dwQuantity);
            if ( type.IsTypeId_3_3_11_2() || type.IsTypeId_3_3_11_1() )
            {
                BYTE byPlus;
                if ( !r.Byte(&byPlus) )
                    return false;
                Put<BYTE>(msg, byPlus);
            }
            if ( type.IsTypeId_3_3_14_2() )
            {
                BYTE byCount;
                if ( !r.Byte(&byCount) || byCount > 2 )
                    return false;
                Put<BYTE>(msg, byCount);
                for ( BYTE i = 0; i < byCount; ++i )
                {
                    DWORD dwValue;
                    if ( !r.Var32(&dwValue) )
                        return false;
                    Put<DWORD>(msg, dwValue);
                    Put<DWORD>(msg, 0);
                }
            }
            break;
        }
        case KIND_COS:
            if ( type.IsTypeId_3_2_1() )
                Put<BYTE>(msg, 1);          // the state: no pet (nothing more is read)
            else if ( type.IsTypeId_3_2_2() )
                Put<DWORD>(msg, 0);
            break;
        default:
            return false;
        }
        msg.BeginRead();
        pItem->Read(&msg, 1);
        return pItem->IsValid() && pItem->GetRefObjData() != NULL;
    }

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // "<name>" as the tooltip names the item (AppendItemName), the spaces no-break ones.
    LWString DisplayName(CSOItem* pItem)
    {
        SItemRecord* pRecord = pItem->GetRefObjData();
        const STypeID type(pRecord->wTypeBits);
        const int nPlus = pItem->GetOptLevel();
        const wchar_t* pszKey = pRecord->strNameStrID.c_str();
        wchar_t szKey[128];
        wchar_t szName[160];
        szName[0] = 0;
        if ( type.IsTypeId_3_1_14() )
        {
            // the time-limited pieces: the highest grade name "<key>_<n>" that has a text
            for ( int nGrade = nPlus; nGrade >= 0 && !szName[0]; --nGrade )
            {
                swprintf_s(szKey, 128, L"%s_%d", pszKey, nGrade);
                const wchar_t* pszGrade = Text(szKey);
                if ( pszGrade && pszGrade[0] )
                {
                    if ( nPlus )
                        swprintf_s(szName, 160, L"%s (+%d)", pszGrade, nPlus);
                    else
                        swprintf_s(szName, 160, L"%s", pszGrade);
                }
            }
        }
        if ( !szName[0] )
        {
            if ( nPlus && !type.IsTypeId_3_3_11_2() && !type.IsTypeId_3_3_11_1() )
                swprintf_s(szName, 160, L"%s (+%d)", Text(pszKey), nPlus);
            else
                swprintf_s(szName, 160, L"%s", Text(pszKey));
        }
        LWString strName = LWString(L"<") + szName + L">";
        for ( size_t i = 0; i < strName.size(); ++i )
            if ( strName[i] == L' ' )
                strName[i] = NBSP;
        return strName;
    }

    // ---------------------------------------------------------------- the links

    struct SPending
    {
        LWString strName;
        LString  strCode;
    };
    LList<SPending>::Type s_pending;    // newest first

    struct SLink
    {
        LWString strName;
        CSOItem  item;
    };
    typedef std::vector<SLink*> LinkVec;

    LMap<DWORD, LinkVec>::Type s_shown;     // line tag -> its links
    LList<DWORD>::Type s_shownOrder;        // oldest first
    DWORD s_dwNextTag = 0;
    DWORD s_dwCurrentTag = 0;

    void FreeLinks(LinkVec& links)
    {
        for ( size_t i = 0; i < links.size(); ++i )
            delete links[i];
        links.clear();
    }

    void ForgetShown()
    {
        for ( LMap<DWORD, LinkVec>::Type::iterator it = s_shown.begin(); it != s_shown.end(); ++it )
            FreeLinks(it->second);
        s_shown.clear();
        s_shownOrder.clear();
    }

    LinkVec* FindShown(DWORD dwTag)
    {
        if ( !dwTag )
            return NULL;
        LMap<DWORD, LinkVec>::Type::iterator it = s_shown.find(dwTag);
        return it != s_shown.end() ? &it->second : NULL;
    }

    // ---------------------------------------------------------------- the board under the mouse

    CIFChatLinkSlot*  s_pSlot = NULL;
    CIFChatLinkDecor* s_pDecor = NULL;
    SLink*            s_pHoverLink = NULL;

    CIFChatViewer* ChatViewer()
    {
        return g_pCGInterface ? static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer()) : NULL;
    }

    // A link's place in a shown row.
    struct SLinkSpot
    {
        SLink* pLink;
        int x, y, cx, cy;               // the name (screen); y / cy: its row
        int nLineY;                     // the underline: the last pixel row of the text
        DWORD dwColor;                  // the row's text colour (the chat type's)
    };

    // The width of the row's first nGlyphs laid-out glyphs (one per character), as they are drawn:
    // each glyph's width and origin.
    int TextWidth(CGFontTexture* pFont, size_t nGlyphs)
    {
        CGFontTexture::SExtent16 extent;
        pFont->MeasureText(&extent, (int)nGlyphs);
        return extent.cx;
    }

    // The links of the board's shown rows, where they are drawn: the steps of
    // CIFListCtrl::DispatchEnabledPhases (the vertical alignment of the first row, the bottom
    // alignment of a short list, the horizontal alignment that moves the left edge row by row).
    void CollectSpots(CIFTextBox* pBoard, std::vector<SLinkSpot>* pSpots)
    {
        if ( s_shown.empty() )
            return;
        RECT rc;    // {x, y, cx, cy}
        pBoard->GetClientAreaRect(&rc);
        LList<SIFListItem>::Type* pItems = pBoard->GetItems();
        const int nRowHeight = pBoard->GetRowHeight();
        SNGFont* pWindowFont = reinterpret_cast<SNGFont*>(pBoard->m_fontContextHandle);

        int nRowLeft = rc.left;
        int nRowRight = rc.left + rc.right;
        int nRowTop = rc.top;
        LWString strText;
        SIZE sizeText;
        if ( pBoard->m_layoutValue2 == VALIGN_CENTER && pBoard->m_bTextRows )
        {
            strText = pBoard->GetText();
            if ( !pItems->empty() && pItems->front().pFont )
                pItems->front().pFont->GetText(&strText);
            pWindowFont->MeasureWideString(&sizeText, &strText, SNGFont::STYLE_REGULAR);
            nRowTop += (nRowHeight - sizeText.cy) / 2;
        }
        else if ( pBoard->m_layoutValue2 == VALIGN_BOTTOM )
        {
            strText = pBoard->GetText();
            pWindowFont->MeasureWideString(&sizeText, &strText, SNGFont::STYLE_REGULAR);
            nRowTop += nRowHeight - sizeText.cy;
        }
        const int nCount = pBoard->GetContentExtent();
        if ( pBoard->m_bBottomAlign && nCount < pBoard->m_nMaxVisibleRows )
            nRowTop += nRowHeight * (pBoard->m_nMaxVisibleRows - nCount);

        const int nFirst = pBoard->m_nFirstVisibleRow;
        const int nFirstShown = nFirst > 0 ? nFirst : 0;
        int nRow = 0;
        LWString strRow;
        for ( LList<SIFListItem>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it, ++nRow )
        {
            if ( nRow < nFirst || nRow >= nFirstShown + pBoard->m_nMaxVisibleRows )
                continue;
            if ( !it->pFont )
            {
                nRowTop += nRowHeight;      // an image row (none on the chat boards)
                continue;
            }
            const int nWidth = it->pFont->GetTextWidth();
            if ( pBoard->m_layoutValue1 == HALIGN_CENTER )
            {
                nRowLeft += (nRowRight - nRowLeft - nWidth) / 2;
                nRowRight = nRowLeft + nWidth;
            }
            else if ( pBoard->m_layoutValue1 == HALIGN_RIGHT )
            {
                nRowLeft = nRowRight - nWidth;
            }
            const int nTextX = nRowLeft + pBoard->m_nTextOffsetX;

            LinkVec* pLinks = FindShown(it->dw04);
            if ( pLinks )
            {
                it->pFont->GetText(&strRow);
                for ( size_t i = 0; i < pLinks->size(); ++i )
                {
                    SLink* pLink = (*pLinks)[i];
                    for ( size_t nPos = strRow.find(pLink->strName); nPos != LWString::npos;
                          nPos = strRow.find(pLink->strName, nPos + pLink->strName.size()) )
                    {
                        SLinkSpot spot;
                        spot.pLink = pLink;
                        const int nBefore = TextWidth(it->pFont, nPos);
                        spot.x = nTextX + nBefore;
                        spot.cx = TextWidth(it->pFont, nPos + pLink->strName.size()) - nBefore;
                        spot.y = nRowTop;
                        spot.cy = nRowHeight;
                        spot.nLineY = nRowTop + pBoard->m_nTextOffsetY + it->pFont->GetTextHeight() - 1;
                        spot.dwColor = it->pFont->m_dwDefaultColor;     // the colour it is drawn in
                        pSpots->push_back(spot);
                    }
                }
            }
            nRowTop += nRowHeight;
        }
    }

    CIFTextBox* ShownBoard(CIFChatViewer* pViewer)
    {
        if ( !pViewer || !pViewer->IsVisible() )
            return NULL;
        CIFTextBox* pBoard = pViewer->m_pCurrentBoard;
        return pBoard && pBoard->IsVisible() ? pBoard : NULL;
    }

    void HideSlot()
    {
        s_pHoverLink = NULL;
        if ( !s_pSlot || !s_pSlot->IsVisible() )
            return;
        s_pSlot->SetVisible(0);
        CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();
        if ( pBubble && pBubble->m_pTargetWnd == s_pSlot )
        {
            pBubble->SetVisible(0);
            if ( CGWnd* pSecond = g_pCGInterface->GetWindow103() )
                pSecond->SetVisible(0);
        }
    }

    void EnsureSlot(CIFChatViewer* pViewer)
    {
        if ( !s_pDecor )
        {
            const RECT rc = { 0, 0, 1, 1 };
            s_pDecor = static_cast<CIFChatLinkDecor*>(
                CGWnd::CreateWnd(pViewer, &g_CIFChatLinkDecorRuntimeClass, &rc, CONTROL_LINK_DECOR, 0));
        }
        if ( !s_pSlot )
        {
            const RECT rc = { 0, 0, 1, 1 };
            s_pSlot = static_cast<CIFChatLinkSlot*>(
                CGWnd::CreateWnd(pViewer, &g_CIFChatLinkSlotRuntimeClass, &rc, CONTROL_LINK_SLOT, 0));
            if ( s_pSlot )
            {
                s_pSlot->SetSlotKind(SLOT_KIND_INVENTORY);
                s_pSlot->SetVisible(0);
            }
        }
    }
}

// ---------------------------------------------------------------------- ChatItemLink

void ChatItemLink::LinkItem(CSOItem* pItem)
{
    if ( !pItem || !pItem->IsValid() || !pItem->GetRefObjData() || !g_pCGInterface )
        return;
    LString strCode;
    if ( !EncodeItem(pItem, &strCode) )
        return;
    const LWString strName = DisplayName(pItem);

    // The input: the global chat window's while it is open, else the chat window's.
    CIFEdit* pEdit = NULL;
    CIFWholeChat* pWhole = static_cast<CIFWholeChat*>(g_pCGInterface->m_windows.FindValueByKey(WND_WHOLE_CHAT, true));
    if ( pWhole && pWhole->IsVisible() && pWhole->m_pInput )
        pEdit = pWhole->m_pInput;       // (the click on the item took its focus)
    CIFChatViewer* pViewer = ChatViewer();
    if ( !pEdit && pViewer )
    {
        pEdit = pViewer->GetInputEdit();
        if ( pEdit && !pEdit->IsFocused() )
            pViewer->FocusInput();
    }
    if ( !pEdit )
        return;

    LWString strText(pEdit->GetText());
    if ( strText.size() + strName.size() > INPUT_MAX_CHARS )
    {
        g_pCGInterface->ShowSystemMessageByType(SYSMSG_CHAT, TEXT_NO_ROOM);
        return;
    }
    for ( LList<SPending>::Type::iterator it = s_pending.begin(); it != s_pending.end(); ++it )
    {
        if ( it->strName == strName )
        {
            s_pending.erase(it);
            break;
        }
    }
    SPending pending;
    pending.strName = strName;
    pending.strCode = strCode;
    s_pending.push_front(pending);
    while ( s_pending.size() > PENDING_MAX )
        s_pending.pop_back();

    strText += strName;
    pEdit->SetText(strText.c_str());
}

bool ChatItemLink::EncodeOutgoing(LWString* pText)
{
    bool bLinked = false;
    for ( LList<SPending>::Type::iterator it = s_pending.begin(); it != s_pending.end(); ++it )
    {
        LWString strCode;
        MultiToWide(it->strCode.c_str(), &strCode);
        for ( size_t nPos = pText->find(it->strName); nPos != LWString::npos;
              nPos = pText->find(it->strName, nPos + strCode.size()) )
        {
            pText->replace(nPos, it->strName.size(), strCode);
            bLinked = true;
        }
    }
    if ( !bLinked )
        return true;
    LString strNarrow;
    WideToMulti(pText->c_str(), &strNarrow);
    if ( strNarrow.size() > SERVER_MAX_BYTES )
    {
        g_pCGInterface->ShowSystemMessageByType(SYSMSG_CHAT, TEXT_TOO_LONG);
        return false;
    }
    return true;
}

ChatItemLink::CIncomingLine::CIncomingLine(LWString* pText)
{
    s_dwCurrentTag = 0;
    LinkVec links;
    const size_t nStartChars = sizeof(CODE_START) - 1;
    size_t nPos = 0;
    for ( ;; )
    {
        nPos = pText->find(L"{L", nPos);
        if ( nPos == LWString::npos )
            break;
        const size_t nEnd = pText->find(L'}', nPos + nStartChars);
        if ( nEnd == LWString::npos || nEnd - nPos > CODE_MAX_CHARS )
            break;
        SLink* pLink = new SLink();
        if ( !DecodeItem(pText->c_str() + nPos + nStartChars, nEnd - nPos - nStartChars, &pLink->item) )
        {
            delete pLink;
            nPos += nStartChars;
            continue;
        }
        pLink->strName = DisplayName(&pLink->item);
        pText->replace(nPos, nEnd + 1 - nPos, pLink->strName);
        nPos += pLink->strName.size();
        links.push_back(pLink);
    }
    if ( links.empty() )
        return;

    if ( ++s_dwNextTag == 0 )
        s_dwNextTag = 1;
    LinkVec* pOld = FindShown(s_dwNextTag);
    if ( pOld )
        FreeLinks(*pOld);
    s_shown[s_dwNextTag] = links;
    s_shownOrder.push_back(s_dwNextTag);
    while ( s_shownOrder.size() > SHOWN_SETS_MAX )
    {
        const DWORD dwOld = s_shownOrder.front();
        s_shownOrder.pop_front();
        LMap<DWORD, LinkVec>::Type::iterator it = s_shown.find(dwOld);
        if ( it != s_shown.end() )
        {
            if ( s_pHoverLink && std::find(it->second.begin(), it->second.end(), s_pHoverLink) != it->second.end() )
                HideSlot();
            FreeLinks(it->second);
            s_shown.erase(it);
        }
    }
    s_dwCurrentTag = s_dwNextTag;
}

ChatItemLink::CIncomingLine::~CIncomingLine()
{
    s_dwCurrentTag = 0;
}

DWORD ChatItemLink::CurrentLineTag()
{
    return s_dwCurrentTag;
}

void ChatItemLink::Update()
{
    CIFChatViewer* pViewer = ChatViewer();
    if ( !pViewer )
        return;
    EnsureSlot(pViewer);
    if ( !s_pSlot )
        return;

    // The link under the mouse in the shown board.
    const int x = g_pControler->m_nMouseX;
    const int y = g_pControler->m_nMouseY;
    const SLinkSpot* pHit = NULL;
    std::vector<SLinkSpot> spots;
    if ( CIFTextBox* pBoard = ShownBoard(pViewer) )
    {
        CollectSpots(pBoard, &spots);
        for ( size_t i = 0; i < spots.size(); ++i )
        {
            const SLinkSpot& s = spots[i];
            if ( x >= s.x - HOVER_MARGIN && x < s.x + s.cx + HOVER_MARGIN && y >= s.y && y < s.y + s.cy )
            {
                pHit = &s;
                break;
            }
        }
    }
    if ( !pHit )
    {
        HideSlot();
        return;
    }

    const bool bNewLink = pHit->pLink != s_pHoverLink;
    if ( bNewLink )
    {
        s_pHoverLink = pHit->pLink;
        s_pSlot->SetSlotObjectFromValue(&pHit->pLink->item);
    }
    s_pSlot->MoveTo(pHit->x - HOVER_MARGIN, pHit->y);
    s_pSlot->SetExtent(pHit->cx + 2 * HOVER_MARGIN, pHit->cy);
    if ( !s_pSlot->IsVisible() )
        s_pSlot->SetVisible(1);
    else if ( bNewLink && CGWnd::s_pHoverWindow == s_pSlot )
        s_pSlot->ShowTooltip();         // from one link straight to the next: no new hover
}

void ChatItemLink::Reset()
{
    // The windows go with the chat window.
    s_pSlot = NULL;
    s_pDecor = NULL;
    s_pHoverLink = NULL;
    s_dwCurrentTag = 0;
    ForgetShown();
}

// ---------------------------------------------------------------------- CIFChatLinkSlot

CIFChatLinkSlot::CIFChatLinkSlot()
{
}

CIFChatLinkSlot::~CIFChatLinkSlot()
{
    if ( s_pSlot == this )
    {
        s_pSlot = NULL;
        s_pHoverLink = NULL;
    }
}

CIFChatLinkSlot* CIFChatLinkSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatLinkSlot));
    return pBlock ? new (pBlock) CIFChatLinkSlot() : NULL;
}

void CIFChatLinkSlot::DestroyObject(CIFChatLinkSlot* pObject)
{
    if ( pObject )
    {
        pObject->~CIFChatLinkSlot();
        MemCacheFree(pObject);
    }
}

void* CIFChatLinkSlot::GetClassMetadataAddress()
{
    return &g_CIFChatLinkSlotRuntimeClass;
}

int CIFChatLinkSlot::GetClassMetadataValue()
{
    return (int)g_CIFChatLinkSlotRuntimeClass.pParent;
}

char CIFChatLinkSlot::OnDragBegin(int /*nParam*/)
{
    return 0;       // the linked item is no item of the player's
}

int CIFChatLinkSlot::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    return 1;       // no click action
}

int CIFChatLinkSlot::DispatchEnabledPhases()
{
    return 0;       // nothing drawn: the name is the chat line's
}

int CIFChatLinkSlot::StubReturnZero33(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    return 1;       // no right-click action
}

// ---------------------------------------------------------------------- CIFChatLinkDecor

CIFChatLinkDecor::CIFChatLinkDecor()
{
}

CIFChatLinkDecor::~CIFChatLinkDecor()
{
    if ( s_pDecor == this )
        s_pDecor = NULL;
}

CIFChatLinkDecor* CIFChatLinkDecor::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatLinkDecor));
    return pBlock ? new (pBlock) CIFChatLinkDecor() : NULL;
}

void CIFChatLinkDecor::DestroyObject(CIFChatLinkDecor* pObject)
{
    if ( pObject )
    {
        pObject->~CIFChatLinkDecor();
        MemCacheFree(pObject);
    }
}

void* CIFChatLinkDecor::GetClassMetadataAddress()
{
    return &g_CIFChatLinkDecorRuntimeClass;
}

int CIFChatLinkDecor::GetClassMetadataValue()
{
    return (int)g_CIFChatLinkDecorRuntimeClass.pParent;
}

int CIFChatLinkDecor::DispatchEnabledPhases()
{
    CIFTextBox* pBoard = ShownBoard(ChatViewer());
    if ( !pBoard )
        return 0;
    const DWORD dwFade = pBoard->GetAlpha();
    if ( !dwFade )
        return 0;
    std::vector<SLinkSpot> spots;
    CollectSpots(pBoard, &spots);
    if ( spots.empty() )
        return 0;

    // Flat 1-pixel quads: the colour from the texture factor.
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    const float z = m_aVertices[0].z, rhw = m_aVertices[0].rhw;
    for ( size_t i = 0; i < spots.size(); ++i )
    {
        const SLinkSpot& s = spots[i];
        // the text's own rule (DrawTextAt): its colour with the board's alpha
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, (s.dwColor & 0x00FFFFFF) | (dwFade << 24));
        const float x0 = (float)s.x - 0.5f, y0 = (float)s.nLineY - 0.5f;
        const float x1 = x0 + (float)s.cx, y1 = y0 + 1.0f;
        SIFVertex v[4] = {
            { x0, y0, z, rhw, 0.0f, 0.0f },
            { x1, y0, z, rhw, 1.0f, 0.0f },
            { x1, y1, z, rhw, 1.0f, 1.0f },
            { x0, y1, z, rhw, 0.0f, 1.0f },
        };
        IFDraw::DrawQuadFan(v);
    }
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    RestoreTextureAlphaModes();
    return 0;
}
