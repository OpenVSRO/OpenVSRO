#pragma once

#include <windows.h>
#include <string>

class CRefDataParser;

// A QuestData row (RTTI RefQuest, vftable 0x100A78EC, 1 slot: Parse; 0xD0 bytes). The Service
// and the description columns are read and dropped.
class RefQuest
{
public:
    // 0x1002A810
    RefQuest();

    // 0x10027990
    virtual bool Parse(CRefDataParser& parser);

    DWORD GetRefDataKey() const { return m_dwID; }

public:
    DWORD       m_dwID;                 // +4
    std::string m_strCodeName;          // +8
    BYTE        m_byLevel;              // +24
    std::string m_strNameString;        // +28  key of TextQuest
    std::string m_strPayString;         // +44
    std::string m_strContentsString;    // +60
    std::string m_strPayContents;       // +7C
    std::string m_strNoticeNPC;         // +98
    std::string m_strNoticeCondition;   // +B4
};
