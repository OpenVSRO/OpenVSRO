#include "CCustomInfoManager.h"
#include "Client/Character/CIFCharacterWnd.h"
#include "Client/Process/CPSCharacterSelect.h"         // s_nChosenRace
#include "Client/Object/CGlobalObj.h"                 // g_GlobalObj: the resource manager
#include "Client/Resource/ResourceMgr.h"                // CResourceMgr
#include "Client/Object/ICompoundObj.h"
#include "Client/Object/TypeID.h"                     // STypeID
#include "Client/Data/RefShopLookups.h"        // g_GlobalDataManager
#include "Client/Data/CItemData.h"             // SItemRecord

// 0x00EECA08
LList<void*>::Type CCustomInfoManager::s_listPreloadedModels;

namespace
{
    // The equipment slots of the clothes / weapon / shield parts.
    const UINT kEquipSlotBody   = 1;
    const UINT kEquipSlotLegs   = 4;
    const UINT kEquipSlotFoot   = 5;
    const UINT kEquipSlotWeapon = 6;
    const UINT kEquipSlotShield = 7;
}

// 0x80BD00
CCustomInfoManager::CCustomInfoManager()
{
    m_pPreview = NULL;
    BuildItemLists();
    m_byGender = 0;
    for ( int i = 0; i < PART_COUNT; ++i )
    {
        m_adwSelected[i] = 0;
        m_anSelectedIndex[i] = 0;
    }
}

// 0x80B8F0
CCustomInfoManager::~CCustomInfoManager()
{
    ReleasePreviewResources();
}

// 0x80B860
void CCustomInfoManager::ReleasePreviewResources()
{
    for ( LList<void*>::Type::iterator it = s_listPreloadedModels.begin(); it != s_listPreloadedModels.end(); )
    {
        g_GlobalObj.GetResourceManager()->ReleaseResourceObject(*it);
        it = s_listPreloadedModels.erase(it);
    }
}

// 0x80B980
void CCustomInfoManager::BuildItemLists()
{
    LList<DWORD>::Type& listUsable = CPSCharacterSelect::s_nChosenRace ? g_GlobalDataManager.m_listUsableResObj
                                                                       : g_GlobalDataManager.m_listUsableResObjEurope;
    int nPart = 0;   // (kept from the previous object when nothing matches, as the original)
    for ( LList<DWORD>::Type::iterator it = listUsable.begin(); it != listUsable.end(); ++it )
    {
        DWORD dwRefObjId = *it;
        SObjectDefinition* pObject = g_GlobalDataManager.FindObjectRecordById(dwRefObjId);
        LString strRightHand;
        LString* pstrModel = &pObject->strModelFile;
        // Weapons of TypeID4 9 and 13 show their right-hand model "<model>_r.bsr".
        if ( pObject->IsWeapon() && (pObject->GetTID4() == 9 || pObject->GetTID4() == 13) )
        {
            strRightHand.assign(pObject->strModelFile, 0, LString::npos);
            strRightHand.erase(strRightHand.size() - 4);
            strRightHand.append("_r.bsr", 6);
            pstrModel = &strRightHand;
        }
        void* pModel = NULL;
        g_GlobalObj.GetResourceManager()->AcquireResourceObject(pstrModel, NULL, &pModel);
        s_listPreloadedModels.push_back(pModel);

        STypeID type = g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId);
        if ( type.Bionic() )
        {
            if ( type.GetTID1() == 1 )
                nPart = PART_CHARACTER;
        }
        else if ( type.GetTID1() == 3 && type.GetTID2() == 1 )
        {
            BYTE byTid3 = type.GetTID3();
            BYTE byTid4 = type.GetTID4();
            if ( byTid3 == 1 || byTid3 == 2 || byTid3 == 3 || byTid3 == 9 || byTid3 == 10 || byTid3 == 11 )
            {
                if ( byTid4 == 3 )
                    nPart = PART_BODY;
                else if ( byTid4 == 4 )
                    nPart = PART_LEGS;
                else if ( byTid4 == 6 )
                    nPart = PART_FOOT;
            }
            else if ( byTid3 == 6 )
            {
                nPart = PART_WEAPON;
            }
            else if ( byTid3 == 4 && (byTid4 == 1 || byTid4 == 2) )
            {
                nPart = PART_SHIELD;
            }
        }

        // +0x1C4 of the record: the gender it is for (0 female, 1 male, otherwise both).
        DWORD dwGender = static_cast<SItemRecord*>(pObject)->dwExt1C4;
        if ( dwGender != 1 )
            m_avecItems[0][nPart].push_back(dwRefObjId);
        if ( dwGender != 0 )
            m_avecItems[1][nPart].push_back(dwRefObjId);
    }
}

