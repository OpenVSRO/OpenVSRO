#include "client/ICScriptObjManager.h"
#include "CEntityManager.h"
#include "SGWndRuntimeClass.h"
#include "CIDecoDisappear.h"                     // CIDecoDisappear::SetFadeFromFull (0xA49970)
#include "client/CICScriptObj.h"

// --- foreign globals / functions (unported; typed externs with their addresses) ----------------------
extern SGWndRuntimeClass g_CICScriptObjRuntimeClass;   // 0x00EF1D8C  CICScriptObj (slot 0, 0x9E45B0)
extern SGWndRuntimeClass g_CIDecoDisappearRuntimeClass;   // 0x0110A790  CIDecoDisappear (fade-out)

namespace
{
    const int   kNoMoreIds          = -1;
    const float kRemoveFadeSeconds  = 1.5f;   // flt_D819EC
}

// ICScriptObjManager.cpp: CICScriptObjManager (original obj icscriptobj.cpp, see the header).

// 0xEF1CF8 (dynamic initializer 0xD76800, atexit 0xD7D130)
CICScriptObjManager g_ICScriptObjManager;

// 0x9E9A10
CICScriptObjManager::CICScriptObjManager()
{
    m_nNextObjID = 0;
    InitAnimationTable();
}

// 0x9E9910
CICScriptObjManager::~CICScriptObjManager()
{
}

// One insert per name; the binary inlines each one (wstring temporary, pair, hash_map insert).
#define ANI_ENTRY(name, id) \
    m_hashAnimationID.insert(std::pair<LWString, int>(LWString(name), (id)))

