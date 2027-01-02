#include "client/renderer/GfxTypes.h"
#include "SGuildMarkGroup.h"
#include "client/renderer/GfxTexture.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureNow
#include "CRStateMgr.h"                         // g_RStateMgr
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include <d3d9.h>
#include <string.h>                             // memset

namespace
{
    // NIFWorldMap.cpp (the group's functions sit in that object).
    const char s_szSGuildMarkGroupSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFWorldMap.cpp";

    const char* const s_apszFrameTextures[SGuildMarkGroup::MAX_ICONS] =
    {
        "interface\\worldmap\\map\\fort_worldmap_iconbox1.ddj",
        "interface\\worldmap\\map\\fort_worldmap_iconbox2.ddj",
    };

    const DWORD kMapFVF          = D3DFVF_XYZRHW | D3DFVF_TEX1;
    const float kIconInset       = 6.0f;   // the emblems sit 6 pixels inside the frame

    // The size of the top level of pTexture.
    void GetTextureSize(GfxTexture* pTexture, float* pWidth, float* pHeight)
    {
        D3DSURFACE_DESC desc;
        gfx::GetTextureDesc(pTexture, &desc);
        *pWidth = (float)desc.Width;
        *pHeight = (float)desc.Height;
    }

    void DrawQuad(GfxTexture* pTexture, const SMapQuad* pQuad)
    {
        g_RStateMgr.SetTexture(0, pTexture);
        g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, pQuad->aVertices, sizeof(SIFVertex));
    }
}

// 0x61A8E0
SGuildMarkGroup::SGuildMarkGroup()
{
    Init();
}

// 0x61E9E0
SGuildMarkGroup::~SGuildMarkGroup()
{
    ReleaseTextures();
}

// 0x616CB0
void SGuildMarkGroup::Init()
{
    pFrameTex = NULL;
    apFrameTex[0] = NULL;
    apFrameTex[1] = NULL;
    memset(&frameQuad, 0, sizeof(frameQuad));
    frameQuad.SetDepth(1.0f, 0.1f);
    frameQuad.SetTexRect(0.0f, 0.0f, 1.0f, 1.0f);
    apFrameTex[0] = AcquireCachedTextureByName(LString(s_apszFrameTextures[0]));
    apFrameTex[1] = AcquireCachedTextureByName(LString(s_apszFrameTextures[1]));
}

// 0x61A940
void SGuildMarkGroup::ReleaseTextures()
{
    for ( int i = 0; i < MAX_ICONS; ++i )
    {
        if ( apFrameTex[i] )
        {
            ReleaseCachedTextureNow(LString(s_apszFrameTextures[i]));
            apFrameTex[i] = NULL;
        }
    }
    for ( LVector<SGuildMarkIcon*>::Type::iterator it = vecIcons.begin(); it != vecIcons.end(); ++it )
        delete *it;
}

// 0x61EA60
void SGuildMarkGroup::AddGuildMark(GfxTexture* pEmblem)
{
    const int nCount = (int)vecIcons.size();
    if ( nCount >= MAX_ICONS )
    {
        if ( !BSAssertDialog(5812, s_szSGuildMarkGroupSourceFile, "GuildMark Capacity Over") )
            __debugbreak();
        return;
    }

    // The frame of the new count, centred over ptScreen.
    pFrameTex = apFrameTex[nCount];
    float fWidth, fHeight;
    GetTextureSize(pFrameTex, &fWidth, &fHeight);
    const float fLeft = (float)ptScreen.x - 0.5f * fWidth;
    const float fTop = (float)ptScreen.y;
    frameQuad.SetRect(fLeft, fTop, fLeft + fWidth, fTop + fHeight);

    SGuildMarkIcon* pIcon = new SGuildMarkIcon;
    pIcon->pTexture = pEmblem;
    vecIcons.push_back(pIcon);

    // The emblems in a row from 6 pixels in, level with the frame top.
    const float fFirstX = frameQuad.aVertices[0].x + kIconInset;
    float fOffset = 0.0f;
    for ( LVector<SGuildMarkIcon*>::Type::iterator it = vecIcons.begin(); it != vecIcons.end(); ++it )
    {
        float fIconWidth, fIconHeight;
        GetTextureSize((*it)->pTexture, &fIconWidth, &fIconHeight);
        const float fX = fOffset + fFirstX;
        const float fY = frameQuad.aVertices[0].y;
        (*it)->quad.SetRect(fX, fY, fX + fIconWidth, fY + fIconHeight);
        fOffset += fIconWidth;
    }
}

// 0x61ED00
void SGuildMarkGroup::Draw()
{
    g_RStateMgr.SetFVF(kMapFVF);
    if ( pFrameTex )
        DrawQuad(pFrameTex, &frameQuad);
    for ( LVector<SGuildMarkIcon*>::Type::iterator it = vecIcons.begin(); it != vecIcons.end(); ++it )
    {
        if ( (*it)->pTexture )
            DrawQuad((*it)->pTexture, &(*it)->quad);
    }
}

// 0x61ACC0
void SGuildMarkGroup::OffsetPosition(const POINT* pDelta)
{
    frameQuad.Offset((float)pDelta->x, (float)pDelta->y);
    for ( LVector<SGuildMarkIcon*>::Type::iterator it = vecIcons.begin(); it != vecIcons.end(); ++it )
        (*it)->quad.Offset((float)pDelta->x, (float)pDelta->y);
}

// 0x61ADD0
void SGuildMarkGroup::UpdateFramePosition(const RECT* pViewport)
{
    if ( !pFrameTex )
        return;
    float fWidth, fHeight;
    GetTextureSize(pFrameTex, &fWidth, &fHeight);
    const float fLeft = (float)(ptMap.x + pViewport->left) - 0.5f * fWidth;
    const float fTop = (float)(ptMap.y + pViewport->top);
    frameQuad.SetRect(fLeft, fTop, fLeft + fWidth, fTop + fHeight);

    // The emblems in a row 6 pixels inside the frame (up to the first one without a texture).
    float fOffset = 0.0f;
    for ( LVector<SGuildMarkIcon*>::Type::iterator it = vecIcons.begin(); it != vecIcons.end(); ++it )
    {
        if ( !(*it)->pTexture )
            break;
        float fIconWidth, fIconHeight;
        GetTextureSize((*it)->pTexture, &fIconWidth, &fIconHeight);
        const float fX = frameQuad.aVertices[0].x + fOffset + kIconInset;
        const float fY = frameQuad.aVertices[0].y + kIconInset;
        (*it)->quad.SetRect(fX, fY, fX + fIconWidth, fY + fIconHeight);
        fOffset += fIconWidth;
    }
}
