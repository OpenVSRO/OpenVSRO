#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include "BSLib/PoolStl.h"        // LVector, LString
#include "SGachaExprToken.h"

// CGachaFreeParam (RTTI .?AVCGachaFreeParam@@, vftable 0xDD28A8, 1 slot = the scalar deleting destructor; sizeof
// 0x14 -- the data row reader (CGhachaItemSetData::ReadItemCategoryRecord) allocates 0x14 bytes): the parsed terms of
// the free-gacha expression text of an item set row. No base class.
class CGachaFreeParam
{
public:
    // 0x8308F0; scalar deleting thunk 0x830A50 (slot 0, frees with CRT free): frees every term (each was allocated
    // by ParseExpressionText with operator new, which is malloc in this CRT), then the vector.
    virtual ~CGachaFreeParam();

    // 0x830720: the vptr, an empty term list.
    CGachaFreeParam();

    // 0x830A70: when the text holds "[BIIV]", parse every "<...>" term of it (0x82FF90) and keep it unless a kept
    // term with the same letter (and, for 'M', the same code) exists.
    void ParseExpressionText(const LString* pstrText);

public:
    LVector<SGachaExprToken*>::Type  m_terms;   // +0x04 the kept terms (raw allocations)

private:
    CGachaFreeParam(const CGachaFreeParam&);              // not defined; no copy reached in the original
    CGachaFreeParam& operator=(const CGachaFreeParam&);   // not defined
};

C_ASSERT(sizeof(CGachaFreeParam) == (sizeof(void*) == 8 ? 32 : 0x14));
C_ASSERT(offsetof(CGachaFreeParam, m_terms) == (sizeof(void*) == 8 ? 8 : 0x04));
