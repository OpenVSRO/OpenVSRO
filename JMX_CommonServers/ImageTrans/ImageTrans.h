#pragma once

// ImageTrans.dll: the captcha image library of the Gateway server (CIBUVProcess), rebuilt for this
// repository from the original 32-bit DLL (d:\vss-2005\SilkroadOnline\Client\Image\ImageTrans,
// VC++ 2005, ImageTrans.cpp has the details). The exports are C++ functions, found by their
// decorated names; their ordinals are 1-6 as in the original (the linker numbers the exports in
// name order). The original's ATL COM class ImageTrans.ImageTransform (DllGetClassObject,
// DllRegisterServer, ...) is not rebuilt: nothing here uses it.
//
// The image is the text drawn with the DLL's own bitmap font (one glyph per UTF-16 code unit),
// rotated, scaled, sheared, row-jittered, sprinkled with noise and crossed by lines:
//   nMinGap / nMaxGap  the spacing after each glyph: (min + max) / 2 to measure the centred text,
//                      max - min + rand() % min when drawing (min at least 1, max at least min)
//   nAngle             rotation in degrees
//   nScale             zoom in percent (100 = 1:1; the source is sampled at 100 / nScale)
//   nNoise             0..99: a pixel is noise with the odds 1 / (100 - nNoise)
//   nShear             horizontal shear, 16.16 fixed point pixels per row
//   nLines             lines from one image edge to another

#ifdef IMAGETRANS_EXPORTS
#define IMAGETRANS_API __declspec(dllexport)
#else
#define IMAGETRANS_API __declspec(dllimport)
#endif

// 1000.
IMAGETRANS_API int fnImageTransGetModuleVersion();

// The code page of the char versions (MultiByteToWideChar / WideCharToMultiByte); 0 (CP_ACP)
// until set. Returns 0.
IMAGETRANS_API int fnImageTransSetCodePage(unsigned long dwCodePage);

// The image as {WORD packed size, WORD width * (height + 1), WORD width, WORD height} and the
// 1 bit per pixel rows (bit x % 8 of byte x / 8, width rounded up to 8) compressed with zlib
// (compress2, level 9) into pBuffer + 8, at most cbBuffer bytes. Returns 8 + the packed size, 0 if
// the compression fails.
IMAGETRANS_API int fnImageTransToMemW(unsigned char* pBuffer, long cbBuffer, long nWidth,
                                      long nHeight, wchar_t* pszText, long nMinGap, long nMaxGap,
                                      long nAngle, long nScale, long nNoise, long nShear,
                                      long nLines);
// The same with the text in the code page (at most 512 characters).
IMAGETRANS_API int fnImageTransToMem(unsigned char* pBuffer, long cbBuffer, long nWidth,
                                     long nHeight, char* pszText, long nMinGap, long nMaxGap,
                                     long nAngle, long nScale, long nNoise, long nShear,
                                     long nLines);

// The image as a grayscale JPEG file pszDirectory + pszFileName (white text on black, the
// libjpeg quality nQuality). Returns TRUE when the file was written.
IMAGETRANS_API int fnImageTransToJpegW(char* pszDirectory, char* pszFileName, long nWidth,
                                       long nHeight, long nQuality, wchar_t* pszText,
                                       long nMinGap, long nMaxGap, long nAngle, long nScale,
                                       long nNoise, long nShear, long nLines);
IMAGETRANS_API int fnImageTransToJpeg(char* pszDirectory, char* pszFileName, long nWidth,
                                      long nHeight, long nQuality, char* pszText, long nMinGap,
                                      long nMaxGap, long nAngle, long nScale, long nNoise,
                                      long nShear, long nLines);
