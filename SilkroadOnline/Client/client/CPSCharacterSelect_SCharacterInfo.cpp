#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSCharacterSelect_SCharacterInfo.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CPSCharacterCreateEurope.h"           // FindWideSubstring
#include "CICUser.h"                            // GetEquipSlotFromTypeId
#include "ICompoundObj.h"                       // m_pAnim->Update
#include "Data/RefShopLookups.h"                // g_GlobalDataManager: the item and level records
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/LevelData.h"                     // SLevelRecord

namespace
{
    const char* const kCPSCharacterSelect_SCharacterInfoSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\PSCharacterSelect.cpp";

    const int   NAME_LABEL_FONT       = 4;        // g_pMainFrame->GetFontHandle
    const int   ANIM_IDLE             = 0;
    const int   ANIM_DELETE_WAITING   = 14;
    const BYTE  ALPHA_VISIBLE         = 0xFF;
    const BYTE  ALPHA_DELETE_WAITING  = 0xCC;
    const float kMaxExpPercent        = 99.99f;
}

// 0x85A430
CPSCharacterSelect::SCharacterInfo::SCharacterInfo()
    : CCObjCharacter(NULL)
{
    // m_modelAlpha / m_labelAlpha: the inlined BlendVariable constructors; m_nameLabel 0x8B4F30.
}

// body 0x85A4E0
CPSCharacterSelect::SCharacterInfo::~SCharacterInfo()
{
    // The members (0x8B3CD0 label, the fades, 0x8564A0 entry) and ~CCObjCharacter (0xA615F0).
}

// 0x85A580
void CPSCharacterSelect::SCharacterInfo::InitializeDisplay(int /*nIndex*/)
{
    ResetAnimationResource();   // slot 1
    m_nameLabel.SetFontHandle(g_pMainFrame->GetFontHandle(NAME_LABEL_FONT));
    m_nameLabel.SetTextWithDefaultFont(&m_entry.strName);
    m_bMustRename      = FindWideSubstring(m_entry.strName.c_str(), L"@") != -1;
    m_bGuildMustRename = FindWideSubstring(m_entry.strGuildName.c_str(), L"@") != -1;
    LoadCharacterAnimationResource(m_entry.dwRefObjId, 1);   // slot 2

    for ( int i = 0; i < SCharacterListEntry::EQUIP_COUNT; ++i )
    {
        const SCharacterListEntry::SEquipItem& item = m_entry.aEquip[i];
        if ( !item.dwRefItemId )
            continue;
        SItemRecord* pItemDataExtra = g_GlobalDataManager.GetItemData(item.dwRefItemId);
        if ( !pItemDataExtra && !BSAssertDialog(1639, kCPSCharacterSelect_SCharacterInfoSourceFile, "pItemDataExtra") )
            __debugbreak();
        int nSlot = GetEquipSlotFromTypeId(pItemDataExtra->wTypeBits);
        if ( nSlot >= 0 )
            SetEquipVisual(nSlot, item.dwRefItemId, item.byPlus, 0);
    }

    for ( LVector<DWORD>::Type::iterator it = m_entry.vecAvatars.begin(); it != m_entry.vecAvatars.end(); ++it )
    {
        DWORD dwRefItemId = *it;
        SItemRecord* pItemData = g_GlobalDataManager.GetItemData(dwRefItemId);
        if ( !pItemData && !BSAssertDialog(1653, kCPSCharacterSelect_SCharacterInfoSourceFile, "pItemData") )
            __debugbreak();
        // An avatar: equipment (not bionic, TypeID 3 / 1) of TypeID3 13.
        if ( pItemData->IsEquipment() && pItemData->GetTID3() == 13 )
            AddItemVisuals(dwRefItemId);
    }

    RefreshAnimation();   // slot 8
    BYTE byAlpha = ALPHA_VISIBLE;
    if ( m_entry.bDeleting )
    {
        PlayDefaultAnimation(ANIM_DELETE_WAITING, 0, 0, 0, 1.0f, 1.0f);
        byAlpha = ALPHA_DELETE_WAITING;
    }
    else
    {
        PlayDefaultAnimation(ANIM_IDLE, 0, 0, 0, 1.0f, 1.0f);
    }
    m_modelAlpha.SetTargetValue(byAlpha, 1.0f);
    m_pAnim->Update(1, 1, 0.0f);   // slot 14
    SetBodyShape(m_entry.byBodyShape, 0);

    m_fHpRatio = (float)((double)m_entry.dwHP / (double)(DWORD)(10 * m_entry.wStr));
    m_fMpRatio = (float)((double)m_entry.dwMP / (double)(DWORD)(10 * m_entry.wInt));
    SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(m_entry.byLevel);
    float fPercent = (float)((double)m_entry.nExp * 100.0 / (double)pLevel->nExp_C);
    m_fExpPercent = fPercent;
    if ( fPercent >= kMaxExpPercent )
        fPercent = kMaxExpPercent;
    m_fExpPercent = fPercent;
}
