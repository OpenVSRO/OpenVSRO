// Not in the original: see ServerListExtra.h.
#include "ServerListExtra.h"
#include "CPSTitle.h"
#include "CIFOListCtrl.h"
#include "CGFontTexture.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "ClientNet.h"                          // g_pClientNet (the shard list format)
#include "SShardInfo.h"
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, RestoreTextureAlphaModes
#include "StringConvert.h"                      // MultiToWide
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <math.h>
#include <new>

SGWndRuntimeClass g_CIFServerListDecorRuntimeClass("CIFServerListDecor", CIFServerListDecor::CreateObject,
                                                   CIFServerListDecor::DestroyObject, &g_CIFStaticRuntimeClass,
                                                   sizeof(CIFServerListDecor), 0);

BEGIN_MSGMAP(CIFServerListDecor, CIFWnd)
END_MSGMAP()

namespace
{
    // The window 60 pixels wider (240 -> 300): its picture in three slices, the left and the right
    // ones as they are (the title, the frame, the slider's groove), only a plain strip between them
    // stretched. The list (200 -> 260) and the slider move with it.
    const char* const s_szWindowTexture = "interface\\outer\\server_window.ddj";
    const int WIDEN        = 60;
    const int TEX_CX       = 240;       // server_window.ddj
    const int TEX_CY       = 340;
    const int STRIP_X      = 150;       // the stretched strip: after the title text, before the groove
    const int STRIP_CX     = 10;

    // The columns, in pixels from the list's left edge (the list is 260 wide).
    const int COL_PING_X   = 0,   COL_PING_CX   = 40;
    const int COL_NAME_X   = 40,  COL_NAME_CX   = 100;
    const int COL_LOC_X    = 140, COL_LOC_CX    = 65;
    const int COL_STATUS_X = 205, COL_STATUS_CX = 55;
    const int TEXT_INSET   = 8;         // the name and status texts from their column's left line

    const int HEADER_CY    = 20;        // the header row over the list (the list moves down by it)
    const int VISIBLE_ROWS = 12;        // 13 in the original
    const int ROW_CY       = 20;        // the drawn part of a row (the highlight's height)
    const float FLAG_CX    = 18.0f;
    const float FLAG_CY    = 12.0f;
    const float DOT_RADIUS = 4.0f;

    const DWORD COLOR_HEADER_BACK = 0xC0000000;
    const DWORD COLOR_HEADER_TEXT = 0xFFF0E6C8;
    const DWORD COLOR_LINE        = 0xA0A08A5A;
    const DWORD COLOR_FLAG_EDGE   = 0xFF101010;
    const DWORD COLOR_CODE_TEXT   = 0xFFD0D0D0;

    const DWORD COLOR_PING_GOOD    = 0xFF30E030;    // < 100 ms
    const DWORD COLOR_PING_FAIR    = 0xFFE8E030;    // < 200 ms
    const DWORD COLOR_PING_SLOW    = 0xFFF09020;    // < 300 ms
    const DWORD COLOR_PING_BAD     = 0xFFE03030;
    const DWORD COLOR_PING_UNKNOWN = 0xFF808080;

    struct SRectF
    {
        float x, y, w, h;
        DWORD dwColor;
    };
    typedef LVector<SRectF>::Type RectList;

    struct SServerInfo
    {
        LWString strCountry;    // the two letters, upper case; empty: none
        BYTE     byFarmId;      // the ping server
    };

    CPSTitle*                       s_pTitle = NULL;
    CIFOListCtrl*                   s_pList = NULL;
    CIFServerListDecor*             s_pDecor = NULL;
    LMap<LWString, SServerInfo>::Type s_mapServers;   // by display name
    LMap<LWString, RectList>::Type  s_mapFlags;       // the drawn flags, by country (built on first use)
    LMap<LWString, CGFontTexture*>::Type s_mapCodeLabels;   // codes without a flag
    CGFontTexture*                  s_apHeader[4] = { NULL, NULL, NULL, NULL };

    // ------------------------------------------------------------------ the flags, 18 x 12

    struct SFlag
    {
        RectList& r;
        explicit SFlag(RectList& rects) : r(rects) {}

