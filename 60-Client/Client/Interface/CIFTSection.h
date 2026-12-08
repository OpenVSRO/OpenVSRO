#pragma once

// CIFTSection.h: a section of an interface-template (.ift) document (RTTI .?AVCIFTSection@@ :
// IInterfaceSection, vftable 0xDFA0E8, 3 slots). Holds a name, two fixed SIFTVariable members
// (a RECT and a FLOAT), a std::map of named child controls and a doubly-linked child list.
// Created by CIFTDocument::AddSection. Obj in CIFTSection.cpp (ctor 0xB3E5F0, dtor body 0xB3E3A0,
// deleting dtor 0xB3E6D0).

#include <windows.h>

#include "IInterfaceSection.h"
#include "CIFTControl.h"         // CIFTControl, SIFTVariable, LMap
#include "BSLib/PoolStl.h"              // LMap, LList, LString

class CIFTSection : public IInterfaceSection
{
public:
    // 0xB3E5F0
    CIFTSection();
    // 0xB3E3A0 (scalar deleting dtor 0xB3E6D0, slot 2)
    virtual ~CIFTSection();

    // --- IInterfaceSection overrides ---
    virtual void               GetControlNames(LList<LString>::Type* pOut);     // slot 0
    virtual IInterfaceControl* FindControl(const LString& strName);             // slot 1

    // 0xB3D7C0: non-virtual C-string twin of FindControl; NULL on a NULL name or a miss.
    CIFTControl* FindControlByName(const char* pszName);
    // 0xB3DEA0: create and append a control; NULL on a NULL/duplicate name.
    CIFTControl* AddControl(const char* pszName);

    // 0xB3E4D0: read the "{" .. "}" block of the section: one "\tname:TypeName" line per control,
    // each followed by the control's own block. Returns 0 at end of file.
    int ReadFromFile(IFileManager* pFileManager, HANDLE hFile);
    // 0xB3C770: write the "Section = name,\"rect\",\"float\"" line and every control in list order.
    int WriteToFile(IFileManager* pFileManager, HANDLE hFile);

public:
    LString      m_strName;         // +04 section name (assigned by CIFTDocument)
    SIFTVariable m_varRect;         // +20 fixed RECT variable
    SIFTVariable m_varFloat;        // +4C fixed FLOAT variable
    LMap<LString, CIFTControl*>::Type m_mapControls;    // +78 named child controls
    CIFTControl* m_pFirstControl;   // +84 child list head
    CIFTControl* m_pLastControl;    // +88 child list tail
};

C_ASSERT(sizeof(LMap<LString, CIFTControl*>::Type) == 0x0C);
C_ASSERT(FIELD_OFFSET(CIFTSection, m_strName) == 0x04);
C_ASSERT(FIELD_OFFSET(CIFTSection, m_varRect) == 0x20);
C_ASSERT(FIELD_OFFSET(CIFTSection, m_varFloat) == 0x4C);
C_ASSERT(FIELD_OFFSET(CIFTSection, m_mapControls) == 0x78);
C_ASSERT(FIELD_OFFSET(CIFTSection, m_pFirstControl) == 0x84);
C_ASSERT(FIELD_OFFSET(CIFTSection, m_pLastControl) == 0x88);
C_ASSERT(sizeof(CIFTSection) == 0x8C);
