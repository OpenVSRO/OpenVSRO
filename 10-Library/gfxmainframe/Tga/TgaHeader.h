#pragma once

// TgaHeader.h: STgaHeader, the 18-byte header of a Truevision TGA file as CTga (Tga.h) reads and
// writes it. No name in the binary (struct and member names ours, after the TGA format). Its
// constructor is inline (out-of-line copy 0xBB9680, no caller; inlined in CTga::Load /
// GetImageSize / LoadFromArchive / Save): all zero, uncompressed true colour, 32 bits.

#include <string.h>

#include <windows.h>

#pragma pack(push, 1)

struct STgaHeader
{
    // 0xBB9680
    STgaHeader()
    {
        memset(this, 0, sizeof(*this));
        byIdLength = 0;
        byColorMapType = 0;
        byImageType = 2;
        byBitCount = 32;
        byDescriptor = 0;
    }

    BYTE    byIdLength;         // +00 bytes of the image id after the header
    BYTE    byColorMapType;     // +01 0: no colour map (the only kind CTga reads)
    BYTE    byImageType;        // +02 2: uncompressed true colour, 10: run-length true colour
    WORD    wColorMapStart;     // +03
    WORD    wColorMapLength;    // +05
    BYTE    byColorMapBits;     // +07
    WORD    wOriginX;           // +08
    WORD    wOriginY;           // +0A
    WORD    wWidth;             // +0C
    WORD    wHeight;            // +0E
    BYTE    byBitCount;         // +10 24 or 32
    BYTE    byDescriptor;       // +11 alpha bits and origin flags
};

#pragma pack(pop)

C_ASSERT(sizeof(STgaHeader) == 0x12);