        void Rect(float x, float y, float w, float h, DWORD c)
        {
            SRectF rc = { x, y, w, h, 0xFF000000 | c };
            r.push_back(rc);
        }
        void Back(DWORD c) { Rect(0, 0, FLAG_CX, FLAG_CY, c); }
        void H2(DWORD a, DWORD b)          { Rect(0, 0, FLAG_CX, 6, a); Rect(0, 6, FLAG_CX, 6, b); }
        void H3(DWORD a, DWORD b, DWORD c) { Rect(0, 0, FLAG_CX, 4, a); Rect(0, 4, FLAG_CX, 4, b); Rect(0, 8, FLAG_CX, 4, c); }
        void V3(DWORD a, DWORD b, DWORD c) { Rect(0, 0, 6, FLAG_CY, a); Rect(6, 0, 6, FLAG_CY, b); Rect(12, 0, 6, FLAG_CY, c); }
        // A disc as one-pixel scan lines.
        void Disc(float cx, float cy, float rad, DWORD c)
        {
            for ( float y = floorf(cy - rad); y < cy + rad; y += 1.0f )
            {
                const float dy = y + 0.5f - cy;
                if ( dy * dy >= rad * rad )
                    continue;
                const float half = sqrtf(rad * rad - dy * dy);
                Rect(floorf(cx - half + 0.5f), y, floorf(cx + half + 0.5f) - floorf(cx - half + 0.5f), 1, c);
            }
        }
        // A diamond (the Brazilian lozenge) as scan lines.
        void Diamond(float cx, float cy, float rx, float ry, DWORD c)
        {
            for ( float y = cy - ry; y < cy + ry; y += 1.0f )
            {
                const float t = 1.0f - fabsf(y + 0.5f - cy) / ry;
                const float half = rx * t;
                if ( half >= 0.5f )
                    Rect(floorf(cx - half + 0.5f), y, floorf(half * 2.0f + 0.5f), 1, c);
            }
        }
        void Dot(float x, float y, DWORD c) { Rect(x, y, 1, 1, c); }
    };

