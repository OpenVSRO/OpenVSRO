#include "ScreenPrimitives.h"

#include <d3d9.h>
#include <stddef.h>         // offsetof

#include "CRStateMgr.h"     // g_RStateMgr (0x01112428)

// The pre-transformed vertex of the primitives (D3DFVF_XYZRHW).
struct SScreenVertex
{
    float x;        // +00
    float y;        // +04
    float z;        // +08 1.0
    float rhw;      // +0C 0.1
};
static_assert(sizeof(SScreenVertex) == 0x10, "the vertex format");

// 0x842090
void DrawSegmentedHorizontalLine(int x1, int y, int x2, int nSegment, DWORD dwColor)
{
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
    g_RStateMgr.SetFVF(D3DFVF_XYZRHW);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);

    // One line list per piece: (end - nSegment + 1, y) .. (end, y), the last piece clipped to x2.
    BOOL bLast = FALSE;
    for ( int nEnd = x1 + nSegment; !bLast; nEnd += nSegment )
    {
        int nRight = nEnd;
        if ( nEnd >= x2 )
        {
            nRight = x2;
            bLast  = TRUE;
        }
        const SScreenVertex aVertex[2] =
        {
            { (float)(nEnd + 1 - nSegment), (float)y, 1.0f, 0.1f },
            { (float)nRight,                (float)y, 1.0f, 0.1f },
        };
        g_RStateMgr.DrawPrimitiveUP(D3DPT_LINELIST, 1, aVertex, sizeof(SScreenVertex));
    }
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}

// 0x842230
void DrawScreenFilledRect(int nLeft, int nTop, int nRight, int nBottom, DWORD dwColor)
{
    g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);

    const SScreenVertex aVertex[4] =
    {
        { (float)nLeft,  (float)nTop,    1.0f, 0.1f },
        { (float)nRight, (float)nTop,    1.0f, 0.1f },
        { (float)nRight, (float)nBottom, 1.0f, 0.1f },
        { (float)nLeft,  (float)nBottom, 1.0f, 0.1f },
    };

    g_RStateMgr.SetFVF(D3DFVF_XYZRHW);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    g_RStateMgr.DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, aVertex, sizeof(SScreenVertex));
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
}
