#pragma once

#include "Launcher/Controls/DIB.h"
#include "BSLib/PoolStl.h"

// The launcher's images: the bitmaps of Media.pk2 (\Launcher\*.dat, \Launcher_Europe\*.dat) are
// loaded once at start-up (CBSClientDlg::OnInitDialog) into a list of DIBs, and every window
// creates its GDI bitmaps from that list by name.

// A loaded image (0x38 bytes). The default constructor is 0x433570, the copy constructor
// 0x433ce0, the destructor 0x4335d0.
struct IMAGE_RESOURCE
{
    IMAGE_RESOURCE()
        : dib(NULL)
    {
    }

    LString strName;    // +0   path in Media.pk2
    CDIB    dib;        // +1C
};

C_ASSERT(FIELD_OFFSET(IMAGE_RESOURCE, dib) == 0x1C);
C_ASSERT(sizeof(IMAGE_RESOURCE) == 0x38);

typedef LList<IMAGE_RESOURCE>::Type ImageResourceList;

// 0x4b8f68 (clear 0x433ca0)
extern ImageResourceList g_listImages;

// 0x4366d0: loads pszName from Media.pk2 and appends it to g_listImages. A missing file is
// replaced by a blank 512 x 512 8-bit bitmap when bCreateBlank is set and skipped (TRUE)
// otherwise. FALSE, after a "File Load Fail!" box, when the data is no bitmap.
BOOL LoadImageResource(const char* pszName, BOOL bCreateBlank);

// 0x436bb0: loads every image the launcher's windows use.
void LoadImageResources();

// 0x434fc0: attaches a new device dependent bitmap of the image pszName to pBitmap. FALSE when
// the image is not loaded (pBitmap is left alone).
BOOL GetImageBitmap(const char* pszName, CGdiObject* pBitmap);
