#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SScreenshotChecksum (0x10): the anti-tamper trailer AppendScreenshotChecksum (0xBAA780) writes after a
// screenshot JPEG, followed by the 4-byte tag "SCRC". No RTTI; names ours (jpegfile.cpp).
struct SScreenshotChecksum
{
    DWORD dwCrc;              // +0x00 the shuffled-table CRC-32 of the whole file (0xBAA690)
    DWORD dwSizeComplement;   // +0x04 ~file size
    BYTE  abySample[8];       // +0x08 the file bytes at 35, 23, 48, 2, 98, 87, 53 and 11 percent of the size
};

C_ASSERT(offsetof(SScreenshotChecksum, dwSizeComplement) == 0x04);
C_ASSERT(offsetof(SScreenshotChecksum, abySample)        == 0x08);
C_ASSERT(sizeof(SScreenshotChecksum)                     == 0x10);
