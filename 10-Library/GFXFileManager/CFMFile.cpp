#include "CFMFile.h"

// CFMFile.cpp: the list control and state of the file dialog, one global object.

// 0x1003B3C0
CFMFile g_FMFile;

// 0x10001A1A
CFMFile::CFMFile()
    : m_pFM(NULL), m_hDialog(NULL)
{
}

// 0x10001A3F (scalar deleting destructor); the body is CWin32ListCtrl's 0x1000FDF8.
CFMFile::~CFMFile()
{
}
