#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof

// SDDJRecord: the texture record of a DDJ file after its 12-byte "JMXVDDJ 1000" header, as read into
// the texture scratch buffer (CreateTextureFromDDJStream 0xB8C310, CTextureLoadingManager's twin
// 0xB87F20): the record size (counting this field), the D3DRESOURCETYPE of the image, then the image
// file bytes (DDS). No RTTI; name ours.
struct SDDJRecord
{
    LONG    nSize;              // +0x00 bytes of the record, this field included
    DWORD   dwResourceType;     // +0x04 D3DRTYPE_TEXTURE / D3DRTYPE_VOLUMETEXTURE / D3DRTYPE_CUBETEXTURE
    BYTE    abyImage[1];        // +0x08 the image file, nSize - 8 bytes

    enum { HEADER_SIZE = 8 };
    UINT GetImageSize() const { return (UINT)(nSize - HEADER_SIZE); }
};
C_ASSERT(offsetof(SDDJRecord, dwResourceType) == 0x04);
C_ASSERT(offsetof(SDDJRecord, abyImage)       == 0x08);
