#pragma once
#include <winsock2.h>
#include <windows.h>
#include <vector>

namespace AI
{

// ---------------------------------------------------------------------------------------------
// AI::CFactoryObj / AI::CAIMsg (vftables 0xAF9658 / 0xAF9668; AIMsg.cpp), the reference counted
// AI messages of CGameAI's factory (+9C). A message is a type (+10) and a byte stream (+18 read
// position, +1C size, +20 data, 256 bytes) that the handlers read while +12 is set.

class CFactoryObj
{
public:
    // Inlined by AI::CAIMsg::ctor (0x54A730): +04 .. +0C 0.
    CFactoryObj()
        : m_dw04(0), m_nRefCount(0), m_pFactory(NULL)
    {
    }
    // AI::CFactoryObj::scalar_deleting_dtor (0x54A710)
    virtual ~CFactoryObj() {}                                                   // 0
    // vf01 (0x54A6C0): +04 .. +0C 0; 0.
    virtual int Init();                                                         // 1
    // vf02 (0x54A6D0): one reference less (asserts at 0); the last one gives the object back
    // to its factory. The references left.
    virtual LONG Release();                                                     // 2

public:
    DWORD           m_dw04;                 // +04
    LONG            m_nRefCount;            // +08
    void*           m_pFactory;             // +0C
};

}  // namespace AI
