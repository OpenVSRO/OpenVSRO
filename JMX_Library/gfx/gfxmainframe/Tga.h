#pragma once

// Tga.h: CTga (RTTI .?AVCTga@@, vftable 0xE0A9D4: the scalar deleting destructor only; 0x1C
// bytes), a TGA image in memory (blue, green, red [, alpha] bytes per pixel, rows top to bottom
// once loaded) with loaders from a plain file or from the file manager, a 32-bit saver, scaling
// and conversions to the 16-bit texture formats. Obj Tga.cpp (0xBB9600..0xBBAE30). Method and
// member names ours (no strings or symbols in the obj). Not ported: 0xBBA530 (no caller), which
// rebuilds the image from a 32-bit source object whose type is unknown (pitch +04, width +08,
// height +0C, pixels +0x424) - pending until that owner is found.

#include <windows.h>

#include "gfx/gfxmainframe/TgaColor.h"

class IFileManager;

class CTga
{
public:
    // 0xBBA250
    CTga();
    // 0xBBA270 (scalar deleting 0xBBA5E0)
    virtual ~CTga();                                                            // 0

    // 0xBB9600: frees the pixels and clears the size and format.
    void Release();
    // 0xBB9630: an empty (uninitialised) 32-bit image; eax: the new pixels.
    BYTE* Create(int nWidth, int nHeight);
    // 0xBB96B0: a 24 / 32-bit TGA file (uncompressed or run-length); FALSE when the file does not
    // open, the header is not one of those or the pixels cannot be allocated.
    BOOL Load(LPCSTR pszFileName);
    // 0xBB9AF0: as an uncompressed 32-bit TGA, rows bottom to top.
    BOOL Save(LPCSTR pszFileName);
    // 0xBB9BE0: 24 / 32 bits to A1R5G5B5 (format 2; 24-bit pixels get the alpha bit).
    BOOL ConvertToA1R5G5B5();
    // 0xBB9D80: 24 / 32 bits to R5G6B5 (format 4).
    BOOL ConvertToR5G6B5();
    // 0xBB9EF0: 24 / 32 bits to A4R4G4B4 (format 1; 24-bit pixels get alpha 0xF).
    BOOL ConvertToA4R4G4B4();
    // 0xBBA0D0: ignored outside the image; alpha only in a 32-bit image.
    void SetPixel(int x, int y, STgaColor color);
    // 0xBBA140: the size from the header of a TGA file (the object is not used).
    BOOL GetImageSize(LPCSTR pszFileName, int* pnWidth, int* pnHeight);
    // 0xBBA230 (out-of-line copy, no caller)
    int GetWidth() { return m_nWidth; }
    // 0xBBA240 (out-of-line copy, no caller)
    int GetHeight() { return m_nHeight; }
    // 0xBBA280: black outside the image; alpha 0xFF unless the image has 32 bits.
    STgaColor GetPixel(int x, int y);
    // 0xBBA310: nearest-pixel scaling to nWidth x nHeight (32 bits); nothing without pixels.
    void Resize(int nWidth, int nHeight);
    // 0xBBA450: every pixel's channel nDst (0 alpha, 1 red, 2 green, 3 blue; other values: red)
    // becomes a copy of channel nSrc.
    void CopyChannel(int nSrc, int nDst);
    // 0xBBA600: a 24-bit image becomes 32 bits (alpha 0xFF); FALSE below 24 bits or without
    // pixels.
    BOOL ConvertTo32();
    // 0xBBA720: as Load, from a file of the file manager (after its version check).
    BOOL LoadFromArchive(const char* pszName, IFileManager* pFileManager);

    // The implicit copy assignment (out-of-line copy 0xBBA0A0, no caller; inlined in Resize /
    // ConvertTo32) copies the members after the vftable, the pixel pointer included.

public:
    int     m_nFormat;      // +04 16-bit format after a conversion (1 A4R4G4B4, 2 A1R5G5B5,
                            //     4 R5G6B5), else 0
    int     m_nWidth;       // +08
    int     m_nHeight;      // +0C
    int     m_nBitCount;    // +10
    int     m_nPitch;       // +14 bytes per row
    BYTE*   m_pData;        // +18
};

C_ASSERT(sizeof(CTga) == (sizeof(void*) == 8 ? 40 : 0x1C));
