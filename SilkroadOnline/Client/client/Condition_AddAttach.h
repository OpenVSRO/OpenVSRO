#pragma once

#include "Condition_ItemCodeName.h"

// CharacterVisualChange::Condition_AddAttach (RTTI .?AUCondition_AddAttach@CharacterVisualChange@@,
// vftable 0x00D81BE0, object extent 0x10). Direct base Condition_ItemCodeName; adds nothing and
// overrides nothing (its vftable copies Condition_ItemCodeName's slots). m_value = 4.
struct CharacterVisualChange::Condition_AddAttach : public CharacterVisualChange::Condition_ItemCodeName
{
    // 0x4E8340: base ctors zero the fields; this sets m_value = 4.
    Condition_AddAttach();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_AddAttach) == (sizeof(void*) == 8 ? 24 : 0x10));
