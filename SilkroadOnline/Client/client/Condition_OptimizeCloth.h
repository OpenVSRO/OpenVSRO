#pragma once

#include "Condition_Material.h"

// CharacterVisualChange::Condition_OptimizeCloth (RTTI
// .?AUCondition_OptimizeCloth@CharacterVisualChange@@, vftable 0x00D81C18, object extent 0x10). Direct
// base Condition_Material; adds nothing and overrides nothing (its vftable copies Condition_Material's
// slots). m_value = 5.
struct CharacterVisualChange::Condition_OptimizeCloth : public CharacterVisualChange::Condition_Material
{
    // 0x4E83F0: base ctors zero the fields; this sets m_value = 5.
    Condition_OptimizeCloth();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_OptimizeCloth) == (sizeof(void*) == 8 ? 24 : 0x10));
