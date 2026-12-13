// Forced include (/FI) of the client objects in build.cmd DIFF=1 only (VC++ 14.43, the compiler
// of the 2026 sro_client.exe). The C_ASSERT layout checks of the port describe the 2011 client:
// they hold for VC++ 2005 and its library containers (std::string 0x1C, std::vector 0x10, ...),
// not for VC++ 14.43's (0x18, 0x0C, ...). In this build they check nothing; the layouts the
// compiler gives are the ones that are compared.
#pragma once
#ifndef BSLIB_VC143COMPAT_H
#define BSLIB_VC143COMPAT_H

#if _MSC_VER < 1900
#error BSLib/Vc143Compat.h is for the VC++ 14.43 build (build.cmd DIFF=1) only.
#endif

// winnt.h, intsafe.h and strsafe.h define C_ASSERT unconditionally, so they are included first
// and C_ASSERT replaced after (STRSAFE_NO_DEPRECATE: strsafe.h does not deprecate strcpy & co.).
#include <winsock2.h>
#include <windows.h>
#include <intsafe.h>
#define STRSAFE_NO_DEPRECATE
#include <strsafe.h>
#undef C_ASSERT
#define C_ASSERT(e) typedef char __C_ASSERT__[1]

#endif // BSLIB_VC143COMPAT_H
