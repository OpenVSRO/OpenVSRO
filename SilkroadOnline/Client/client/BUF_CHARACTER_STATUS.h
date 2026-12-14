#pragma once
#include "sDataStream.h"

// The status names of the BUF_CHARACTER_STATUS streams (the NAME of "[BCS1:NAME,...]", the key of
// SItemExtraData::FindStream): static LStrings this header gives every unit that includes it, e.g.
// 0x00EB78E8 / 0x00EB7904 of CIFSlotWithHelp.cpp (static initialisers 0xD6BD20 / 0xD6BD40) and
// 0x00EC3860 / 0x00EC387C of CNetProcessThird.cpp (0xD75B00 / 0xD75B20).
static const LString s_strBufStatusInvalid("INVALID");
static const LString s_strBufStatusIncInventorySize("INC_INVENTORY_SIZE");   // the inventory extension

// BUF_CHARACTER_STATUS ('BCS1'): the "[BCS1:NAME,A|P,VALUE,V1,V2,V3,V4,V5]" stream; the five status
// values go into m_vecStatus. RTTI .?AUBUF_CHARACTER_STATUS@@, vftable 0xDD2898. Constructor 0x82ECA0,
// destructor body 0x82ED00 (the vector, then the base string).
struct BUF_CHARACTER_STATUS : public sDataStream
{
public:
    // 0x82ECA0
    BUF_CHARACTER_STATUS()
    {
        m_dw04 = 'BCS1';
    }

    // vftable slot 1, 0x82F740.
    virtual BOOL Parse(const LString& strData, int* pnPos);

    int                  m_nValue;      // +0x28
    LVector<int>::Type   m_vecStatus;   // +0x2C
};

C_ASSERT(offsetof(BUF_CHARACTER_STATUS, m_nValue) == (sizeof(void*) == 8 ? 56 : 0x28));
C_ASSERT(offsetof(BUF_CHARACTER_STATUS, m_vecStatus) == (sizeof(void*) == 8 ? 64 : 0x2C));
C_ASSERT(sizeof(BUF_CHARACTER_STATUS) == (sizeof(void*) == 8 ? 88 : 0x3C));
