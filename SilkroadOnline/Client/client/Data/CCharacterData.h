#pragma once

// CCharacterData.h: a static game-data record -- one row of the character/NPC/monster object table
// (characterdata_*.txt), sibling of CItemData / CTeleportBuilding. NOT a live-player snapshot: it
// holds no stats/skills/inventory collections and never touches g_pLocalPlayer. Parsed from a text
// line, registered in g_GlobalDataManager, looked up by id. RTTI .?AVCCharacterData@@, vftable
// 0xDE0FD8 (1 slot). Obj in CCharacterData.cpp (ctor 0x971C20, dtor body 0x971200, deleting dtor
// 0x971250, Parse 0x971450; the extension zero-init ctor 0x971AC0 is folded into the record ctor).

#include <windows.h>

#include "client/Data/SObjectDefinition.h"

class CStringProcessW;
struct STRING_SEPARATORS_W;

// The record embedded in CCharacterData: the shared SObjectDefinition base plus the character
// extension (rec +0x1C0..+0x28F). Field names past the base are ours (offset comments kept until
// the data tables name them); the COS reader (CCOSDataMgr.cpp) reads several of them rec-relative.
struct SCharacterRecord : public SObjectDefinition
{
    // 0x971AC0 (folded): chains the SObjectDefinition ctor, then zeroes the extension.
    SCharacterRecord();

    DWORD   dwExt1C0;           // +1C0 -> COS SCOSInfo.dwField08
    DWORD   dwExt1C4;           // +1C4
    DWORD   dwExt1C8;           // +1C8
    DWORD   dwExt1CC;           // +1CC
    BYTE    byExt1D0;           // +1D0
    BYTE    byPad1D1;           // +1D1
    WORD    wTypeExt1D2;        // +1D2 packed: b0 preserved (never set), b2-4=A&7, b5-6=C&3,
                                //      b7-10=D&0xF, b11-15=B
    BYTE    byExt1D4;           // +1D4
    BYTE    byExt1D5;           // +1D5
    BYTE    byExt1D6;           // +1D6
    BYTE    byPad1D7;           // +1D7
    WORD    wExt1D8;            // +1D8
    WORD    wPad1DA;            // +1DA
    DWORD   adwStat1DC[13];     // +1DC stats (COS reads 0x1E0/0x1E4/0x1F0/0x1F8 here)
    DWORD   adwItemList[10];    // +210 contributing item id list, 0-terminated (COS adwItemList)
    DWORD   adwExt238[10];      // +238 never written by Parse; ctor zeroes
    BYTE    byExt260;           // +260
    BYTE    byPad261[3];        // +261
    DWORD   adwExt264[10];      // +264 (COS 0x270 = hunger divisor ref)
    BYTE    byQuestMob;         // +28C set by Parse when CodeName starts with L"MOB_QT_"
    BYTE    byPad28D[3];        // +28D
};

C_ASSERT(FIELD_OFFSET(SCharacterRecord, dwExt1C0) == (sizeof(void*) == 8 ? 504 : 0x1C0));
C_ASSERT(FIELD_OFFSET(SCharacterRecord, adwItemList) == (sizeof(void*) == 8 ? 584 : 0x210));
C_ASSERT(FIELD_OFFSET(SCharacterRecord, byQuestMob) == (sizeof(void*) == 8 ? 708 : 0x28C));
C_ASSERT(sizeof(SCharacterRecord) == (sizeof(void*) == 8 ? 712 : 0x290));

class CCharacterData
{
public:
    // 0x971C20
    CCharacterData();
    // 0x971200 (scalar deleting dtor 0x971250)
    virtual ~CCharacterData();                                                 // 0

    // 0x971210 (inline)
    SCharacterRecord* GetRecord() { return &m_record; }

    // 0x971450: reads the shared columns then the character extension (the caller, 0x93EC90,
    // takes the ID from the record).
    void Parse(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    // +04: compiler padding after the vptr (the record holds __int64 members, so the class is
    // 8-aligned and MSVC pads the vfptr to 8); never written.
    SCharacterRecord    m_record;       // +08
};

C_ASSERT(FIELD_OFFSET(CCharacterData, m_record) == 0x08);
C_ASSERT(sizeof(CCharacterData) == (sizeof(void*) == 8 ? 720 : 0x298));
