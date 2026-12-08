#pragma once

#include <winsock2.h>
#include <windows.h>

#include "DataDrivenGameWorld.h"

class CGObjPC;

struct RefGameWorld;

// GameWorld_Normalize_A.h: CGameWorld_Normalize_A (vftable 0xB01DCC, 58 slots), a data driven
// game world without members of its own. Its constructor (0x60BAA0) and destructor (0x60BB20,
// slot 0 0x60BB00) are the compiler's. Its own slots only call the CDataDrivenGameWorld ones
// (the one-instruction ones are jumps).
class CGameWorld_Normalize_A : public CDataDrivenGameWorld
{
public:
    // CGameWorld_Normalize_A::vf04 (0x60BBC0)
    virtual int Release();                                                          // 4
    // CGameWorld_Normalize_A::vf16 (0x60BBA0)
    virtual void Update();                                                          // 16
    // CGameWorld_Normalize_A::vf17 (0x60BBB0)
    virtual BYTE CloseLayer(WORD wLayerID);                                         // 17
    // CGameWorld_Normalize_A::vf20 (0x60BBD0): the base result as a WORD.
    virtual DWORD CheckEnter(CGObjPC* pPC, WORD wLayerID);                          // 20
    // CGameWorld_Normalize_A::vf21 (0x60BBF0)
    virtual BOOL CanEnter(CGObjPC* pPC, DWORD* pdwResult);                          // 21
    // CGameWorld_Normalize_A::vf47 (0x60BB80): the base result as a bool (al; the upper bytes
    // of eax are the base's).
    virtual BYTE CheckWorldLayer(const WORD* pwWorldLayer);                         // 47
    // CGameWorld_Normalize_A::vf55 (0x60BB70)
    virtual void LoadParams(const RefGameWorld* pRef);                              // 55
};
