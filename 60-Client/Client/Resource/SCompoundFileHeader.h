#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CJArchiveFm;

// The 40-byte compound-file (.cpd) header: the signature "JMXVCPD 0101", then the two section
// offsets patched by CCompoundObj::SaveCompoundArchive and consumed by LoadCompoundArchive.
struct SCompoundFileHeader
{
    char  szSignature[12]; // +0x00  "JMXVCPD 0101"
    DWORD nameOffset;      // +0x0C  file position of the object-name section
    DWORD resourceOffset;  // +0x10  file position of the resource section
    DWORD field14[5];      // +0x14  reserved, zeroed
};
C_ASSERT(sizeof(SCompoundFileHeader) == 0x28);
C_ASSERT(offsetof(SCompoundFileHeader, nameOffset) == 0x0C);
C_ASSERT(offsetof(SCompoundFileHeader, resourceOffset) == 0x10);

// 0xC27FD0 (CCompoundObj.cpp): read the header and check its size, tag "CPD " and version "0101"
// (asserting on each failure); FALSE when the file is not a compound file.
BOOL ReadAndValidateCompoundHeader(CJArchiveFm& ar, SCompoundFileHeader& header);

// 0xC28930 (CCompoundObj.cpp; caller SaveCompoundArchive 0xC2CBB0): the signature, then each DWORD.
CJArchiveFm& WriteCompoundFileHeader(CJArchiveFm& ar, const SCompoundFileHeader& header);
