#pragma once

// CIFTControl.h: a control inside an interface-template (.ift) section (RTTI .?AVCIFTControl@@ :
// IInterfaceControl, vftable 0xDFA098, 6 slots). Owns a std::map of named SIFTVariable values plus
// three cached pointers (Rect/Color/SubSection) and a doubly-linked sibling list under its owning
// CIFTSection. Created only by CIFTSection::AddControl (0xB3DEA0). Obj in CIFTControl.cpp (ctor
// 0xB3C020, dtor body 0xB3BE60, deleting dtor 0xB3C0F0). The index swaps ctor/dtor.

#include <windows.h>

#include "IInterfaceControl.h"
#include "SIFTVariable.h"            // SIFTVariable, LMap
#include "BSLib/PoolStl.h"                  // LMap, LList, LString

class CIFTSection;
class IFileManager;

class CIFTControl : public IInterfaceControl
{
public:
    // 0xB3C020
    CIFTControl();
    // 0xB3BE60 (scalar deleting dtor 0xB3C0F0, slot 5)
    virtual ~CIFTControl();

    // --- IInterfaceControl overrides (forward to the cached SIFTVariable getters) ---
    virtual Vector4*            GetRect();          // slot 0: m_pRect->GetVector4()
    virtual unsigned long*      GetColor();         // slot 1: m_pColor->GetColor()
    virtual LString*            GetSubSection();     // slot 2: m_pSubSection->GetString()
    virtual void                GetVariableNames(LList<LString>::Type* pOut);     // slot 3
    virtual IInterfaceVariable* FindVariable(const LString& strName);             // slot 4

    // 0xB3BF30: get or create the named variable, (re)type it and parse its value. Returns it.
    SIFTVariable* SetVariable(const char* pszName, int nType, const char* pszValue);
    // 0xB3B640: non-virtual C-string twin of FindVariable; NULL on a NULL name or a miss.
    SIFTVariable* FindVariableByName(const char* pszName);

    // 0xB3C110: read the "\t{" .. "\t}" block of the control: one "\t\tname=TYPE,\"value\"" line per
    // variable (Rect / Color / SubSection re-cache). Returns 0 at end of file.
    int ReadFromFile(IFileManager* pFileManager, HANDLE hFile);
    // 0xB3B270: write the control header line and its variables in name order.
    int WriteToFile(IFileManager* pFileManager, HANDLE hFile);

public:
    LMap<LString, SIFTVariable>::Type m_mapVariables;   // +3C named variables
    CIFTSection*  m_pParent;        // +48 owning section (set by AddControl, not the ctor)
    CIFTControl*  m_pNext;          // +4C next sibling
    CIFTControl*  m_pPrev;          // +50 previous sibling
    SIFTVariable* m_pRect;          // +54 cached "Rect" (RECT)
    SIFTVariable* m_pColor;         // +58 cached "Color" (COLOR)
    SIFTVariable* m_pSubSection;    // +5C cached "SubSection" (STRING)
};

C_ASSERT(sizeof(LMap<LString, SIFTVariable>::Type) == 0x0C);
C_ASSERT(FIELD_OFFSET(CIFTControl, m_mapVariables) == 0x3C);
C_ASSERT(FIELD_OFFSET(CIFTControl, m_pParent) == 0x48);
C_ASSERT(FIELD_OFFSET(CIFTControl, m_pRect) == 0x54);
C_ASSERT(FIELD_OFFSET(CIFTControl, m_pSubSection) == 0x5C);
C_ASSERT(sizeof(CIFTControl) == 0x60);
