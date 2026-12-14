#pragma once

// NPCChatData.h: CNPCChatData, one row of npcchat.txt (the two speech-bubble texts of an NPC).
// Obj NPCChatData.cpp (0x97B6C0..0x97B840; SetOwnerID 0x97B600 lies in the MessageTipData.cpp
// range before it). Created and read by the data loader 0x952890 (GlobalDataManager.cpp, data
// type 21: new 0x5C): the owner code name Read returns is looked up among the objects (0x9461A0);
// found, its ID goes to SetOwnerID and the row is filed under it, else the row is deleted.

#include <windows.h>

// NPCChatRecord.h: SNPCChatRecord, the data part of CNPCChatData (NPCChatData.h). No RTTI; name
// ours, member names from the npcchat.txt header ("//Service OwnerCodeName_128 msg1_strid_128
// msg2_strid_128"). Implicit constructor 0x97B610 (out-of-line copy without caller, in the
// MessageTipData.cpp range; inlined in CNPCChatData's), destructor inline.


#include "BSLib/PoolStl.h"          // LWString

// SNPCChatRecord (0x58)
struct SNPCChatRecord
{
    DWORD       dwOwnerID;          // +00 the owner's object ID (set by the loader, SetOwnerID)
    LWString    strOwnerCodeName;   // +04 OwnerCodeName_128 (NPC code name)
    LWString    strMsg1StrID;       // +20 msg1_strid_128 (text table key)
    LWString    strMsg2StrID;       // +3C msg2_strid_128 (text table key)
};

C_ASSERT(FIELD_OFFSET(SNPCChatRecord, strMsg1StrID) == (sizeof(void*) == 8 ? 40 : 0x20));
C_ASSERT(sizeof(SNPCChatRecord) == (sizeof(void*) == 8 ? 104 : 0x58));

class CStringProcessW;
struct STRING_SEPARATORS_W;

// CNPCChatData (vftable 0xDE113C, 1 slot), size 0x5C.
class CNPCChatData
{
public:
    // 0x97B7F0 (the owner ID is not initialised)
    CNPCChatData();
    // 0x97B6C0 (scalar deleting dtor 0x97B820)
    virtual ~CNPCChatData();                                                    // 0

    // 0x97B600.
    void SetOwnerID(DWORD dwOwnerID);
    // 0x97B5F0 (folded "this + 4"): the record.
    SNPCChatRecord* GetData() { return &m_Data; }
    // 0x97B6D0: the three string columns after the Service column. Returns the owner code name.
    LWString* Read(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

public:
    SNPCChatRecord m_Data;      // +04
};

C_ASSERT(sizeof(CNPCChatData) == (sizeof(void*) == 8 ? 112 : 0x5C));
