#include "IEESaveArchive.h"

// 0xCC4050
IEESaveArchive::IEESaveArchive()
{
}

// 0xC9A030
IEESaveArchive& IEESaveArchive::WriteString(const LString& str)
{
    DWORD dwLength = (DWORD)str.size();
    Write(&dwLength, sizeof(dwLength));
    Write(str.c_str(), dwLength);
    return *this;
}
