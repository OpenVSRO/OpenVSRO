#pragma once

// SIFTVariable.h: the concrete interface-template variant variable (RTTI .?AUSIFTVariable@@ :
// IInterfaceVariable, vftable 0xDF9F38, 8 slots). A variant whose type tag is the base m_nType and
// whose payload m_pValue is a single element drawn from one of seven shared CMemPool globals
// (IFT001..IFT007). Obj in SIFTVariable.cpp (ctor 0xB364F0, dtor 0xB36560, deleting dtor 0xB365E0,
// SetType 0xB36380). The index misfiles SetType as a free function.

#include "IInterfaceVariable.h"
#include "EngineCommon/EngineMath.h"        // Vector2, Vector3, Vector4 (the RECT variant element)


// Variant type tags (base m_nType). The type-name table off_ED0A00 confirms the order.
enum EIFTVarType
{
    IFT_INT     = 0,
    IFT_FLOAT   = 1,
    IFT_VECTOR2 = 2,
    IFT_VECTOR  = 3,
    IFT_VECTOR4 = 4,    // RECT
    IFT_DWORD   = 5,    // COLOR
    IFT_STRING  = 6,
    IFT_NONE    = -1,
};

struct SIFTVariable : public IInterfaceVariable
{
    // 0xB364F0. Defaults (-1, 0) match the operator[] default-construction the map does.
    SIFTVariable(int nType = IFT_NONE, char bFlag = 0);
    // 0xB36560 (scalar deleting dtor 0xB365E0, slot 6): SetType(-1) frees the pooled value.
    virtual ~SIFTVariable();

    // Getter overrides (vtable slots 0..5); all return the one pooled value pointer.
    virtual int*           GetInt();        // slot 0
    virtual float*         GetFloat();      // slot 1
    virtual Vector2*       GetVector2();    // slot 2
    virtual Vector4*       GetVector4();    // slot 3
    virtual unsigned long* GetColor();      // slot 4
    virtual LString*       GetString();     // slot 5
    // slot 7 (a new virtual placed after the dtor)
    virtual Vector3*       GetVector3();

    // 0xB36380: free the current pooled element (per m_nType), then allocate a new one for nType.
    // POD elements are left uninitialised; the string element is default-constructed (quirk 3).
    void SetType(int nType);

    // 0xB367B0: parse the .ift text of the value (comma-separated numbers; a STRING is unescaped).
    // NULL reads as an empty text (all components 0).
    void SetFromString(const char* pszValue);
    // 0xB36F20: parse the double-quoted value that starts at psz; returns the text after its closing
    // quote.
    char* ReadQuotedValue(char* psz);
    // 0xB37030: the .ift text of the value ("%g" components separated by commas; a STRING escaped).
    LString ToString();
    // 0xB37730: ToString in double quotes.
    LString ToQuotedString();

    BYTE  m_bFlag;      // +24 ctor flag arg (write-only in these functions)
    void* m_pValue;     // +28 pooled element pointer (type selected by m_nType)
};

C_ASSERT(FIELD_OFFSET(SIFTVariable, m_bFlag) == 0x24);
C_ASSERT(FIELD_OFFSET(SIFTVariable, m_pValue) == 0x28);
C_ASSERT(sizeof(SIFTVariable) == 0x2C);

// NOTE: the copy of a SIFTVariable (compiler-generated, used by the std::map node) copies m_pValue
// shallowly -- source and copy share one pooled element and both dtors free it (BUG, original).
