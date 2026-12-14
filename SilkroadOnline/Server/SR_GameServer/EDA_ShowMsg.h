#pragma once
#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>
#include "SR_GameServer/ED_Job.h"

class CMsg;
class CGObjMob;

// EDA_SpawnGObj (vftable 0xAF719C, 0x288 bytes; the constructor is inlined in ED_Job::Read).
struct EDA_SpawnGObj : public ED_Action
{
public:
    enum { MAX_REF_OBJ = 140 };

    EDA_SpawnGObj() : m_by26C(0), m_dw270(0), m_by274(0)
    {
#ifdef _WIN64
        m_pSpawnedObject = NULL;
#endif
    }

    // Runtime ownership is separate from the fixed-width action packet on AMD64.
    CGObjMob* GetSpawnedObject() const
    {
#ifdef _WIN64
        return m_pSpawnedObject;
#else
        return reinterpret_cast<CGObjMob*>(m_dw278);
#endif
    }
    void SetSpawnedObject(CGObjMob* pObject)
    {
#ifdef _WIN64
        m_pSpawnedObject = pObject;
#else
        m_dw278 = reinterpret_cast<DWORD>(pObject);
#endif
    }

    // EDA_SpawnGObj::vf00 (0x5224B0)
    virtual BOOL Write(CMsg* pMsg);                                         // 0
    // EDA_SpawnGObj::vf01 (0x522700)
    virtual BOOL Read(CMsg* pMsg);                                          // 1

public:
    ED_POS  m_Pos;                      // +008
    BYTE    m_byKind;                   // +018 0 or 1
    BYTE    m_by19;                     // +019
    DWORD   m_dwMode;                   // +01C kind 0: 0 or 1
    BYTE    m_by20;                     // +020 kind 0, mode 0
    BYTE    m_ab21[3];                  // +021 (BUILD: layout, m_byCount is at +024)
    BYTE    m_byCount;                  // +024 mode 1: the number of m_adwRefObj; mode 0: a value
    BYTE    m_by25;                     // +025 mode 0
    DWORD   m_adwRefObj[MAX_REF_OBJ];   // +028 mode 1
    BYTE    m_byPosMode;                // +258 0: m_Pos2 follows
    ED_POS  m_Pos2;                     // +25C
    BYTE    m_by26C;                    // +26C
    WORD    m_w26E;                     // +26E
    DWORD   m_dw270;                    // +270 read as DWORD, written as BYTE
    BYTE    m_by274;                    // +274
    DWORD   m_dw278;                    // +278
    DWORD   m_dw27C;                    // +27C kind 1
    BYTE    m_by280;                    // +280 kind 1
    WORD    m_w282;                     // +282 kind 1
    BYTE    m_by284;                    // +284 kind 1
#ifdef _WIN64
    CGObjMob* m_pSpawnedObject;         // local only; excluded from Read/Write
#endif
};

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_Pos) == (sizeof(void*) == 8 ? 16 : 0x08));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byKind) == (sizeof(void*) == 8 ? 32 : 0x18));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dwMode) == (sizeof(void*) == 8 ? 36 : 0x1C));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byCount) == (sizeof(void*) == 8 ? 44 : 0x24));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_adwRefObj) == (sizeof(void*) == 8 ? 48 : 0x28));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_byPosMode) == (sizeof(void*) == 8 ? 608 : 0x258));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_Pos2) == (sizeof(void*) == 8 ? 612 : 0x25C));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dw270) == (sizeof(void*) == 8 ? 632 : 0x270));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_dw27C) == (sizeof(void*) == 8 ? 644 : 0x27C));

C_ASSERT(FIELD_OFFSET(EDA_SpawnGObj, m_by284) == (sizeof(void*) == 8 ? 652 : 0x284));

C_ASSERT(sizeof(EDA_SpawnGObj) == (sizeof(void*) == 8 ? 664 : 0x288));

// EDA_ShowMsg (vftable 0xAF7190, 0x1C bytes).
struct EDA_ShowMsg : public ED_Action
{
public:
    enum { MAX_TEXT = 10 };

    // EDA_ShowMsg::ctor (0x522A10)
    EDA_ShowMsg();

    // EDA_ShowMsg::vf00 (0x522A60)
    virtual BOOL Write(CMsg* pMsg);                                         // 0
    // EDA_ShowMsg::vf01 (0x522BF0)
    virtual BOOL Read(CMsg* pMsg);                                          // 1

public:
    BYTE                        m_by08;     // +08
    std::vector<std::string>    m_vecText;  // +0C
};

C_ASSERT(FIELD_OFFSET(EDA_ShowMsg, m_by08) == (sizeof(void*) == 8 ? 16 : 0x08));

C_ASSERT(FIELD_OFFSET(EDA_ShowMsg, m_vecText) == (sizeof(void*) == 8 ? 24 : 0x0C));

C_ASSERT(sizeof(EDA_ShowMsg) == (sizeof(void*) == 8 ? 48 : 0x1C));

// The actions are freed through their common base, which has no virtual destructor: the binary
// hands them to free and leaks the texts of an EDA_ShowMsg. A show-message action, the only one
// with members to destroy, is deleted through its own type.
inline void EDA_Delete(ED_Action* pAction)
{
    EDA_ShowMsg* pShowMsg = dynamic_cast<EDA_ShowMsg*>(pAction);
    if (pShowMsg)
    {
        delete pShowMsg;
        return;
    }
    delete pAction;
}
