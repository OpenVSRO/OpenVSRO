#pragma once

// The IJG libjpeg 6b API (10-Library/ThirdParty/jpeg-6b, statically linked as in the original) for C++ sources
// that also include <windows.h>:
//  - jpeglib.h has no extern "C" guard of its own;
//  - XMD_H keeps jmorecfg.h from redeclaring INT16/INT32 (basetsd.h has them; INT32 int vs long);
//  - FAR is re-#defined by jmorecfg.h (to nothing, as windows.h already makes it).
// jconfig.h (jconfig.vc) types boolean as unsigned char like rpcndr.h, so the struct layouts match the
// library objects.
#include <windows.h>
#include <stdio.h>    // FILE (jpeg_stdio_dest)

#ifndef XMD_H
#define XMD_H
#endif
#undef FAR

extern "C"
{
#include "jpeglib.h"
}
