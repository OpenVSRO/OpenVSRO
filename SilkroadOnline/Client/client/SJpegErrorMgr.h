#pragma once

#include <setjmp.h>
#include "JpegLibInclude.h"   // jpeg_error_mgr

// SJpegErrorMgr (0xC4): the libjpeg error manager of the screenshot writer (jpegfile.cpp): the standard
// manager whose error_exit (JpegErrorExit 0xBAA5C0) long-jumps back to the setjmp of the caller instead
// of exit(). No RTTI; the original is the usual "my_error_mgr" of the libjpeg example.
struct SJpegErrorMgr
{
    jpeg_error_mgr pub;             // +0x00 the standard manager (jpeg_std_error)
    jmp_buf        setjmp_buffer;   // +0x84 the return point of a fatal error
};

C_ASSERT(sizeof(jpeg_error_mgr) == (sizeof(void*) == 8 ? 168 : 0x84));
C_ASSERT(sizeof(SJpegErrorMgr) == (sizeof(void*) == 8 ? 432 : 0xC4));
