#pragma once

#include "Condition_TID.h"

// CharacterVisualChange::Condition_Item (RTTI .?AUCondition_Item@CharacterVisualChange@@, vftable
// 0x00D81B70, object extent 0x10). Direct base Condition_TID; adds nothing and overrides nothing (its
// vftable copies Condition_TID's slots). m_value = 1 (item kind).
struct CharacterVisualChange::Condition_Item : public CharacterVisualChange::Condition_TID
{
    // 0x4E81F0: base ctors zero the fields; this sets m_value = 1.
    Condition_Item();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_Item) == (sizeof(void*) == 8 ? 24 : 0x10));
