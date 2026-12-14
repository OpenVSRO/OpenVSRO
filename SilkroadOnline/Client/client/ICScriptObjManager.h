#pragma once

// ICScriptObjManager.h: CICScriptObjManager. Original obj: "D:\vss-od\Silkroad\Client\client\"
// icscriptobj.cpp (0x9E2320..0x9E9B60; the manager's create / delete 0x9E36F0 / 0x9E48C0 lie inside
// the anchored range, its constructor and table 0x9E5240..0x9E9AB0 right after it). One class per
// file: the script object class itself gets ICScriptObj.h.

#include <windows.h>

#include "BSLib/PoolStl.h"      // the client's containers use the pooled allocator

class CICScriptObj;             // CICScriptObj.h

// CICScriptObjManager (vftable 0xDE4648, 1 slot), size 0x3C. One global instance
// (g_ICScriptObjManager 0xEF1CF8, dynamic initializer 0xD76800, atexit 0xD7D130). It keeps the
// live script objects by id and the table of the animation names (ANI_*) a script can use.
class CICScriptObjManager
{
public:
    // 0x9E9A10
    CICScriptObjManager();
    // 0x9E9910 (scalar deleting dtor 0x9E9AB0): the members' dtors (hash_map, then map).
    virtual ~CICScriptObjManager();                                             // 0

    // 0x9E5240: fills m_hashAnimationID with the 171 animation names and their ids, in the
    // insert order of the binary (insert keeps the first entry of a name).
    void InitAnimationTable();

    // 0x9E36F0 (CreateScriptObject): a new CICScriptObj entity (the entity manager's), kept under
    // the next id, which goes to *pnId. NULL once the ids ran out (m_nNextObjID == -1).
    CICScriptObj* CreateScriptObject(int* pnId);
    // 0x9E48C0 (RemoveObjectByKey): drop object nId: destroyed at once with bImmediate, else faded
    // out over 1.5 s by a CIDecoDisappear.
    void RemoveObjectByKey(int nId, int bImmediate);
    // 0x9E4960: the live object nId, or NULL (an id whose entity is gone is dropped).
    CICScriptObj* FindLiveObject(int nId);
    // 0x9E4D20 (FindIndexByName): the id of the animation strName, or -1.
    int GetAnimationID(const LWString& strName);

public:
    // +04: the live script objects by id (node size 0x18): the entity id (CIEntity::m_dwEntityId) of
    // the CICScriptObj CreateScriptObject made.
    LMap<int, DWORD>::Type m_mapObj;
    // +10: the next id 0x9E36F0 hands out (0 from the constructor; -1 blocks creation).
    int m_nNextObjID;
    // +14: animation name -> animation id (list node 0x28 = pair<const wstring, int>).
    LHashMap<LWString, int>::Type m_hashAnimationID;
};

C_ASSERT(sizeof(CICScriptObjManager) == (sizeof(void*) == 8 ? 96 : 0x3C));

// 0xEF1CF8
extern CICScriptObjManager g_ICScriptObjManager;