    // False when there is no drawing for the code (its letters are shown).
    bool BuildFlag(const LWString& code, RectList& rects)
    {
        SFlag f(rects);
        const wchar_t* p = code.c_str();
        if ( !wcscmp(p, L"EU") )
        {
            f.Back(0x003399);
            for ( int i = 0; i < 12; ++i )      // the ring of stars
            {
                const float a = (float)i * 3.14159265f / 6.0f;
                f.Dot(floorf(9.0f + 4.0f * cosf(a)), floorf(6.0f + 4.0f * sinf(a)), 0xFFCC00);
            }
        }
        else if ( !wcscmp(p, L"US") )
        {
            for ( int y = 0; y < FLAG_CY; ++y )
                f.Rect(0, (float)y, FLAG_CX, 1, (y & 1) ? 0xFFFFFF : 0xB22234);
            f.Rect(0, 0, 8, 7, 0x3C3B6E);
            for ( int y = 1; y < 7; y += 2 )
                for ( int x = 1; x < 8; x += 2 )
                    f.Dot((float)x, (float)y, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"GB") || !wcscmp(p, L"UK") )
        {
            f.Back(0x012169);
            for ( int x = 0; x < FLAG_CX; ++x )     // the diagonals
            {
                const float y = floorf((float)x * (FLAG_CY - 1) / (FLAG_CX - 1) + 0.5f);
                f.Rect((float)x, y - 1, 1, 3, 0xFFFFFF);
                f.Rect((float)x, FLAG_CY - 2 - y, 1, 3, 0xFFFFFF);
                f.Dot((float)x, y, 0xC8102E);
                f.Dot((float)x, FLAG_CY - 1 - y, 0xC8102E);
            }
            f.Rect(7, 0, 4, FLAG_CY, 0xFFFFFF);
            f.Rect(0, 4, FLAG_CX, 4, 0xFFFFFF);
            f.Rect(8, 0, 2, FLAG_CY, 0xC8102E);
            f.Rect(0, 5, FLAG_CX, 2, 0xC8102E);
        }
        else if ( !wcscmp(p, L"DE") ) f.H3(0x000000, 0xDD0000, 0xFFCE00);
        else if ( !wcscmp(p, L"FR") ) f.V3(0x0055A4, 0xFFFFFF, 0xEF4135);
        else if ( !wcscmp(p, L"IT") ) f.V3(0x009246, 0xFFFFFF, 0xCE2B37);
        else if ( !wcscmp(p, L"BE") ) f.V3(0x000000, 0xFDDA24, 0xEF3340);
        else if ( !wcscmp(p, L"IE") ) f.V3(0x169B62, 0xFFFFFF, 0xFF883E);
        else if ( !wcscmp(p, L"NL") ) f.H3(0xAE1C28, 0xFFFFFF, 0x21468B);
        else if ( !wcscmp(p, L"RU") ) f.H3(0xFFFFFF, 0x0039A6, 0xD52B1E);
        else if ( !wcscmp(p, L"AT") ) f.H3(0xED2939, 0xFFFFFF, 0xED2939);
        else if ( !wcscmp(p, L"HU") ) f.H3(0xCD2A3E, 0xFFFFFF, 0x436F4D);
        else if ( !wcscmp(p, L"BG") ) f.H3(0xFFFFFF, 0x00966E, 0xD62612);
        else if ( !wcscmp(p, L"RO") ) f.V3(0x002B7F, 0xFCD116, 0xCE1126);
        else if ( !wcscmp(p, L"PL") ) f.H2(0xFFFFFF, 0xDC143C);
        else if ( !wcscmp(p, L"UA") ) f.H2(0x0057B7, 0xFFD700);
        else if ( !wcscmp(p, L"ID") ) f.H2(0xCE1126, 0xFFFFFF);
        else if ( !wcscmp(p, L"ES") )
        {
            f.Rect(0, 0, FLAG_CX, 3, 0xAA151B);
            f.Rect(0, 3, FLAG_CX, 6, 0xF1BF00);
            f.Rect(0, 9, FLAG_CX, 3, 0xAA151B);
        }
        else if ( !wcscmp(p, L"PT") )
        {
            f.Rect(0, 0, 7, FLAG_CY, 0x006600);
            f.Rect(7, 0, 11, FLAG_CY, 0xFF0000);
            f.Disc(7, 6, 2.5f, 0xFFE900);
        }
        else if ( !wcscmp(p, L"SE") )
        {
            f.Back(0x006AA7);
            f.Rect(5, 0, 3, FLAG_CY, 0xFECC02);
            f.Rect(0, 5, FLAG_CX, 2, 0xFECC02);
        }
        else if ( !wcscmp(p, L"NO") )
        {
            f.Back(0xBA0C2F);
            f.Rect(4, 0, 4, FLAG_CY, 0xFFFFFF);
            f.Rect(0, 4, FLAG_CX, 4, 0xFFFFFF);
            f.Rect(5, 0, 2, FLAG_CY, 0x00205B);
            f.Rect(0, 5, FLAG_CX, 2, 0x00205B);
        }
        else if ( !wcscmp(p, L"DK") )
        {
            f.Back(0xC8102E);
            f.Rect(5, 0, 2, FLAG_CY, 0xFFFFFF);
            f.Rect(0, 5, FLAG_CX, 2, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"FI") )
        {
            f.Back(0xFFFFFF);
            f.Rect(5, 0, 3, FLAG_CY, 0x002F6C);
            f.Rect(0, 5, FLAG_CX, 2, 0x002F6C);
        }
        else if ( !wcscmp(p, L"CH") )
        {
            f.Back(0xDA291C);
            f.Rect(8, 3, 2, 6, 0xFFFFFF);
            f.Rect(6, 5, 6, 2, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"TR") )
        {
            f.Back(0xE30A17);
            f.Disc(7, 6, 3.5f, 0xFFFFFF);
            f.Disc(8, 6, 2.8f, 0xE30A17);
            f.Rect(11, 5, 2, 2, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"TN") )
        {
            f.Back(0xE70013);
            f.Disc(9, 6, 4.0f, 0xFFFFFF);
            f.Disc(9, 6, 2.6f, 0xE70013);
            f.Disc(10, 6, 2.3f, 0xFFFFFF);
            f.Rect(9, 5, 2, 2, 0xE70013);
        }
        else if ( !wcscmp(p, L"DZ") )
        {
            f.Rect(0, 0, 9, FLAG_CY, 0x006233);
            f.Rect(9, 0, 9, FLAG_CY, 0xFFFFFF);
            f.Disc(9, 6, 3.5f, 0xD21034);
            f.Disc(10, 6, 2.8f, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"MA") )
        {
            f.Back(0xC1272D);
            f.Rect(8, 3, 2, 6, 0x006233);
            f.Rect(6, 5, 6, 2, 0x006233);
        }
        else if ( !wcscmp(p, L"EG") )
        {
            f.H3(0xCE1126, 0xFFFFFF, 0x000000);
            f.Rect(8, 5, 2, 2, 0xC09300);
        }
        else if ( !wcscmp(p, L"IQ") || !wcscmp(p, L"SY") || !wcscmp(p, L"YE") )
        {
            f.H3(0xCE1126, 0xFFFFFF, 0x000000);
            if ( p[0] == L'S' )
            {
                f.Rect(5, 5, 2, 2, 0x007A3D);
                f.Rect(11, 5, 2, 2, 0x007A3D);
            }
            else if ( p[0] == L'I' )
                f.Rect(5, 5, 8, 2, 0x007A3D);
        }
        else if ( !wcscmp(p, L"SA") )
        {
            f.Back(0x006C35);
            f.Rect(4, 3, 10, 2, 0xFFFFFF);
            f.Rect(4, 7, 10, 1, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"AE") )
        {
            f.Rect(0, 0, FLAG_CX, 4, 0x00732F);
            f.Rect(0, 4, FLAG_CX, 4, 0xFFFFFF);
            f.Rect(0, 8, FLAG_CX, 4, 0x000000);
            f.Rect(0, 0, 5, FLAG_CY, 0xFF0000);
        }
        else if ( !wcscmp(p, L"KW") )
        {
            f.H3(0x007A3D, 0xFFFFFF, 0xCE1126);
            f.Rect(0, 0, 4, FLAG_CY, 0x000000);
        }
        else if ( !wcscmp(p, L"JO") || !wcscmp(p, L"PS") )
        {
            f.H3(0x000000, 0xFFFFFF, 0x007A3D);
            for ( int y = 0; y < FLAG_CY; ++y )     // the red triangle
            {
                const float w = 7.0f * (1.0f - fabsf((float)y + 0.5f - 6.0f) / 6.0f);
                f.Rect(0, (float)y, floorf(w + 0.5f), 1, 0xCE1126);
            }
        }
        else if ( !wcscmp(p, L"LY") )
        {
            f.Rect(0, 0, FLAG_CX, 3, 0xE70013);
            f.Rect(0, 3, FLAG_CX, 6, 0x000000);
            f.Rect(0, 9, FLAG_CX, 3, 0x239E46);
            f.Disc(8, 6, 2.2f, 0xFFFFFF);
            f.Disc(8.8f, 6, 1.7f, 0x000000);
        }
        else if ( !wcscmp(p, L"LB") )
        {
            f.Rect(0, 0, FLAG_CX, 3, 0xED1C24);
            f.Rect(0, 3, FLAG_CX, 6, 0xFFFFFF);
            f.Rect(0, 9, FLAG_CX, 3, 0xED1C24);
            f.Rect(8, 4, 2, 4, 0x00A651);
            f.Rect(6, 6, 6, 1, 0x00A651);
        }
        else if ( !wcscmp(p, L"QA") )
        {
            f.Back(0x8A1538);
            f.Rect(0, 0, 6, FLAG_CY, 0xFFFFFF);
            for ( int y = 0; y < FLAG_CY; y += 2 )
                f.Rect(6, (float)y, 1, 1, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"BR") )
        {
            f.Back(0x009C3B);
            f.Diamond(9, 6, 7.5f, 5.0f, 0xFFDF00);
            f.Disc(9, 6, 2.8f, 0x002776);
        }
        else if ( !wcscmp(p, L"AR") )
        {
            f.H3(0x74ACDF, 0xFFFFFF, 0x74ACDF);
            f.Disc(9, 6, 1.5f, 0xF6B40E);
        }
        else if ( !wcscmp(p, L"MX") )
        {
            f.V3(0x006847, 0xFFFFFF, 0xCE1126);
            f.Disc(9, 6, 1.5f, 0x8C5A2B);
        }
        else if ( !wcscmp(p, L"CA") )
        {
            f.Rect(0, 0, 5, FLAG_CY, 0xD80621);
            f.Rect(5, 0, 8, FLAG_CY, 0xFFFFFF);
            f.Rect(13, 0, 5, FLAG_CY, 0xD80621);
            f.Diamond(9, 6, 2.5f, 3.5f, 0xD80621);
        }
        else if ( !wcscmp(p, L"AU") || !wcscmp(p, L"NZ") )
        {
            f.Back(0x012169);
            f.Rect(0, 0, 9, 6, 0x012169);
            f.Rect(3, 0, 3, 6, 0xFFFFFF);
            f.Rect(0, 2, 9, 2, 0xFFFFFF);
            f.Rect(4, 0, 1, 6, 0xC8102E);
            f.Rect(0, 2, 9, 1, 0xC8102E);
            const DWORD star = p[0] == L'A' ? 0xFFFFFF : 0xC8102E;
            f.Dot(13, 3, star);
            f.Dot(15, 6, star);
            f.Dot(12, 8, star);
            f.Rect(4, 8, 2, 2, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"IN") )
        {
            f.H3(0xFF9933, 0xFFFFFF, 0x138808);
            f.Disc(9, 6, 1.6f, 0x000080);
        }
        else if ( !wcscmp(p, L"PK") )
        {
            f.Rect(0, 0, 5, FLAG_CY, 0xFFFFFF);
            f.Rect(5, 0, 13, FLAG_CY, 0x01411C);
            f.Disc(11, 6, 3.2f, 0xFFFFFF);
            f.Disc(12, 5, 2.7f, 0x01411C);
        }
        else if ( !wcscmp(p, L"VN") )
        {
            f.Back(0xDA251D);
            f.Rect(8, 3, 2, 6, 0xFFFF00);
            f.Rect(6, 5, 6, 2, 0xFFFF00);
            f.Rect(7, 4, 4, 4, 0xFFFF00);
        }
        else if ( !wcscmp(p, L"CN") )
        {
            f.Back(0xDE2910);
            f.Rect(2, 2, 3, 3, 0xFFDE00);
            f.Dot(6, 1, 0xFFDE00);
            f.Dot(7, 3, 0xFFDE00);
            f.Dot(7, 5, 0xFFDE00);
            f.Dot(6, 6, 0xFFDE00);
        }
        else if ( !wcscmp(p, L"TW") )
        {
            f.Back(0xFE0000);
            f.Rect(0, 0, 9, 6, 0x000095);
            f.Disc(4.5f, 3, 1.8f, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"JP") )
        {
            f.Back(0xFFFFFF);
            f.Disc(9, 6, 3.6f, 0xBC002D);
        }
        else if ( !wcscmp(p, L"KR") )
        {
            f.Back(0xFFFFFF);
            f.Disc(9, 6, 3.2f, 0x003478);
            for ( float y = 2.8f; y < 6.0f; y += 1.0f )     // the red upper half
            {
                const float dy = y + 0.5f - 6.0f;
                const float half = sqrtf(3.2f * 3.2f - dy * dy);
                f.Rect(floorf(9.0f - half + 0.5f), floorf(y), floorf(half * 2.0f + 0.5f), 1, 0xCD2E3A);
            }
            f.Rect(1, 1, 3, 1, 0x000000);
            f.Rect(14, 1, 3, 1, 0x000000);
            f.Rect(1, 10, 3, 1, 0x000000);
            f.Rect(14, 10, 3, 1, 0x000000);
        }
        else if ( !wcscmp(p, L"TH") )
        {
            f.Rect(0, 0, FLAG_CX, 2, 0xA51931);
            f.Rect(0, 2, FLAG_CX, 2, 0xF4F5F8);
            f.Rect(0, 4, FLAG_CX, 4, 0x2D2A4A);
            f.Rect(0, 8, FLAG_CX, 2, 0xF4F5F8);
            f.Rect(0, 10, FLAG_CX, 2, 0xA51931);
        }
        else if ( !wcscmp(p, L"PH") )
        {
            f.H2(0x0038A8, 0xCE1126);
            for ( int y = 0; y < FLAG_CY; ++y )
            {
                const float w = 9.0f * (1.0f - fabsf((float)y + 0.5f - 6.0f) / 6.0f);
                f.Rect(0, (float)y, floorf(w + 0.5f), 1, 0xFFFFFF);
            }
            f.Disc(3, 6, 1.3f, 0xFCD116);
        }
        else if ( !wcscmp(p, L"MY") || !wcscmp(p, L"SG") )
        {
            if ( p[0] == L'M' )
            {
                for ( int y = 0; y < FLAG_CY; ++y )
                    f.Rect(0, (float)y, FLAG_CX, 1, (y & 1) ? 0xFFFFFF : 0xCC0001);
                f.Rect(0, 0, 9, 7, 0x010066);
                f.Disc(4, 3.5f, 2.4f, 0xFFCC00);
                f.Disc(5, 3.5f, 2.0f, 0x010066);
            }
            else
            {
                f.H2(0xEF3340, 0xFFFFFF);
                f.Disc(4, 3, 2.2f, 0xFFFFFF);
                f.Disc(5, 3, 1.9f, 0xEF3340);
            }
        }
        else if ( !wcscmp(p, L"IR") )
        {
            f.H3(0x239F40, 0xFFFFFF, 0xDA0000);
            f.Rect(8, 5, 2, 2, 0xDA0000);
        }
        else if ( !wcscmp(p, L"IL") )
        {
            f.Back(0xFFFFFF);
            f.Rect(0, 1, FLAG_CX, 2, 0x0038B8);
            f.Rect(0, 9, FLAG_CX, 2, 0x0038B8);
            f.Rect(7, 4, 4, 1, 0x0038B8);
            f.Rect(7, 7, 4, 1, 0x0038B8);
        }
        else if ( !wcscmp(p, L"GR") )
        {
            for ( int i = 0; i < 9; ++i )
                f.Rect(0, (float)i * FLAG_CY / 9.0f, FLAG_CX, (float)FLAG_CY / 9.0f + 0.5f, (i & 1) ? 0xFFFFFF : 0x0D5EAF);
            f.Rect(0, 0, 7, 7, 0x0D5EAF);
            f.Rect(3, 0, 1, 7, 0xFFFFFF);
            f.Rect(0, 3, 7, 1, 0xFFFFFF);
        }
        else if ( !wcscmp(p, L"CZ") )
        {
            f.H2(0xFFFFFF, 0xD7141A);
            for ( int y = 0; y < FLAG_CY; ++y )
            {
                const float w = 8.0f * (1.0f - fabsf((float)y + 0.5f - 6.0f) / 6.0f);
                f.Rect(0, (float)y, floorf(w + 0.5f), 1, 0x11457E);
            }
        }
        else
            return false;
        return true;
    }

