#pragma once

#include <windows.h>                // DWORD, C_ASSERT
#include <stddef.h>                 // offsetof

// SAlchemyMaterial: one material of the manufacturing recipe (TypeID 3/3/11/3) in CIFAlchemyProcess's
// material table (no RTTI, name ours). A heap object (::operator new 8, freed with free by
// CIFAlchemyProcess::ClearItemCache) keyed by the material's code name (the recipe's param string).
struct SAlchemyMaterial
{
    DWORD dwRequired;   // +0x00 the pieces one operation needs (the recipe's param value)
    DWORD dwCount;      // +0x04 the pieces put into the window
};

C_ASSERT(offsetof(SAlchemyMaterial, dwCount) == 0x04);
C_ASSERT(sizeof(SAlchemyMaterial) == 0x08);
