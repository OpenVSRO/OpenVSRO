#include "CTextureMgr.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)

// 0x011131A0 (static initialiser 0xD79120, destroyed at exit 0xD7E600).
CMemPool<0x5330303037370000ui64, STexData, 1000, 1> g_texDataPool;

// 0x011131F4 (static initialiser 0xD79160, destroyed at exit 0xD7E610).
CTextureMgr g_TextureMgr;

namespace
{
    const char kSourceFile[] = "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\TextureMgr.cpp";
    const int kPageHeight = 512;   // HEIGHT_SIZE

    // 0xBC2290: the smallest power of two (at least 16) not below nValue.
    int RoundUpToPowerOfTwo(int nValue)
    {
        int nPower = 16;
        while ( nPower < nValue )
            nPower += nPower;
        return nPower;
    }
}

// 0xBC4910
CTextureMgr::CTextureMgr()
{
    m_pD3DDevice = NULL;
}

// 0xBC47B0
CTextureMgr::~CTextureMgr()
{
    // m_pages by its destructor.
}

// 0xBC4890
int CTextureMgr::ResizeRegion(int nWidth, int nHeight, STexDescEG* pDesc)
{
    if ( pDesc->bReleased == 1 )
        return AllocRegion(nWidth, nHeight, pDesc);
    if ( !nWidth || !nHeight )
    {
        ReleaseRegion(pDesc);
        return 0;
    }
    if ( nHeight == pDesc->nHeight && nWidth <= pDesc->nTexWidth )
    {
        pDesc->nWidth = nWidth;
        return 0;
    }
    ReleaseRegion(pDesc);
    return AllocRegion(nWidth, nHeight, pDesc);
}

// 0xBC47F0
int CTextureMgr::AllocRegion(int nWidth, int nHeight, STexDescEG* pDesc)
{
    if ( !pDesc->bReleased && !BSAssertDialog(272, kSourceFile, "pTexDescEG->bReleased") )
        __debugbreak();
    if ( nHeight > kPageHeight && !BSAssertDialog(273, kSourceFile, "Height <= HEIGHT_SIZE") )
        __debugbreak();
    pDesc->nWidth = nWidth;
    pDesc->nHeight = nHeight;
    pDesc->nTexWidth = RoundUpToPowerOfTwo(nWidth);
    pDesc->nTexHeight = kPageHeight;
    pDesc->pPage = FindOrCreatePage(pDesc->nTexWidth, nHeight);
    pDesc->nOffsetY = pDesc->pPage->AllocRegion(nHeight);
    pDesc->bReleased = 0;
    return 0;
}

// 0xBC4400
void CTextureMgr::ReleaseRegion(STexDescEG* pDesc)
{
    if ( pDesc->bReleased )
        return;
    STexData* pPage = pDesc->pPage;
    pPage->FreeRegion(pDesc->nOffsetY, pDesc->nHeight);
    pDesc->bReleased = 1;
    pDesc->pPage = NULL;
    if ( pPage->nUseCount > 0 )
        return;

    // No strip left: drop the page from the pages of its width and free it.
    std::pair<LMultiMap<DWORD, STexData*>::Type::iterator, LMultiMap<DWORD, STexData*>::Type::iterator> range =
        m_pages.equal_range(pDesc->nTexWidth);
    for ( LMultiMap<DWORD, STexData*>::Type::iterator it = range.first; it != range.second; ++it )
    {
        if ( it->second == pPage )
        {
            m_pages.erase(it);
            break;
        }
    }
    g_texDataPool.Delete(pPage);
}

// 0xBC4580
STexData* CTextureMgr::FindOrCreatePage(DWORD dwWidth, int nHeight)
{
    std::pair<LMultiMap<DWORD, STexData*>::Type::iterator, LMultiMap<DWORD, STexData*>::Type::iterator> range =
        m_pages.equal_range(dwWidth);
    for ( LMultiMap<DWORD, STexData*>::Type::iterator it = range.first; it != range.second; ++it )
    {
        if ( it->second->nMaxEmpty >= nHeight )
            return it->second;
    }

    // BUG(CL-1504): past each assert the NULL page / device is used anyway, and a page whose texture
    // failed is still kept.
    STexData* pTexData = g_texDataPool.New();
    if ( !pTexData && !BSAssertDialog(371, kSourceFile, "pTexData") )
        __debugbreak();
    pTexData->nWidth = dwWidth;
    pTexData->nHeight = kPageHeight;
    pTexData->nMaxEmpty = kPageHeight;
    if ( !m_pD3DDevice && !BSAssertDialog(377, kSourceFile, "m_pD3DDevice") )
        __debugbreak();
    const HRESULT hr = m_pD3DDevice->CreateTexture(pTexData->nWidth, pTexData->nHeight, 1, 0, D3DFMT_A1R5G5B5,
                                                   D3DPOOL_MANAGED, &pTexData->pTexture, NULL);
    if ( FAILED(hr) && !BSAssertDialog(379, kSourceFile, "%d x %d [%d]", pTexData->nWidth, pTexData->nHeight, hr) )
        __debugbreak();
    m_pages.insert(LMultiMap<DWORD, STexData*>::Type::value_type(dwWidth, pTexData));
    return pTexData;
}

// 0xBC3580
void CTextureMgr::DestroyAllPages()
{
    for ( LMultiMap<DWORD, STexData*>::Type::iterator it = m_pages.begin(); it != m_pages.end(); ++it )
        g_texDataPool.Delete(it->second);
    m_pages.clear();
}

// 0xBBDCE0
int AllocTexDescRegion(int nWidth, int nHeight, STexDescEG* pDesc)
{
    return g_TextureMgr.ResizeRegion(nWidth, nHeight, pDesc);
}

// 0xBBDCF0
void ReleaseTexDescRegion(STexDescEG* pDesc)
{
    g_TextureMgr.ReleaseRegion(pDesc);
}

// 0xBBDD00
void DestroyAllTexturePages()
{
    g_TextureMgr.DestroyAllPages();
}
