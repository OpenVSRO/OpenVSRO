#pragma once
#include <winsock2.h>
#include <windows.h>
#include <map>
#include <string>

// GameTrigger.h: the game triggers of the game worlds (CGameTriggerCommon 0xB07E4C and its
// events / conditions / actions, the trigger variables and the parameters of an action). Only
// the members of the ported chunks are defined; the layouts past the known fields and the
// other slots come with later chunks.

// ---------------------------------------------------------------------------------------------
// CGameTriggerCommon (vftable 0xB07E4C, 3 slots): the base of CGameTriggerEvent,
// CGameTriggerCondition and CGameTriggerAction.

struct RefTriggerCommon;

class CGameTriggerCommon
{
public:
    // sub_67D100 (__stdcall; the constructors of CGameTriggerAction / ...Condition / ...Event):
    // the members, then Clear (slot 1, called directly).
    CGameTriggerCommon();
    // CGameTriggerCommon::dtor (0x67D180; scalar deleting 0x67D2D0): Clear (called directly),
    // then the strings.
    virtual ~CGameTriggerCommon();                                          // 0
    // CGameTriggerCommon::vf01 (0x67D220): both strings cleared, the TIDs 0.
    virtual void Clear();                                                   // 1
    // CGameTriggerCommon::vf02 (0x67D250): the code name and the object name of the common row
    // and the low bytes of its four TIDs; 1. A TID above 0x100 is asserted, then 0 (the names
    // are copied already). 0 for NULL.
    virtual int SetFromRef(const RefTriggerCommon* pRef);                   // 2

public:
    std::string     m_strName;      // +04 CodeName128
    std::string     m_str20;        // +20 ObjName128
    union
    {
        BYTE        m_abTID[4];     // +3C the four TIDs of the common row
        DWORD       m_dw3C;         // +3C as one DWORD: the event type of an event (key of the
                                    //     event map)
    };
};

C_ASSERT(FIELD_OFFSET(CGameTriggerCommon, m_str20) == 0x20);

C_ASSERT(FIELD_OFFSET(CGameTriggerCommon, m_dw3C) == 0x3C);

C_ASSERT(sizeof(CGameTriggerCommon) == 0x40);

struct RefTriggerConditionParam;
struct RefTriggerActionParam;

// ---------------------------------------------------------------------------------------------
// A parameter of a trigger action or condition (the vf05 readers of the CGameTriggerAction_*
// classes, CGameTriggerCondition::LoadParams): the last three strings of a RefKeyValue4Str row
// (ValueCodeName128 / Value / Type of RefTriggerActionParam / RefTriggerConditionParam +0x20),
// the value read according to its type name. 0x54 bytes (operator new 0x54).

struct CGameTriggerParam
{
    CGameTriggerParam() {}
    // sub_68FF30 (__stdcall; CGameTriggerCondition::LoadParams): the three strings of the row.
    explicit CGameTriggerParam(const RefTriggerConditionParam& src);
    // sub_6825B0 (__stdcall; CGameTriggerAction::LoadParams): the same for an action parameter
    // row.
    explicit CGameTriggerParam(const RefTriggerActionParam& src);

    // sub_6826E0 (parameter in eax, float pushed): type "FLOAT32" (CompareStringA, system
    // locale, case-sensitive): atof of the value; 1, else 0.
    int GetFloat(float* pfOut) const;
    // sub_682750 (parameter in eax, string pushed): type "STRING": the value; 1, else 0.
    int GetString(std::string* pstrOut) const;
    // sub_682670 (parameter in eax, int pushed; chunk 111): type "INT32" (CompareStringA 0x400,
    // flags 0; the literal's length first): atol of the value; 1, else 0.
    int GetInt(int* pnOut) const;


    std::string     m_strName;      // +00
    std::string     m_strValue;     // +1C
    std::string     m_strType;      // +38
};

C_ASSERT(FIELD_OFFSET(CGameTriggerParam, m_strValue) == 0x1C);

C_ASSERT(FIELD_OFFSET(CGameTriggerParam, m_strType) == 0x38);

C_ASSERT(sizeof(CGameTriggerParam) == 0x54);

class CGameTriggerEvent;

class CGameTriggerVariable;

// The trigger events of a game world layer by event type (CGameWorldLayer +0xD0; filled by
// CGameTrigger::LoadEvents, fired by CGameTrigger::FireEvents).
typedef std::multimap<DWORD, CGameTriggerEvent*> GameTriggerEventMap;

// The trigger variables by CodeName128 (CGameTrigger +0x160, CGameWorldLayer +0xE8, CGameWorld
// +0x40; CGameTriggerVariable::LoadVariables).
typedef std::map<std::string, CGameTriggerVariable*> GameTriggerVariableMap;

// The scope test of the variable lookups (CGameWorld::FindTriggerVariable,
// CGameWorldLayer::FindTriggerVariable): CompareStringA, user default locale (0x400),
// case-sensitive; the length of the literal is taken first.
inline BOOL TriggerScope_Equals(const std::string& strScope, const char* pszScope)
{
    int nLenScope = lstrlenA(pszScope);
    int nLen = lstrlenA(strScope.c_str());
    return CompareStringA(0x400, 0, strScope.c_str(), nLen, pszScope, nLenScope) == CSTR_EQUAL;
}