// 0x9E5240
void CICScriptObjManager::InitAnimationTable()
{
    ANI_ENTRY(L"ANI_POSE", 60);
    ANI_ENTRY(L"ANI_STAND1", 0);
    ANI_ENTRY(L"ANI_STAND2", 122);
    ANI_ENTRY(L"ANI_STAND3", 61);
    ANI_ENTRY(L"ANI_STAND4", 81);
    ANI_ENTRY(L"ANI_ATTREADY", 6);
    ANI_ENTRY(L"ANI_TURN_L", 24);
    ANI_ENTRY(L"ANI_TURN_R", 25);
    ANI_ENTRY(L"ANI_SIT_DOWN", 13);
    ANI_ENTRY(L"ANI_SIT", 14);
    ANI_ENTRY(L"ANI_STAND_UP", 15);
    ANI_ENTRY(L"ANI_DEFENCE", 22);
    ANI_ENTRY(L"ANI_WALK", 1);
    ANI_ENTRY(L"ANI_WALK_BACK", 23);
    ANI_ENTRY(L"ANI_RUN", 7);
    ANI_ENTRY(L"ANI_ATTACK1", 2);
    ANI_ENTRY(L"ANI_ATTACK2", 5);
    ANI_ENTRY(L"ANI_ATTACK3", 16);
    ANI_ENTRY(L"ANI_ATTACK4", 17);
    ANI_ENTRY(L"ANI_ATTACK5", 183);
    ANI_ENTRY(L"ANI_ATTACK6", 184);
    ANI_ENTRY(L"ANI_ATTACK7", 185);
    ANI_ENTRY(L"ANI_ATTACK8", 186);
    ANI_ENTRY(L"ANI_ATTACK9", 190);
    ANI_ENTRY(L"ANI_REVOLUTION", 39);
    ANI_ENTRY(L"ANI_SKILL_1", 26);
    ANI_ENTRY(L"ANI_SKILL_2", 27);
    ANI_ENTRY(L"ANI_SKILL_3", 28);
    ANI_ENTRY(L"ANI_SKILL_4", 29);
    ANI_ENTRY(L"ANI_SKILL_5", 30);
    ANI_ENTRY(L"ANI_SKILL_6", 31);
    ANI_ENTRY(L"ANI_SKILL_7", 32);
    ANI_ENTRY(L"ANI_SKILL_8", 33);
    ANI_ENTRY(L"ANI_SKILL_9", 34);
    ANI_ENTRY(L"ANI_SKILL_10", 35);
    ANI_ENTRY(L"ANI_SKILL_11", 68);
    ANI_ENTRY(L"ANI_SKILL_12", 69);
    ANI_ENTRY(L"ANI_SKILL_13", 70);
    ANI_ENTRY(L"ANI_SKILL_14", 71);
    ANI_ENTRY(L"ANI_SKILL_15", 72);
    ANI_ENTRY(L"ANI_SKILL_16", 73);
    ANI_ENTRY(L"ANI_SKILL_17", 74);
    ANI_ENTRY(L"ANI_SKILL_18", 75);
    ANI_ENTRY(L"ANI_SKILL_19", 76);
    ANI_ENTRY(L"ANI_SKILL_20", 77);
    ANI_ENTRY(L"ANI_SKILL_21", 101);
    ANI_ENTRY(L"ANI_SKILL_22", 102);
    ANI_ENTRY(L"ANI_SKILL_23", 103);
    ANI_ENTRY(L"ANI_SKILL_24", 104);
    ANI_ENTRY(L"ANI_SKILL_25", 105);
    ANI_ENTRY(L"ANI_SKILL_26", 106);
    ANI_ENTRY(L"ANI_SKILL_27", 107);
    ANI_ENTRY(L"ANI_SKILL_28", 108);
    ANI_ENTRY(L"ANI_SKILL_29", 109);
    ANI_ENTRY(L"ANI_SKILL_30", 110);
    ANI_ENTRY(L"ANI_SKILL_31", 111);
    ANI_ENTRY(L"ANI_SKILL_32", 112);
    ANI_ENTRY(L"ANI_SKILL_33", 113);
    ANI_ENTRY(L"ANI_SKILL_34", 114);
    ANI_ENTRY(L"ANI_SKILL_35", 115);
    ANI_ENTRY(L"ANI_SKILL_36", 116);
    ANI_ENTRY(L"ANI_SKILL_37", 117);
    ANI_ENTRY(L"ANI_SKILL_38", 118);
    ANI_ENTRY(L"ANI_SKILL_39", 119);
    ANI_ENTRY(L"ANI_SKILL_40", 120);
    ANI_ENTRY(L"ANI_SKILL_41", 123);
    ANI_ENTRY(L"ANI_SKILL_42", 124);
    ANI_ENTRY(L"ANI_SKILL_43", 125);
    ANI_ENTRY(L"ANI_SKILL_44", 126);
    ANI_ENTRY(L"ANI_SKILL_45", 127);
    ANI_ENTRY(L"ANI_SKILL_46", 128);
    ANI_ENTRY(L"ANI_SKILL_47", 129);
    ANI_ENTRY(L"ANI_SKILL_48", 130);
    ANI_ENTRY(L"ANI_SKILL_49", 131);
    ANI_ENTRY(L"ANI_SKILL_50", 132);
    ANI_ENTRY(L"ANI_SKILL_51", 133);
    ANI_ENTRY(L"ANI_SKILL_52", 134);
    ANI_ENTRY(L"ANI_SKILL_53", 135);
    ANI_ENTRY(L"ANI_SKILL_54", 136);
    ANI_ENTRY(L"ANI_SKILL_55", 137);
    ANI_ENTRY(L"ANI_SKILL_56", 138);
    ANI_ENTRY(L"ANI_SKILL_57", 139);
    ANI_ENTRY(L"ANI_SKILL_58", 140);
    ANI_ENTRY(L"ANI_SKILL_59", 141);
    ANI_ENTRY(L"ANI_SKILL_60", 142);
    ANI_ENTRY(L"ANI_SKILL_61", 143);
    ANI_ENTRY(L"ANI_SKILL_62", 144);
    ANI_ENTRY(L"ANI_SKILL_63", 145);
    ANI_ENTRY(L"ANI_SKILL_64", 146);
    ANI_ENTRY(L"ANI_SKILL_65", 147);
    ANI_ENTRY(L"ANI_SKILL_66", 148);
    ANI_ENTRY(L"ANI_SKILL_67", 149);
    ANI_ENTRY(L"ANI_SKILL_68", 150);
    ANI_ENTRY(L"ANI_SKILL_69", 151);
    ANI_ENTRY(L"ANI_SKILL_70", 152);
    ANI_ENTRY(L"ANI_SKILL_71", 153);
    ANI_ENTRY(L"ANI_SKILL_72", 154);
    ANI_ENTRY(L"ANI_SKILL_73", 155);
    ANI_ENTRY(L"ANI_SKILL_74", 156);
    ANI_ENTRY(L"ANI_SKILL_75", 157);
    ANI_ENTRY(L"ANI_SKILL_76", 158);
    ANI_ENTRY(L"ANI_SKILL_77", 159);
    ANI_ENTRY(L"ANI_SKILL_78", 160);
    ANI_ENTRY(L"ANI_SKILL_79", 161);
    ANI_ENTRY(L"ANI_SKILL_80", 162);
    ANI_ENTRY(L"ANI_SKILL_81", 163);
    ANI_ENTRY(L"ANI_SKILL_82", 164);
    ANI_ENTRY(L"ANI_SKILL_83", 165);
    ANI_ENTRY(L"ANI_SKILL_84", 166);
    ANI_ENTRY(L"ANI_SKILL_85", 167);
    ANI_ENTRY(L"ANI_SKILL_86", 168);
    ANI_ENTRY(L"ANI_SKILL_87", 169);
    ANI_ENTRY(L"ANI_SKILL_88", 170);
    ANI_ENTRY(L"ANI_SKILL_89", 171);
    ANI_ENTRY(L"ANI_SKILL_90", 172);
    ANI_ENTRY(L"ANI_SKILL_91", 173);
    ANI_ENTRY(L"ANI_SKILL_92", 174);
    ANI_ENTRY(L"ANI_SKILL_93", 175);
    ANI_ENTRY(L"ANI_SKILL_94", 176);
    ANI_ENTRY(L"ANI_SKILL_95", 177);
    ANI_ENTRY(L"ANI_SKILL_96", 178);
    ANI_ENTRY(L"ANI_SKILL_97", 179);
    ANI_ENTRY(L"ANI_SKILL_98", 180);
    ANI_ENTRY(L"ANI_SKILL_99", 181);
    ANI_ENTRY(L"ANI_SKILL_100", 182);
    ANI_ENTRY(L"ANI_READY01", 40);
    ANI_ENTRY(L"ANI_READY02", 41);
    ANI_ENTRY(L"ANI_READY03", 42);
    ANI_ENTRY(L"ANI_READY04", 43);
    ANI_ENTRY(L"ANI_READY05", 44);
    ANI_ENTRY(L"ANI_WAIT01", 91);
    ANI_ENTRY(L"ANI_WAIT02", 92);
    ANI_ENTRY(L"ANI_WAIT03", 93);
    ANI_ENTRY(L"ANI_WAIT04", 94);
    ANI_ENTRY(L"ANI_WAIT05", 95);
    ANI_ENTRY(L"ANI_HAMMER", 187);
    ANI_ENTRY(L"ANI_HANDLOOF", 188);
    ANI_ENTRY(L"ANI_TROW", 189);
    ANI_ENTRY(L"ANI_MG_SSELF", 19);
    ANI_ENTRY(L"ANI_MG_SOTHER", 20);
    ANI_ENTRY(L"ANI_DAMAGE1", 3);
    ANI_ENTRY(L"ANI_DAMAGE2", 9);
    ANI_ENTRY(L"ANI_HELP", 67);
    ANI_ENTRY(L"ANI_FIND", 78);
    ANI_ENTRY(L"ANI_STUN", 79);
    ANI_ENTRY(L"ANI_DIE1", 4);
    ANI_ENTRY(L"ANI_DIE1_RM", 36);
    ANI_ENTRY(L"ANI_DIE2", 18);
    ANI_ENTRY(L"ANI_DIE2_RM", 37);
    ANI_ENTRY(L"ANI_REVIVAL", 121);
    ANI_ENTRY(L"ANI_DOWN", 62);
    ANI_ENTRY(L"ANI_DOWN_RM", 63);
    ANI_ENTRY(L"ANI_DOWN_DAMAGE", 64);
    ANI_ENTRY(L"ANI_DOWN_UP", 65);
    ANI_ENTRY(L"ANI_DOWN_DIE", 66);
    ANI_ENTRY(L"ANI_PICK", 38);
    ANI_ENTRY(L"ANI_CLICK", 10);
    ANI_ENTRY(L"ANI_CB_YEONHWAN", 11);
    ANI_ENTRY(L"ANI_CB_2", 12);
    ANI_ENTRY(L"ANI_ET_BYE", 21);
    ANI_ENTRY(L"ANI_EMOTION01", 50);
    ANI_ENTRY(L"ANI_EMOTION02", 51);
    ANI_ENTRY(L"ANI_EMOTION03", 52);
    ANI_ENTRY(L"ANI_EMOTION04", 53);
    ANI_ENTRY(L"ANI_EMOTION05", 54);
    ANI_ENTRY(L"ANI_EMOTION06", 55);
    ANI_ENTRY(L"ANI_EMOTION07", 56);
    ANI_ENTRY(L"ANI_EMOTION08", 57);
    ANI_ENTRY(L"ANI_EMOTION09", 58);
    ANI_ENTRY(L"ANI_EMOTION10", 59);
    ANI_ENTRY(L"ANI_VENDOR01", 80);
}

