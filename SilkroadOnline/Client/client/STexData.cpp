#include "client/renderer/GfxTexture.h"
#include "STexData.h"
#include "BSLib/BSDebug.h"   // BSAssertDialog (0x49E490)

namespace
{
    const char kSTexDataSourceFile[] = "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\TextureMgr.cpp";
    const int kPageHeight = 512;   // HEIGHT_SIZE
}

// 0xBC3750 (the pool's New)
STexData::STexData()
{
    pTexture = NULL;
    nUseCount = 0;
    nMaxEmpty = 0;
    // nWidth / nHeight are set by CTextureMgr::FindOrCreatePage.
}

// 0xBC33C0
STexData::~STexData()
{
    ReleaseTexture();
    // Empties by its destructor.
}

// 0xBC2260
void STexData::ReleaseTexture()
{
    if ( pTexture )
    {
        pTexture->Release();
        pTexture = NULL;
    }
}

// 0xBC3FD0
int STexData::AllocRegion(int nRows)
{
    ++nUseCount;
    if ( Empties.empty() )
    {
        // The first strip of a free page: the rest of the page becomes the one free run.
        nMaxEmpty = kPageHeight - nRows;
        if ( kPageHeight - nRows > 0 )
            Empties.push_back(STexEmptyBlock(nRows, kPageHeight - nRows));
        return 0;
    }

    LList<STexEmptyBlock>::Type::iterator itFind = Empties.begin();
    while ( itFind != Empties.end() && itFind->wLength < nRows )
        ++itFind;
    // Without a run the strip fails with -1 (the original goes on with the end of the list).
    if ( itFind == Empties.end() )
    {
        if ( !BSAssertDialog(57, kSTexDataSourceFile, "itFind != Empties.end()") )
            __debugbreak();
        --nUseCount;
        return -1;
    }

    const int nOffset = itFind->wOffset;
    const int nFoundLength = itFind->wLength;
    const int nRest = itFind->wLength - nRows;
    if ( nRest )
    {
        itFind->wOffset = (WORD)(itFind->wOffset + nRows);
        itFind->wLength = (WORD)nRest;
    }
    else
    {
        Empties.erase(itFind);
    }
    if ( nFoundLength == nMaxEmpty )
        UpdateMaxEmpty();
    return nOffset;
}

// 0xBC4150
void STexData::FreeRegion(int nOffset, int nRows)
{
    if ( nUseCount-- == 1 )
    {
        // The last strip: the whole page is free again.
        Empties.clear();
        nMaxEmpty = nHeight;
        return;
    }
    if ( Empties.empty() )
    {
        Empties.insert(Empties.end(), STexEmptyBlock(nOffset, nRows));
        nMaxEmpty = nRows;
        return;
    }

    // The first run after the strip (0xBC2D50), and the one before it.
    LList<STexEmptyBlock>::Type::iterator itNext = Empties.begin();
    while ( itNext != Empties.end() && itNext->wOffset <= nOffset )
        ++itNext;
    LList<STexEmptyBlock>::Type::iterator itPrev = itNext;
    if ( itPrev != Empties.begin() )
        --itPrev;

    bool bMerged = false;
    int nMergedLength = nRows;
    if ( itPrev != Empties.end() && itPrev->wOffset + itPrev->wLength == nOffset )
    {
        bMerged = true;
        itPrev->wLength = (WORD)(itPrev->wLength + nRows);
        nMergedLength = itPrev->wLength;
    }
    if ( itNext != Empties.end() && nRows + nOffset == itNext->wOffset )
    {
        if ( !bMerged )
        {
            itNext->wOffset = (WORD)nOffset;
            itNext->wLength = (WORD)(itNext->wLength + nRows);
            nMergedLength = itNext->wLength;
            if ( nMaxEmpty < nMergedLength )
                nMaxEmpty = nMergedLength;
            return;
        }
        itPrev->wLength = (WORD)(itPrev->wLength + itNext->wLength);
        Empties.erase(itNext);
        nMergedLength = itPrev->wLength;
    }
    if ( bMerged )
    {
        if ( nMaxEmpty < nMergedLength )
            nMaxEmpty = nMergedLength;
        return;
    }

    Empties.insert(itNext, STexEmptyBlock(nOffset, nRows));
    if ( nRows > nMaxEmpty )
        nMaxEmpty = nRows;
}

// 0xBC2DC0
void STexData::UpdateMaxEmpty()
{
    nMaxEmpty = 0;
    for ( LList<STexEmptyBlock>::Type::const_iterator it = Empties.begin(); it != Empties.end(); ++it )
    {
        if ( nMaxEmpty < it->wLength )
            nMaxEmpty = it->wLength;
    }
}
