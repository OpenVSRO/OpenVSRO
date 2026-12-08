#pragma once

#include <windows.h>
#include <vector>

#include "BSLib/BSDebug.h"
#include "GameSingleton.h"
#include "SR_GameServer/Object/GObj.h"
#include "BSLib/SingletonT.h"

class CMsg;
class CGObjChar;
class CGMsgFilter;

// 0xD6A8F8
#define g_pGMsgFilter (CSingletonT<CGMsgFilter>::ms_pInstance)

// One rule of a filter: the opcodes of a state value. Mode 1 lists the opcodes that are refused
// (sub_427940), mode 0 the only ones that pass (sub_4279A0). 0x1C bytes, made with new.
class CGMsgFilterRule
{
public:
    typedef BOOL (CGMsgFilterRule::*CheckFunc)(WORD wOpcode);

    // sub_427870 (mode in ecx)
    CGMsgFilterRule(int nMode, int nIndex);

    // sub_4278E0 (rule in eax, opcode in bx): a listed opcode asserts and is added again.
    void AddOpcode(WORD wOpcode);
    BOOL Check(WORD wOpcode)                    { return (this->*m_pfnCheck)(wOpcode); }

private:
    BOOL IsNotListed(WORD wOpcode);             // sub_427940
    BOOL IsListed(WORD wOpcode);                // sub_4279A0

public:
    int                 m_nMode;        // +00
    int                 m_nIndex;       // +04 the state value
    std::vector<DWORD>  m_vecOpcodes;   // +08
    CheckFunc           m_pfnCheck;     // +18
};

C_ASSERT(FIELD_OFFSET(CGMsgFilterRule, m_vecOpcodes) == 0x08);
C_ASSERT(FIELD_OFFSET(CGMsgFilterRule, m_pfnCheck) == 0x18);
C_ASSERT(sizeof(CGMsgFilterRule) == 0x1C);

// The rules of one state of a character, by its value (NULL: everything passes).
class CGMsgFilterEntry
{
public:
    CGMsgFilterEntry();                         // sub_427A00
    ~CGMsgFilterEntry();                        // sub_427A60

    // sub_427B80 (entry in eax, rule in edi): the slot of the rule's value must exist and be
    // free.
    void AddRule(CGMsgFilterRule* pRule);
    // sub_427B20 (entry in edi): a value outside the table asserts.
    BOOL Check(WORD wOpcode, BYTE byValue);

public:
    DWORD                           m_dw00;     // +00
    DWORD                           m_dw04;     // +04
    DWORD                           m_dw08;     // +08
    std::vector<CGMsgFilterRule*>   m_vecRules; // +0C
};

C_ASSERT(FIELD_OFFSET(CGMsgFilterEntry, m_vecRules) == 0x0C);
C_ASSERT(sizeof(CGMsgFilterEntry) == 0x1C);

// The packets a character may send in its states (the static object 0xCC3FE0, created by its
// dynamic initializer sub_427C60). The entries are kinds of states; Filter (sub_4296A0) checks
// the opcode of a packet against the states of the character.
class CGMsgFilter : public CSingletonT<CGMsgFilter>
{
public:
    enum { ENTRY_COUNT = 17 };

    // The body of sub_427C60
    CGMsgFilter();
    // sub_427D20 (CGMsgFilter::vf00 0x427D00 is the deleting destructor)
    virtual ~CGMsgFilter();                                                 // 0

    // sub_4296A0 (packet in ebx, character in esi): FALSE (after slot 358 of the character
    // was told) when a state refuses the opcode.
    BOOL Filter(CMsg* pMsg, CGObjChar* pChar);

private:
    // sub_427D90: the rules of the table.
    void Initialize();

public:
    CGMsgFilterEntry    m_aEntry[ENTRY_COUNT];  // +04
};

C_ASSERT(sizeof(CGMsgFilter) == 0x1E0);

// The static filter object (0xCC3FE0).
extern CGMsgFilter g_GMsgFilter;

// ---------------------------------------------------------------------------------------------
// Defined by the CGObjChar part (GS34 / GS36): the states the filter reads.

