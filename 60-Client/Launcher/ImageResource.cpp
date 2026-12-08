#include "StdAfx.h"

#include "ImageResource.h"

#include <string.h>

#include "BSClientApp.h"
#include "GFXFileManager/GFXFileManager.h"

ImageResourceList g_listImages;

namespace
{
    // Blank image of LoadImageResource: 512 x 512, 8 bits per pixel, all bytes 0.
    enum
    {
        BLANK_IMAGE_SIDE        = 512,
        BLANK_IMAGE_BITS_SIZE   = BLANK_IMAGE_SIDE * BLANK_IMAGE_SIDE,
    };

    // Info header with one (black) palette entry, as the blank image stores it.
    struct BLANK_IMAGE_INFO
    {
        BITMAPINFOHEADER    bmiHeader;
        RGBQUAD             bmiColors[1];
    };

    C_ASSERT(sizeof(BLANK_IMAGE_INFO) == 0x2C);

    const DWORD BLANK_IMAGE_BITS_OFFSET = sizeof(BITMAPFILEHEADER) + sizeof(BLANK_IMAGE_INFO);
    const DWORD BLANK_IMAGE_FILE_SIZE = BLANK_IMAGE_BITS_OFFSET + BLANK_IMAGE_BITS_SIZE;

    C_ASSERT(sizeof(BITMAPFILEHEADER) == 14);
}

BOOL LoadImageResource(const char* pszName, BOOL bCreateBlank)
{
    CDIB dib(NULL);
    BYTE* pData;

    HANDLE hFile = theApp.m_pMediaPk2->Open(pszName, GENERIC_READ, 0);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        if (!bCreateBlank)
            return TRUE;

        BITMAPFILEHEADER fh;
        fh.bfReserved1 = 0;
        fh.bfReserved2 = 0;
        BLANK_IMAGE_INFO bi;
        memset(&bi, 0, sizeof(bi));
        fh.bfType = 0x4D42;     // "BM"
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 8;
        bi.bmiHeader.biWidth = BLANK_IMAGE_SIDE;
        bi.bmiHeader.biHeight = BLANK_IMAGE_SIDE;
        fh.bfOffBits = BLANK_IMAGE_BITS_OFFSET;
        fh.bfSize = BLANK_IMAGE_FILE_SIZE;
        bi.bmiHeader.biSizeImage = BLANK_IMAGE_BITS_SIZE;

        pData = (BYTE*)operator new(BLANK_IMAGE_FILE_SIZE);
        memset(pData, 0, BLANK_IMAGE_FILE_SIZE);
        memcpy(pData, &fh, sizeof(fh));
        memcpy(pData + sizeof(fh), &bi, sizeof(bi));
        memset(pData + BLANK_IMAGE_BITS_OFFSET, 0, BLANK_IMAGE_BITS_SIZE);
    }
    else
    {
        DWORD dwSizeHigh;
        DWORD dwSize = theApp.m_pMediaPk2->GetFileSize(hFile, &dwSizeHigh);
        pData = (BYTE*)operator new(dwSize);
        DWORD dwRead;
        theApp.m_pMediaPk2->Read(hFile, pData, dwSize, &dwRead);
        theApp.m_pMediaPk2->Close(hFile);
    }

    if (!dib.Load(pData))
    {
        operator delete(pData);
        AfxMessageBox("File Load Fail!", 0, 0);
        return FALSE;
    }
    operator delete(pData);

    IMAGE_RESOURCE image;
    image.strName.assign(pszName, strlen(pszName));
    image.dib = dib;
    g_listImages.push_back(image);
    return TRUE;
}

void LoadImageResources()
{
    LoadImageResource("\\Launcher_Europe\\bg_4.dat", TRUE);
    LoadImageResource("\\Launcher_Europe\\bg_5.dat", TRUE);
    LoadImageResource("\\Launcher_Europe\\homepage_4.dat", TRUE);
    LoadImageResource("\\Launcher_Europe\\homepage_5.dat", TRUE);
    LoadImageResource("\\Launcher\\bg_division_2.dat", TRUE);
    LoadImageResource("\\Launcher\\bg_division_1.dat", TRUE);
    LoadImageResource("\\Launcher\\bg_division_3.dat", TRUE);
    LoadImageResource("\\Launcher\\update_focus.dat", TRUE);
    LoadImageResource("\\Launcher\\update_select.dat", TRUE);
    LoadImageResource("\\Launcher\\bitmap_g.dat", TRUE);
    LoadImageResource("\\Launcher\\config_bright.dat", TRUE);
    LoadImageResource("\\Launcher\\config_graphic.dat", TRUE);
    LoadImageResource("\\Launcher\\config_resolution.dat", TRUE);
    LoadImageResource("\\Launcher\\division_1.dat", TRUE);
    LoadImageResource("\\Launcher\\division_2.dat", TRUE);
    LoadImageResource("\\Launcher\\division_3.dat", TRUE);
    LoadImageResource("\\Launcher\\division_select.dat", TRUE);
    LoadImageResource("\\Launcher\\exit.dat", TRUE);
    LoadImageResource("\\Launcher\\gauge_back.dat", TRUE);
    LoadImageResource("\\Launcher\\gauge.dat", TRUE);
    LoadImageResource("\\Launcher\\guide.dat", TRUE);
    LoadImageResource("\\Launcher\\ok.dat", TRUE);
    LoadImageResource("\\Launcher\\left.dat", TRUE);
    LoadImageResource("\\Launcher\\movie.dat", TRUE);
    LoadImageResource("\\Launcher\\option.dat", TRUE);
    LoadImageResource("\\Launcher\\patch.dat", TRUE);
    LoadImageResource("\\Launcher\\right.dat", TRUE);
    LoadImageResource("\\Launcher\\scroll_back.dat", TRUE);
    LoadImageResource("\\Launcher\\scroll_back_02.dat", TRUE);
    LoadImageResource("\\Launcher\\scroll_down.dat", TRUE);
    LoadImageResource("\\Launcher\\scroll_move.dat", TRUE);
    LoadImageResource("\\Launcher\\scroll_up.dat", TRUE);
    LoadImageResource("\\Launcher\\soundbox.dat", TRUE);
    LoadImageResource("\\Launcher\\start.dat", TRUE);
    LoadImageResource("\\Launcher\\window_close.dat", TRUE);
    LoadImageResource("\\Launcher\\window_option.dat", TRUE);
    LoadImageResource("\\Launcher\\window_update.dat", TRUE);
    LoadImageResource("\\Launcher\\LauncherReview.dat", FALSE);
    LoadImageResource("\\Launcher\\config_box_02.dat", FALSE);
    LoadImageResource("\\Launcher\\new_scroll_down.dat", FALSE);
}

BOOL GetImageBitmap(const char* pszName, CGdiObject* pBitmap)
{
    for (ImageResourceList::iterator it = g_listImages.begin(); it != g_listImages.end(); ++it)
    {
        if (it->strName.compare(pszName) == 0)
        {
            pBitmap->Attach(it->dib.CreateBitmap());
            return TRUE;
        }
    }
    return FALSE;
}
