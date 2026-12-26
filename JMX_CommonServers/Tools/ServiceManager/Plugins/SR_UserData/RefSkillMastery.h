#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// A SkillMasteryData row (RTTI RefSkillMastery, vftable 0x100A78E4, 1 slot: Parse; 0xA0 bytes).
// The second column (the Korean name) is read and dropped.
class RefSkillMastery
{
public:
    // 0x1002A770
    RefSkillMastery();

    // 0x10027820
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwID; }

public:
    DWORD       m_dwID;                 // +4
    std::string m_strNameCode;          // +8   key of the text tables (UIIT_...)
    DWORD       m_dwGroupNum;           // +24
    std::string m_strDescCode;          // +28
    std::string m_strTabNameCode;       // +44
    DWORD       m_dwTabID;              // +60
    BYTE        m_bySkillToolTipType;   // +64
    BYTE        m_abyWeaponType[3];     // +65
    std::string m_strIcon;              // +68
    std::string m_strFocusIcon;         // +84
};