    // ------------------------------------------------------------------ the server infos

    // "#XX" at the end of the name, or before the "#$T" tag: the country (upper case), cut off the
    // display name.
    LWString CutCountry(const LWString& strFullName, LWString* pDisplayName)
    {
        LWString strCountry;
        const size_t nLength = strFullName.size();
        for ( size_t i = 0; i + 2 < nLength; ++i )
        {
            if ( strFullName[i] != L'#' )
                continue;
            const wchar_t a = strFullName[i + 1], b = strFullName[i + 2];
            const bool bLetters = iswalpha(a) && iswalpha(b);
            const bool bEnds = i + 3 == nLength || strFullName[i + 3] == L'#';
            if ( !bLetters || !bEnds )
                continue;
            strCountry.push_back((wchar_t)towupper(a));
            strCountry.push_back((wchar_t)towupper(b));
            break;
        }
        // Cut off the display name too (the "#$T" tag before it is gone already).
        if ( !strCountry.empty() )
        {
            const size_t nAt = pDisplayName->rfind(L'#');
            if ( nAt != LWString::npos && pDisplayName->size() - nAt == 3
                 && (wchar_t)towupper((*pDisplayName)[nAt + 1]) == strCountry[0]
                 && (wchar_t)towupper((*pDisplayName)[nAt + 2]) == strCountry[1] )
                *pDisplayName = pDisplayName->substr(0, nAt);
        }
        return strCountry;
    }

