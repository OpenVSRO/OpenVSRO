#pragma once

#include "CharacterVisualChange.h"

// CharacterVisualChange::CObjItem (RTTI .?AVCObjItem@CharacterVisualChange@@, vftable 0xD81C5C, object
// extent 0x10). Factory type id 1. Owns a Condition_Item. Overrides the two abstract factory slots
// plus BuildVisualOutput (2) / AcceptRequest (3) / RejectSecondaryRequest (4): the item visual depends
// on the character's equipment in a weapon slot.
class CharacterVisualChange::CObjItem : public CharacterVisualChange::CObject
{
public:
    CObjItem();   // 0x4E9A50 (base ctor zeroes the fields; this installs the CObjItem vftable)

    virtual int         BuildVisualOutput(const CCObjCharacter* pChar, VisualOutput* pOut);  // slot 2, 0x4EA960
    virtual int         AcceptRequest(const CCObjCharacter* pChar);                          // slot 3, 0x4E8830
    virtual int         RejectSecondaryRequest(const CCObjCharacter* pChar);                 // slot 4, 0x4E8870
    virtual Condition*  CreateCondition();                                            // slot 5, 0x4E9A70
    virtual VisualData* CreateVisualData();                                           // slot 6, 0x4EA260
};

C_ASSERT(sizeof(CharacterVisualChange::CObjItem) == (sizeof(void*) == 8 ? 32 : 0x10));
