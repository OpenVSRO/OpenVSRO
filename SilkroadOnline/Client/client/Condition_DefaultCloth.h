#pragma once

#include "Condition_TID.h"

// CharacterVisualChange::Condition_DefaultCloth (RTTI .?AUCondition_DefaultCloth@CharacterVisualChange@@,
// vftable 0x00D81BA8, object extent 0x10). Direct base Condition_TID; adds nothing and overrides nothing.
// m_value = 2 (same value as Condition_Avartar, while the loader type id is 6). Original spelling kept.
struct CharacterVisualChange::Condition_DefaultCloth : public CharacterVisualChange::Condition_TID
{
    // 0x4E8290: base ctors zero the fields; this sets m_value = 2.
    Condition_DefaultCloth();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_DefaultCloth) == (sizeof(void*) == 8 ? 24 : 0x10));
