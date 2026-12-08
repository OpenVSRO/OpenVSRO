#include "CEFGlobal.h"

// 0xCAFD30
CEFGlobal::CEFGlobal()
{
    // The vftable store at +0x00 is the compiler-installed vptr; the original body does nothing else.
}

// 0xCAFD40
CEFGlobal::~CEFGlobal()
{
    // Reset the vftable only. No members to release.
}