    // The latency of the row's ping server in ms, -1 while unknown.
    int LatencyOf(BYTE byFarmId)
    {
        if ( !s_pTitle || !g_pClientNet || g_pClientNet->m_dwShardListFormat != 1 )
            return -1;
        LMap<DWORD, CPSTitle::SPingServer>::Type::iterator it = s_pTitle->m_pingServers.find(byFarmId);
        if ( it == s_pTitle->m_pingServers.end() )
            return -1;
        const wchar_t* psz = it->second.strLatency.c_str();
        if ( !iswdigit(*psz) )
            return -1;
        return _wtoi(psz);
    }

    DWORD PingColor(int nMs)
    {
        if ( nMs < 0 )   return COLOR_PING_UNKNOWN;
        if ( nMs < 100 ) return COLOR_PING_GOOD;
        if ( nMs < 200 ) return COLOR_PING_FAIR;
        if ( nMs < 300 ) return COLOR_PING_SLOW;
        return COLOR_PING_BAD;
    }

    CGFontTexture* MakeText(const wchar_t* pszText, DWORD dwColor)
    {
        CGFontTexture* pText = new CGFontTexture();
        pText->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pText->SetAllColorSlots(dwColor);
        pText->SetText(pszText);
        return pText;
    }

    void FreeTexts()
    {
        for ( int i = 0; i < 4; ++i )
        {
            delete s_apHeader[i];
            s_apHeader[i] = NULL;
        }
        for ( LMap<LWString, CGFontTexture*>::Type::iterator it = s_mapCodeLabels.begin(); it != s_mapCodeLabels.end(); ++it )
            delete it->second;
        s_mapCodeLabels.clear();
    }
}

