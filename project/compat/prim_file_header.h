#pragma once

#include "GFXFileManager/JArchiveFm.h"

inline DWORD PrimHeaderBigEndian(DWORD value)
{
    return ((value & 0x000000FF) << 24) | ((value & 0x0000FF00) << 8)
         | ((value & 0x00FF0000) >> 8) | ((value & 0xFF000000) >> 24);
}

inline bool ReadPrimFileHeader(CJArchiveFm* archive, DWORD format)
{
    DWORD header[3];
    if (archive->Read(reinterpret_cast<char*>(header), sizeof(header)) != sizeof(header))
        return false;

    DWORD signature, version;
    switch (format & 0xFFFF)
    {
    case 0: signature = 0x424D5420; version = 0x30313032; break;
    case 1: signature = 0x424D5320; version = 0x30313130; break;
    case 2: signature = 0x42534B20; version = 0x30313031; break;
    case 3: signature = 0x42414E20; version = 0x30313032; break;
    default: return true;
    }
    return PrimHeaderBigEndian(header[1]) == signature
        && PrimHeaderBigEndian(header[2]) == version;
}
