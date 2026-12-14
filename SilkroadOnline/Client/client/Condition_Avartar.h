#pragma once

#include "Condition_VisualSlot.h"

// CharacterVisualChange::Condition_Avartar (RTTI .?AUCondition_Avartar@CharacterVisualChange@@, vftable
// 0x00D81B8C, object extent 0x14). Direct base Condition_VisualSlot; adds nothing and overrides nothing
// (its vftable copies Condition_VisualSlot's slots). m_value = 2 (avatar kind). Original spelling.
struct CharacterVisualChange::Condition_Avartar : public CharacterVisualChange::Condition_VisualSlot
{
    // 0x4E8240: base ctors zero the fields; this sets m_value = 2.
    Condition_Avartar();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_Avartar) == (sizeof(void*) == 8 ? 32 : 0x14));
