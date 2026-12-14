#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::CObjTime (RTTI .?AVCObjTime@CharacterVisualChange@@, vftable 0xD81CFC, object
// extent 0x10). Factory type id 7. Owns a Condition_GameTime. Overrides the two factory slots plus
// RejectRequest (slot 1): on a game-time range transition it applies/restores the visual across every
// live character in the global list.
class CharacterVisualChange::CObjTime : public CharacterVisualChange::CObject
{
public:
    CObjTime();   // 0x4E9D20

    virtual int         RejectRequest(const Condition* pGameTime);   // slot 1, 0x4E93C0
    virtual Condition*  CreateCondition();                           // slot 5, 0x4E9D40
    virtual VisualData* CreateVisualData();                          // slot 6, 0x4EA490
};

C_ASSERT(sizeof(CharacterVisualChange::CObjTime) == (sizeof(void*) == 8 ? 32 : 0x10));
