#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

class CJArchiveFm;

// The 64-byte resource-object (.bsr) header: the signature "JMXVRES 0109", then the table of section
// file offsets that CResObject's loader seeks to and its saver (0xBD9040) patches. The sections are
// CResObject's (unported); their meanings are named with that class.
struct SResFileHeader
{
    char  szSignature[12];      // +0x00  "JMXVRES 0109"
    DWORD adwSectionOffset[13]; // +0x0C  section file offsets
};
C_ASSERT(sizeof(SResFileHeader) == 0x40);
C_ASSERT(offsetof(SResFileHeader, adwSectionOffset) == 0x0C);

// 0xBCE3B0 (ResObject.cpp): read the header and check its size, tag "RES " and version "0109"
// (asserting on each failure); FALSE when the file is not a resource-object file.
BOOL ReadAndValidateResourceHeader(CJArchiveFm& ar, SResFileHeader& header);

// 0xBCFD10 (ResObject.cpp): write the header (the signature, then each section offset).
CJArchiveFm& WriteResourceHeader(CJArchiveFm& ar, const SResFileHeader& header);