#undef ANI_ENTRY

// 0x9E36F0
CICScriptObj* CICScriptObjManager::CreateScriptObject(int* pnId)
{
    if (m_nNextObjID == kNoMoreIds)
        return NULL;
    // No object (and no id used) while the entity manager is locked (the original files the NULL
    // entity's id).
    CICScriptObj* pObj = static_cast<CICScriptObj*>(
        g_pEntityManager->CreateEntity(&g_CICScriptObjRuntimeClass, NULL));
    if (!pObj)
        return NULL;
    m_mapObj.insert(LMap<int, DWORD>::Type::value_type(m_nNextObjID, pObj->m_dwEntityId));
    *pnId = m_nNextObjID++;
    return pObj;
}

// 0x9E48C0
void CICScriptObjManager::RemoveObjectByKey(int nId, int bImmediate)
{
    LMap<int, DWORD>::Type::iterator it = m_mapObj.find(nId);
    if (it == m_mapObj.end())
        return;
    DWORD dwEntityId = it->second;
    if (bImmediate)
    {
        CIEntity* pEntity = g_pEntityManager->FindEntity(dwEntityId);
        if (pEntity)
            g_pEntityManager->DestroyEntity(pEntity);
    }
    else
    {
        // While the entity manager is locked there is no fade-out and the object goes the deferred
        // way (the original writes through the NULL entity).
        CIEntity* pDisappear = g_pEntityManager->CreateEntity(&g_CIDecoDisappearRuntimeClass, NULL);
        if (pDisappear)
        {
            static_cast<CIDecoDisappear*>(pDisappear)->SetFadeFromFull(dwEntityId, kRemoveFadeSeconds);
        }
        else
        {
            CIEntity* pEntity = g_pEntityManager->FindEntity(dwEntityId);
            if (pEntity)
                g_pEntityManager->DeferEntityRemoval(pEntity);
        }
    }
    m_mapObj.erase(it);
}

// 0x9E4960
CICScriptObj* CICScriptObjManager::FindLiveObject(int nId)
{
    LMap<int, DWORD>::Type::iterator it = m_mapObj.find(nId);
    if (it == m_mapObj.end())
        return NULL;
    CIEntity* pEntity = g_pEntityManager->FindEntity(it->second);
    if (!pEntity)
        m_mapObj.erase(it);
    return static_cast<CICScriptObj*>(pEntity);
}

// 0x9E4D20
int CICScriptObjManager::GetAnimationID(const LWString& strName)
{
    LHashMap<LWString, int>::Type::iterator it = m_hashAnimationID.find(strName);
    if (it == m_hashAnimationID.end())
        return -1;
    return it->second;
}
