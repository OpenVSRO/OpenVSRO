#pragma once
#include <windows.h>

// The existing client consumes an eight-byte WORD header and zlib-compressed monochrome bits.
int __cdecl RenderCaptcha(BYTE* buffer, long capacity, long width, long height,
    wchar_t* text, long, long, long rotation, long, long noise, long, long);