// ---------------------------------------------------------------------- ServerListExtra

namespace
{
    // A slice of the window's picture: texture columns [u0, u1) at {x, y, cx, cy} of the container,
    // drawn before the container's other children (behind the list).
    void CreateSlice(CGWnd* pContainer, int x, int y, int cx, int cy, int nTexLeft, int nTexRight)
    {
        const RECT rc = { x, y, cx, cy };
        CIFStatic* pSlice = static_cast<CIFStatic*>(
            CGWnd::CreateWnd(pContainer, &g_CIFStaticRuntimeClass, &rc, 9601, 0));
        if ( !pSlice )
            return;
        pSlice->SetPrimaryTextureName(LString(s_szWindowTexture), 0, 0);
        const float u0 = (float)nTexLeft / TEX_CX, u1 = (float)nTexRight / TEX_CX;
        pSlice->SetUVRect(u0, 0.0f, u1, 0.0f, u1, 1.0f, u0, 1.0f);   // TL, TR, BR, BL (InitVertexUVs)
        pSlice->RebuildGeometry();
        // RemoveChildReference takes the write lock itself (no read lock may be held); the prepend
        // under the read lock, as CreateWnd's append.
        pContainer->RemoveChildReference(pSlice);
        pContainer->LockChildList(1);
        pContainer->PrependChildReference(pSlice);
        pContainer->UnlockChildList(1);
    }
}