// 0x80B440
void CCustomInfoManager::SelectItem(BYTE byPart, int nIndex)
{
    LVector<DWORD>::Type& vecItems = m_avecItems[m_byGender][byPart];
    if ( nIndex > (int)vecItems.size() )
        nIndex = (int)vecItems.size();
    DWORD dwRefObjId = 0;
    if ( nIndex )
        dwRefObjId = vecItems.at(nIndex - 1);
    if ( m_adwSelected[byPart] == dwRefObjId )
        return;

    m_anSelectedIndex[byPart] = nIndex;
    m_adwSelected[byPart] = dwRefObjId;
    switch ( byPart )
    {
    case PART_CHARACTER:
        m_pPreview->LoadCharacterAnimationResource(dwRefObjId, 1);   // slot 2
        m_pPreview->SetModelTransform(m_pPreview->m_vModelPosition.x, m_pPreview->m_vModelPosition.y,
                                      m_pPreview->m_vModelPosition.z, m_pPreview->m_fModelYaw);
        for ( int i = 1; i < PART_COUNT; ++i )
            m_adwSelected[i] = 0;
        for ( int i = 1; i < PART_COUNT; ++i )
            SelectItem((BYTE)i, m_anSelectedIndex[i]);
        m_pPreview->SetAppearance(m_byAppearance);
        m_pPreview->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
        m_pPreview->m_pAnim->Update(1, 1, 0.0f);   // slot 14
        m_pPreview->RefreshAnimation();             // slot 8
        break;
    case PART_BODY:
        m_pPreview->SetEquipVisual(kEquipSlotBody, dwRefObjId, 0, 0);
        m_pPreview->RefreshAnimation();
        break;
    case PART_LEGS:
        m_pPreview->SetEquipVisual(kEquipSlotLegs, dwRefObjId, 0, 0);
        m_pPreview->RefreshAnimation();
        break;
    case PART_FOOT:
        m_pPreview->SetEquipVisual(kEquipSlotFoot, dwRefObjId, 0, 0);
        m_pPreview->RefreshAnimation();
        break;
    case PART_WEAPON:
    {
        m_pPreview->FindDefaultAnimation(0, 0);   // slot 5
        m_pPreview->SetEquipVisual(kEquipSlotWeapon, dwRefObjId, 0, 0);
        DWORD dwShield = m_avecItems[m_byGender][PART_SHIELD].at(0);
        if ( dwShield )
        {
            // A two-handed weapon (item +0x250) leaves the shield hand empty.
            if ( !dwRefObjId || g_GlobalDataManager.GetItemData(dwRefObjId)->adwExt234[7] )
                m_pPreview->SetEquipVisual(kEquipSlotShield, 0, 0, 0);
            else
                m_pPreview->SetEquipVisual(kEquipSlotShield, dwShield, 0, 0);
        }
        m_pPreview->RefreshAnimation();
        m_pPreview->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
        break;
    }
    default:
        break;
    }
}

// 0x80B6A0
int CCustomInfoManager::GetItemType(WORD byPart, int nIndex)
{
    if ( !nIndex )
        return 0;
    DWORD dwRefObjId = m_avecItems[m_byGender][(BYTE)byPart].at(nIndex - 1);
    if ( !dwRefObjId )
        return 0;
    return g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId).wValue >> 11;
}

// 0x80AD90
void CCustomInfoManager::SetAppearance(BYTE byAppearance)
{
    m_byAppearance = byAppearance;
    m_pPreview->SetAppearance(byAppearance);
}
