#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SMagicAttributeText (no RTTI, name ours): the text keys of an avatar / set magic attribute - the
// attribute's code name (MATTR_*), the text key of its name and the text key of its unit. sizeof
// 0x54. The 28 known attributes are a function-static table of FindAvatarAttributeDescription
// (0x00EE9B68, guard bit 0x00EEA498, destroyed at exit by 0xD7C2B0); the last entry is empty.
struct SMagicAttributeText
{
    LWString strAttrName;    // +0x00 the attribute (empty: no description)
    LWString strNameKey;     // +0x1C the text key of its name
    LWString strUnitKey;     // +0x38 the text key of its unit
};
C_ASSERT(offsetof(SMagicAttributeText, strNameKey) == (sizeof(void*) == 8 ? 32 : 0x1C));
C_ASSERT(offsetof(SMagicAttributeText, strUnitKey) == (sizeof(void*) == 8 ? 64 : 0x38));
C_ASSERT(sizeof(SMagicAttributeText) == (sizeof(void*) == 8 ? 96 : 0x54));

// 0x669E20 (cdecl): the text keys of the attribute strAttrName; the empty last entry when it is not
// one of the known attributes.
const SMagicAttributeText* __cdecl FindAvatarAttributeDescription(LWString strAttrName);

// 0x66A8C0 (cdecl): the line of the attribute strAttrName with the value dwValue in the range
// wMin .. wMax: "<name> <value> <unit>" (a percent value for the attributes other than strength,
// intellect, HP and MP); bDetailed adds the place of the value in the range as "(+<n>%)". Empty when
// the attribute has no description.
LWString __cdecl FormatAvatarAttributeDescription(LWString strAttrName, WORD wMax, WORD wMin, DWORD dwValue,
                                                  bool bDetailed);
