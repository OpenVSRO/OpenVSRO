#pragma once

#include "Condition_Time.h"

// CharacterVisualChange::Condition_GameTime (RTTI .?AUCondition_GameTime@CharacterVisualChange@@, vftable
// 0x00D81BFC, object extent 0x20). Direct base Condition_Time; adds nothing and overrides nothing (its
// vftable copies Condition_Time's slots). m_value = 7. Owned by CObjTime as the current game-time window.
struct CharacterVisualChange::Condition_GameTime : public CharacterVisualChange::Condition_Time
{
    // 0x4E8390: base ctors zero the fields; this sets m_value = 7.
    Condition_GameTime();
};

C_ASSERT(sizeof(CharacterVisualChange::Condition_GameTime) == (sizeof(void*) == 8 ? 40 : 0x20));
