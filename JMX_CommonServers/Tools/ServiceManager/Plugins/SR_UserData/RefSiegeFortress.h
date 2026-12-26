#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// A SiegeFortress row (RTTI RefSiegeFortress, vftable 0x100A790C, 1 slot: Parse; 0xC0 bytes).
class RefSiegeFortress
{
public:
    // 0x1002AA10
    RefSiegeFortress();

    // 0x10027E90
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwFortressID; }

public:
    BYTE        m_byService;                // +4
    DWORD       m_dwFortressID;             // +8
    std::string m_strCodeName128;           // +C
    std::string m_strName;                  // +28
    std::string m_strNameID128;             // +44
    std::string m_strLinkedTeleportCodeName;// +60
    BYTE        m_byScale;                  // +7C
    WORD        m_wMaxAdmission;            // +7E
    BYTE        m_byMaxGuard;               // +80
    BYTE        m_byMaxBarricade;           // +81
    WORD        m_wTaxTargets;              // +82
    DWORD       m_dwRequestFee;             // +84
    std::string m_strCrestPath128;          // +88
    std::string m_strRequestNPCName128;     // +A4
};
