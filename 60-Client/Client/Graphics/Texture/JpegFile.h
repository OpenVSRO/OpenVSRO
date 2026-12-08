#pragma once

#include <windows.h>

// jpegfile.cpp (the original's ".\jpegfile.cpp", a variant of the classic "JpegFile" helper over the IJG
// libjpeg): the screenshot writer of CControler. The JPEG is written through the statically linked
// libjpeg (10-Library/ThirdParty/jpeg-6b), then two trailers are appended: the scrambled comment and its length,
// and the 16-byte SScreenshotChecksum with the "SCRC" tag.
// The decoder half of the original file (LoadJpegFile 0xBAAF40, the 24-bit DIB / flip / grayscale
// helpers 0xBAA970..0xBAAB40) is dead in the original and not ported.

// 0xBAABF0: compress the packed R,G,B image (nWidth x nHeight, top row first) to the JPEG file pszPath at
// nQuality (bColor FALSE: a grayscale JPEG of the luminance), append the 0xC3-scrambled pszComment and
// its length, then AppendScreenshotChecksum. FALSE when an argument is empty, the file does not open or
// libjpeg fails.
BOOL SaveJpegWithMetadata(const char* pszPath, const BYTE* pRgb, UINT nWidth, UINT nHeight, BOOL bColor,
                          int nQuality, const char* pszComment);

// 0xBAA780: append the SScreenshotChecksum of the whole file pszPath and the tag "SCRC" to its end. FALSE
// when the file does not open, is 4 GB or larger, or does not read whole.
BOOL AppendScreenshotChecksum(LPCSTR pszPath);