void ServerListExtra::Attach(CPSTitle* pTitle, CIFOListCtrl* pList, CIFWnd* pWindow, CIFWnd* pSlider)
{
    s_pTitle = pTitle;
    s_pList = pList;

    // The window wider, its picture in slices behind the list (the window's own one not drawn).
    CGWnd* pContainer = pList->GetParent();
    RECT rcWindow, rcContainer;
    pWindow->GetRect(&rcWindow);        // {x, y, cx, cy} on the screen
    static_cast<CIFWnd*>(pContainer)->GetRect(&rcContainer);
    const int x = rcWindow.left - rcContainer.left, y = rcWindow.top - rcContainer.top;
    const int nRightX = STRIP_X + STRIP_CX;
    CreateSlice(pContainer, x + nRightX + WIDEN, y, TEX_CX - nRightX, TEX_CY, nRightX, TEX_CX);
    CreateSlice(pContainer, x + STRIP_X, y, STRIP_CX + WIDEN, TEX_CY, STRIP_X, nRightX);
    CreateSlice(pContainer, x, y, STRIP_X, TEX_CY, 0, STRIP_X);
    pWindow->m_primaryDrawEnabled = 0;
    pWindow->SetExtent(rcWindow.right + WIDEN, rcWindow.bottom);
    if ( pSlider )
        pSlider->TranslateSubtree(WIDEN, 0);

    // The list wider and one header row lower, 12 rows.
    RECT rc;
    pList->GetRect(&rc);
    pList->MoveTo(rc.left, rc.top + HEADER_CY);
    pList->SetExtent(rc.right + WIDEN, rc.bottom - HEADER_CY);
    pList->SetMaxVisibleRows(VISIBLE_ROWS);
    pList->SetHighlightRect(0, 0, rc.right + WIDEN + 4, ROW_CY);   // 204 x 20 in the original

    // The original's three columns (name, ping, status) at their new places.
    pList->AddColumn(COL_NAME_X + TEXT_INSET, COL_NAME_CX - TEXT_INSET);
    pList->AddColumn(COL_PING_X, COL_PING_CX);           // stays empty: the dot
    pList->AddColumn(COL_STATUS_X + TEXT_INSET, COL_STATUS_CX - TEXT_INSET);

    // The overlay in the list's window (it moves and fades with it).
    CGWnd* pParent = pList->GetParent();
    const RECT rcDecor = { 0, 0, 1, 1 };
    s_pDecor = static_cast<CIFServerListDecor*>(
        CGWnd::CreateWnd(pParent, &g_CIFServerListDecorRuntimeClass, &rcDecor, 9600, 0));
}

void ServerListExtra::OnShard(const SShardInfo& shard, LWString* pDisplayName)
{
    LWString strFullName;
    MultiToWide(shard.strName.c_str(), &strFullName);
    SServerInfo info;
    info.strCountry = CutCountry(strFullName, pDisplayName);
    info.byFarmId = shard.byFarmId;
    s_mapServers[*pDisplayName] = info;
}

void ServerListExtra::OnLayout(CIFWnd* pWindow)
{
    // Centred where the original's 240 pixels were (the OK / Cancel buttons stay).
    if ( !s_pDecor || !pWindow )
        return;
    RECT rc;
    pWindow->GetRect(&rc);
    pWindow->MoveTo(rc.left - WIDEN / 2, rc.top);
}

bool ServerListExtra::DrawsPing()
{
    return s_pDecor != NULL;
}

// ---------------------------------------------------------------------- CIFServerListDecor

CIFServerListDecor::CIFServerListDecor()
{
}

CIFServerListDecor::~CIFServerListDecor()
{
    if ( s_pDecor == this )
    {
        s_pDecor = NULL;
        s_pList = NULL;
        s_pTitle = NULL;
        FreeTexts();
    }
}

CIFServerListDecor* CIFServerListDecor::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFServerListDecor));
    return pBlock ? new (pBlock) CIFServerListDecor() : NULL;
}

void CIFServerListDecor::DestroyObject(CIFServerListDecor* pObject)
{
    if ( pObject )
    {
        pObject->~CIFServerListDecor();
        MemCacheFree(pObject);
    }
}

void* CIFServerListDecor::GetClassMetadataAddress()
{
    return &g_CIFServerListDecorRuntimeClass;
}

int CIFServerListDecor::GetClassMetadataValue()
{
    return (int)g_CIFServerListDecorRuntimeClass.pParent;
}

void* CIFServerListDecor::GetSharedDispatchMetadata()
{
    return &g_CIFServerListDecorMessageMap;
}

