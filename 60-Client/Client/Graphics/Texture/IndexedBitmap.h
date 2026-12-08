#pragma once

// IndexedBitmap.h: the 16 x 16 crest bitmap helpers of the client (free functions, sro_client
// 0x4F9D70 / 0x4FB2A0; no names in the binary, function names ours). The crest (guild / union
// mark) is a 16 x 16 picture: read from a 24-bit bitmap into palette indices, and written back as an
// 8-bit bitmap with the silk.dat palette.

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString

// The side of the crest bitmap and the size of its index image.
const int kCrestBitmapSide  = 16;
const int kCrestImageBytes  = kCrestBitmapSide * kCrestBitmapSide;

// 0x4F9D70 (cdecl): reads the 16 x 16 24-bit bitmap pszPath and stores, for every pixel in file order
// (no row flip), the index of the closest colour (sum of the channel differences, the last one of
// equal distance wins) of the 256-colour palette pabyPalette (256 RGB triples) into pabyIndices
// (kCrestImageBytes bytes). 0 done, 1 the file cannot be opened, 2 not a 16 x 16 24-bit "BM" bitmap,
// 3 no output buffer. BUG(CL-2211): the bitmap header buffer is never freed.
int BmpToPaletteIndices(const char* pszPath, BYTE* pabyIndices, const BYTE* pabyPalette);

// 0x4FB2A0 (cdecl): turns the 256 palette indices of the file strSource into the 8-bit bitmap
// strDest (the silk.dat palette, then the indices, then dwTag as four extra bytes behind the
// pixels) and deletes strSource. 1 when written, 0 when strSource cannot be opened or is not exactly
// kCrestImageBytes long. BUG(CL-2212): the palette's reserved bytes are written uninitialized and
// the failure of the destination file is not checked (strSource is deleted anyway).
int WriteIndexedBmpWithTag(const LString& strSource, const LString& strDest, DWORD dwTag);
