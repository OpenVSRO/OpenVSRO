#pragma once

// dead in original (no construct site / 0 callers) - ported for coverage

#include <windows.h>
#include <stddef.h>

#include "BSLib/PoolStl.h"               // LString (narrow SSO string) for the file-path arguments
#include "gfx/gfxmainframe/TgaHeader.h"  // STgaHeader: the 18-byte TGA header (shared with CTga)

// CTaga (RTTI .?AVCTaga@@, vftable 0x00E0E1CC, one slot = the scalar deleting destructor;
// RTTI complete-object-locator 0x00E0E1C8 -> 0x00E31F64). A small TGA (Targa) truecolor image
// buffer from the SimpleViewer object engine
// (D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\Taga.cpp). A leaf class, no
// base: five scalar fields plus one heap pixel buffer.
//
// TRUE sizeof is 0x1C (28). Derived from the ctor/Resize stack temp (seven dwords) and the fact
// that the highest field touched anywhere is the +0x18 pixel pointer. The class is never
// instantiated in the shipped binary (the ctor's only caller is Resize's stack temp; the vftable
// has no xrefs beyond ctor/dtor), so the size is not cross-checked against a heap allocation. The
// classes.tsv "674" figure is the sum of the method code bytes, not the object size.
//
// Pixel buffer: m_pPixels is a scalar CRT buffer (operator new, which maps onto malloc in this
// CRT) freed with CRT free - NOT a pooled allocation and NOT operator new[]/delete[].
//
// quirk: the engine stores pixels in a B,G,R[,A] byte order; SetPixel/GetPixel map a packed
// 0xAARRGGBB DWORD onto those bytes (bits 16-23 -> byte 0, 8-15 -> byte 1, 0-7 -> byte 2), while
// the format converters below read byte 0 as blue and byte 2 as red. Reproduced, not fixed.
class CTaga
{
public:
    // Pixel-format tags written by the converters into m_fmt (0 = none / unconverted).
    enum PixelFormat
    {
        FMT_NONE   = 0,
        FMT_A4R4G4B4 = 1,   // ConvertTo4444
        FMT_A1R5G5B5 = 2,   // ConvertTo1555
        FMT_R5G6B5   = 4    // ConvertTo565
    };

    // 0x00C65200: install the vftable, clear the pixel pointer, then Release() (zeros the scalars).
    CTaga();
    // 0x00C65220 (scalar deleting destructor 0x00C65370, vslot 0): reset the vftable and Release().
    virtual ~CTaga();

    // 0x00C64B90: free the pixel buffer (if any) and zero all five scalar fields.
    void Release();

    // 0x00C64BC0: (re)allocate a 32bpp surface of w*h pixels. Release() first; pitch = 4*w,
    // bpp = 32; buffer = operator new(4*w*h). quirk: the buffer is not zero-filled and the
    // allocation result is not checked by the caller (Resize). Returns the buffer (ignored).
    void* Create(int w, int h);

    // 0x00C650D0: write colour c at (x,y) when in bounds. bytes [0]=bits16-23, [1]=bits8-15,
    // [2]=bits0-7, and [3]=bits24-31 only for a 32bpp surface.
    void SetPixel(int x, int y, DWORD c);

    // 0x00C65140: read the colour at (x,y). Out of bounds -> 0 (alpha 0). In bounds -> a packed
    // 0xAARRGGBB where alpha is the stored byte for 32bpp, else 0xFF. Exact inverse of SetPixel.
    DWORD GetPixel(int x, int y);

    // 0x00C65230: nearest-neighbour resize to newW*newH. No-op when empty. Always produces a 32bpp
    // surface with m_fmt reset to 0. quirk: divides by newW/newH with no zero guard; a 24bpp source
    // gains an opaque alpha.
    void Resize(int newW, int newH);

    // 0x00C651D0: assignment - copies the five scalars and the pixels into a buffer of its own
    // (the original shares the pixel pointer; the vptr is not copied).
    CTaga& operator=(const CTaga& rhs);

    // 0x00C64C10 / 0x00C64DB0 / 0x00C64F20: convert a 24/32bpp surface in place to a 16bpp packed
    // format, freeing the old buffer. Return true on success, false when bpp < 24 or empty.
    bool ConvertTo1555();   // A1R5G5B5, m_fmt = 2 (alpha = 1 for 24bpp, bit15 = a!=0 for 32bpp)
    bool ConvertTo565();    // R5G6B5,   m_fmt = 4 (alpha dropped)
    bool ConvertTo4444();   // A4R4G4B4, m_fmt = 1 (alpha = 0xF for 24bpp, else high nibble)

    // 0x00C65390: load a 24/32bpp truecolor TGA (raw or RLE) from disk via the Win32 file API.
    bool LoadFile(const LString& path);

    // 0x00C65940: the same decode over the GFXFileManager archive (CJArchiveFm). The index marks
    // this method dead (no callers); ported for coverage. Asserts on a non-truecolor header.
    bool Load(const LString& path);

    // 0x00C657F0: save the surface as an uncompressed TGA. quirk: the header bpp and the per-row
    // byte count are hard-coded to 32 / 4*width regardless of m_bpp (a non-32bpp buffer is
    // mis-written / over-read).
    bool Save(const LString& path);

public:
    int   m_fmt;        // +0x04  PixelFormat tag (set by the converters; 0 otherwise)
    int   m_width;      // +0x08  pixels per row
    int   m_height;     // +0x0C  rows
    int   m_bpp;        // +0x10  bits per pixel (16 / 24 / 32; 0 when empty)
    int   m_pitch;      // +0x14  bytes per row
    BYTE* m_pPixels;    // +0x18  pixel buffer (CRT operator new / free; 0 when empty)
};

C_ASSERT(sizeof(CTaga) == (sizeof(void*) == 8 ? 40 : 0x1C));
C_ASSERT(offsetof(CTaga, m_fmt) == (sizeof(void*) == 8 ? 8 : 0x04));
C_ASSERT(offsetof(CTaga, m_width) == (sizeof(void*) == 8 ? 12 : 0x08));
C_ASSERT(offsetof(CTaga, m_height) == (sizeof(void*) == 8 ? 16 : 0x0C));
C_ASSERT(offsetof(CTaga, m_bpp) == (sizeof(void*) == 8 ? 20 : 0x10));
C_ASSERT(offsetof(CTaga, m_pitch) == (sizeof(void*) == 8 ? 24 : 0x14));
C_ASSERT(offsetof(CTaga, m_pPixels) == (sizeof(void*) == 8 ? 32 : 0x18));

// The 18-byte TGA header these readers parse is the shared STgaHeader (gfx/gfxmainframe/TgaHeader.h);
// its default ctor already zeroes the block and sets imageType = 2 / bitCount = 32, which is exactly
// what the original CTaga readers pre-initialise.