int CIFServerListDecor::DispatchEnabledPhases()
{
    if ( !s_pList || !s_pList->IsVisible() )
        return 0;
    const BYTE byAlpha = GetAlpha();    // the window's fade
    if ( !byAlpha )
        return 0;

    RECT rc;
    s_pList->GetRect(&rc);      // {x, y, cx, cy}: the rows
    const float fLeft = (float)rc.left;
    const float fRowsTop = (float)rc.top;
    const float fHeaderTop = fRowsTop - HEADER_CY;
    const float fBottom = fRowsTop + (float)rc.bottom;

    // Every rectangle of the frame first: flat colour quads.
    RectList quads;
    {
        SRectF back = { fLeft, fHeaderTop, (float)rc.right, (float)HEADER_CY - 1, COLOR_HEADER_BACK };
        quads.push_back(back);
        SRectF under = { fLeft, fRowsTop - 1, (float)rc.right, 1, COLOR_LINE };
        quads.push_back(under);
        const int aLines[3] = { COL_NAME_X, COL_LOC_X, COL_STATUS_X };
        for ( int i = 0; i < 3; ++i )
        {
            SRectF line = { fLeft + (float)aLines[i], fHeaderTop, 1, fBottom - fHeaderTop, COLOR_LINE };
            quads.push_back(line);
        }
    }

    // The visible rows: the dot and the flag (or the code's letters).
    struct SCodeText { CGFontTexture* pText; int x, y; };
    LVector<SCodeText>::Type codes;
    const int nFirst = s_pList->m_nFirstVisibleRow;
    for ( int i = 0; i < VISIBLE_ROWS; ++i )
    {
        const int nRow = nFirst + i;
        if ( nRow >= s_pList->m_nRowCount )
            break;
        LWString strName;
        s_pList->GetCellText(nRow, CPSTitle::COLUMN_NAME, &strName);
        LMap<LWString, SServerInfo>::Type::iterator it = s_mapServers.find(strName);
        if ( it == s_mapServers.end() )
            continue;
        const float fRowTop = fRowsTop + (float)(i * s_pList->m_nRowHeight);
        const float fMidY = fRowTop + ROW_CY * 0.5f;

        // The dot.
        RectList dot;
        SFlag(dot).Disc(0.0f, 0.0f, DOT_RADIUS, PingColor(LatencyOf(it->second.byFarmId)) & 0xFFFFFF);
        const float fDotX = fLeft + COL_PING_X + COL_PING_CX * 0.5f, fDotY = floorf(fMidY);
        for ( size_t k = 0; k < dot.size(); ++k )
        {
            SRectF q = dot[k];
            q.x += fDotX;
            q.y += fDotY;
            quads.push_back(q);
        }

        // The flag.
        const LWString& strCountry = it->second.strCountry;
        if ( strCountry.empty() )
            continue;
        LMap<LWString, RectList>::Type::iterator itFlag = s_mapFlags.find(strCountry);
        if ( itFlag == s_mapFlags.end() )
        {
            RectList rects;
            if ( !BuildFlag(strCountry, rects) )
                rects.clear();
            itFlag = s_mapFlags.insert(LMap<LWString, RectList>::Type::value_type(strCountry, rects)).first;
        }
        const float fFlagX = fLeft + COL_LOC_X + (COL_LOC_CX - FLAG_CX) / 2;
        const float fFlagY = floorf(fMidY - FLAG_CY * 0.5f);
        if ( itFlag->second.empty() )
        {
            CGFontTexture*& pCode = s_mapCodeLabels[strCountry];
            if ( !pCode )
                pCode = MakeText(strCountry.c_str(), COLOR_CODE_TEXT);
            SCodeText code = { pCode, (int)fLeft + COL_LOC_X + (COL_LOC_CX - pCode->GetTextWidth()) / 2,
                               (int)(fMidY - pCode->GetTextHeight() * 0.5f) };
            codes.push_back(code);
            continue;
        }
        SRectF edge = { fFlagX - 1, fFlagY - 1, FLAG_CX + 2, FLAG_CY + 2, COLOR_FLAG_EDGE };
        quads.push_back(edge);
        for ( size_t k = 0; k < itFlag->second.size(); ++k )
        {
            SRectF q = itFlag->second[k];
            q.x += fFlagX;
            q.y += fFlagY;
            quads.push_back(q);
        }
    }

    // The quads: the colour (and its alpha times the fade) from the texture factor.
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    const float z = m_aVertices[0].z, rhw = m_aVertices[0].rhw;
    for ( size_t k = 0; k < quads.size(); ++k )
    {
        const SRectF& q = quads[k];
        if ( q.w <= 0.0f || q.h <= 0.0f )
            continue;
        const DWORD dwAlpha = ((q.dwColor >> 24) * byAlpha) / 255;
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, (q.dwColor & 0x00FFFFFF) | (dwAlpha << 24));
        const float x0 = q.x - 0.5f, y0 = q.y - 0.5f, x1 = q.x + q.w - 0.5f, y1 = q.y + q.h - 0.5f;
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

    // The header texts, centred in their columns; the codes without a flag.
    if ( !s_apHeader[0] )
    {
        s_apHeader[0] = MakeText(L"Ping", COLOR_HEADER_TEXT);
        s_apHeader[1] = MakeText(L"Server", COLOR_HEADER_TEXT);
        s_apHeader[2] = MakeText(L"Located In", COLOR_HEADER_TEXT);
        s_apHeader[3] = MakeText(L"Status", COLOR_HEADER_TEXT);
    }
    const int aX[4]  = { COL_PING_X, COL_NAME_X, COL_LOC_X, COL_STATUS_X };
    const int aCx[4] = { COL_PING_CX, COL_NAME_CX, COL_LOC_CX, COL_STATUS_CX };
    for ( int i = 0; i < 4; ++i )
    {
        CGFontTexture* pText = s_apHeader[i];
        const int x = (int)fLeft + aX[i] + (aCx[i] - pText->GetTextWidth()) / 2;
        const int y = (int)fHeaderTop + (HEADER_CY - 1 - pText->GetTextHeight()) / 2;
        pText->DrawTextAt(x, y, byAlpha);
    }
    for ( size_t k = 0; k < codes.size(); ++k )
        codes[k].pText->DrawTextAt(codes[k].x, codes[k].y, byAlpha);
    RestoreTextureAlphaModes();
    return 0;
}
