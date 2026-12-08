#pragma once

#include <windows.h>

// SIFTDefState: one open #ifdef block of the .ift preprocessor (IFTVariable.cpp, g_sDefState).
// No RTTI; name ours, the field name nDirective follows the original assert text "s.d == EN_IFDEF".
struct SIFTDefState
{
    int  nDirective;    // +0 EN_IFDEF (1) when pushed, EN_ELSE (2) after its #else
    bool bActive;       // +4 the lines of the current branch are kept
};
C_ASSERT(sizeof(SIFTDefState) == 8);
