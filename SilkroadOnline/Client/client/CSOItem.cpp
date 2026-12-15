#include "CSOItem.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime (0x0110F800)
#include "CIFMainPopup.h"
#include "CIFEquipment.h"

#include <stdlib.h>                             // free (the timed effects: ::operator new is malloc here)
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "StringConvert.h"                      // MultiToWide, MultiToLWString
#include "TypeID.h"                             // STypeID item predicates
#include "Data/RefShopLookups.h"                // g_GlobalDataManager, SItemRecord
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/MagicOptionData.h"               // CMagicOptionData, SMagicOptionRecord
#include "SMagicOptionAssign.h"
#include "SRefSetItemGroup.h"
#include "SMagicOptGroupRecord.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCObjCharacter.h"                     // the equipped pieces of a set (the player's model)
#include "CCOSDataMgr.h"                        // SCOSInfo, CCOSDataMgr::FindCos
#include "CItemEffect.h"                        // the expiry effect of SetRemainTime
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SGuildMember.h"
#include "CGInterface.h"
#include "CIFSkill.h"                           // the mastery list of the skill window
#include "SPlayerSkillLists.h"
#include "SSkillListEntry.h"

// --- foreign (unported) entry points ----------------------------------------------------------------
class CIFMainPopup;
class CIFEquipment;

namespace
{
    const char s_szSOItemFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\SOItem.cpp";

    // The magic option code names the item code tests (strMOptName128).
    const wchar_t s_szReinforceItem[]    = L"MATTR_REINFORCE_ITEM";      // 0xDA2744
    const wchar_t s_szReinforceItemSet[] = L"MATTR_REINFORCE_ITEM_SET";
    const wchar_t s_szNotReparable[]     = L"MATTR_NOT_REPARABLE";       // 0xDA2530
    const wchar_t s_szRepair[]           = L"MATTR_REPAIR";              // 0xD8C278
    const wchar_t s_szDecMaxDur[]        = L"MATTR_DEC_MAXDUR";          // 0xDA2584
    const wchar_t s_szDur[]              = L"MATTR_DUR";                 // 0xD90660
    const wchar_t s_szDurSet[]           = L"MATTR_DUR_SET";             // 0xD90250
    const wchar_t s_szHitRate[]          = L"MATTR_HR";                  // 0xD901F0
    const wchar_t s_szParry[]            = L"MATTR_ER";                  // 0xD90134
    const wchar_t s_szParrySet[]         = L"MATTR_ER_SET";              // 0xD90118

    // An option whose attribute type holds '+' / '-' raises / lowers its stat.
    bool IsPositiveOption(const SMagicOptionRecord* pRecord) { return pRecord->strAttrType.find(L'+') != LWString::npos; }
    bool IsNegativeOption(const SMagicOptionRecord* pRecord) { return pRecord->strAttrType.find(L'-') != LWString::npos; }

    // The system message CanTrade prints (text ids, colour).
    const int   TEXT_CANNOT_TRADE         = 6202;     // 0x183A
    const int   TEXT_CANNOT_TRADE_TIMED   = 6394;     // 0x18FA
    const DWORD COLOR_SYSTEM_WARNING      = 0xFFDBC99B;

    // The equipment window slots the garment check walks (0..5: the armor slots).
    const int ARMOR_SLOT_LAST = 5;
    // A requirement type above this is a mastery id (else 1 = the character level).
    const DWORD REQ_TYPE_LEVEL       = 1;
    const DWORD REQ_TYPE_MASTERY_MIN = 10;

    // The COS buff tag of a kind-5 timed effect ('1SCB').
    const DWORD COS_TIMED_ENTRY_TAG = 0x42435331;

    // The ratio of a 5-bit roll.
    double RollRatio(BYTE byRoll) { return byRoll / 31.0; }

    // An int stat: min + (max - min) * roll (+ the plus bonus, truncated first).
    int RollInt(int nMin, int nMax, BYTE byRoll)
    {
        return (int)((double)(nMax - nMin) * RollRatio(byRoll) + (double)nMin);
    }
    int RollIntPlus(int nMin, int nMax, BYTE byRoll, float fPerPlus, BYTE byPlus)
    {
        int nPlusBonus = (int)(fPerPlus * (double)byPlus);
        return (int)((double)(nMax - nMin) * RollRatio(byRoll) + (double)nMin + (double)nPlusBonus);
    }
    // A float stat with the plus bonus.
    float RollFloatPlus(float fMin, float fMax, BYTE byRoll, float fPerPlus, BYTE byPlus)
    {
        return (float)((fMax - fMin) * RollRatio(byRoll) + fMin + fPerPlus * (double)byPlus);
    }
    // A float stat without the plus bonus (the ratio is rounded to float first).
    float RollFloat(float fMin, float fMax, BYTE byRoll)
    {
        float fRatio = (float)RollRatio(byRoll);
        return (fMax - fMin) * fRatio + fMin;
    }
    // nBase raised by nPercent percent (at least 1); the base when nPercent is 0.
    int ApplyPercent(int nBase, int nPercent)
    {
        int nResult = nBase + (int)((double)nPercent / 100.0 * (double)nBase);
        return nResult < 1 ? 1 : nResult;
    }
}

// =====================================================================================================
// Construction
// =====================================================================================================

// 0x8BA3D0
CSOItem::SStats::SStats()
{
    nPhyAtkMax = 0;
    nPhyAtkMin = 0;
    nMagAtkMax = 0;
    nMagAtkMin = 0;
    nBlockRate = 0;
    nDurability = 0;
    fPhyDef = 0.0f;
    nParry = 0;
    fPhyAbsorb = 0.0f;
    nHitRate = 0;
    nCritical = 0;
    fMagDef = 0.0f;
    fMagAbsorb = 0.0f;
    fPhyReinforceMin = 0.0f;
    fPhyReinforceMax = 0.0f;
    fMagReinforceMin = 0.0f;
    fMagReinforceMax = 0.0f;
    fPhyReinforce = 0.0f;
    fMagReinforce = 0.0f;
}

// 0x8BEF90. The two strings, the parameter map and the three vectors construct empty; the stats and
// the rental terms take their constructors (0x8BA3D0 / 0x8BA750); then Reset.
CSOItem::CSOItem()
{
    Reset();
}

// 0x8BEDD0. The members tear themselves down; the timed effect entries are freed too.
CSOItem::~CSOItem()
{
    for (TimedEffectVec::iterator it = m_vecTimedEffects.begin(); it != m_vecTimedEffects.end(); ++it)
        free(*it);      // allocated with ::operator new in SetTimedEffect
}

// 0x5D2CB0 (slot 2): scalar deleting destructor emitted from the virtual ~CSOItem: ~CSOItem, then
// MemCacheFree (0xB96130) of this when flags bit 0 is set.

// 0x8BCBC0
void CSOItem::Reset()
{
    AddObjectFlags(OBJECT_FLAG_ITEM);
    m_bValid = 0;
    m_dwSlot = (DWORD)-1;
    m_bHasReinforceParam = 0;
    m_byOptLevel = 0;
    m_qwVariance = 0;
    m_dwDurability = 0;
    m_dwQuantity = 1;
    m_byMagicParamNum = 0;
    m_byPositiveParamNum = 0;
    m_mapMagicParams.clear();
    m_dwCosUniqueId = 0;
    m_dwCosRefObjId = 0;
    m_strName.clear();
    m_byState = 1;
    m_n64RemainMs = -1;
    for (TimedEffectVec::iterator it = m_vecTimedEffects.begin(); it != m_vecTimedEffects.end(); ++it)
        free(*it);      // allocated with ::operator new in SetTimedEffect
    m_vecTimedEffects.clear();
    m_vecCategoryOptions.clear();
    m_dwRefItemId = 0;
    m_bRemainRunning = 0;
    m_dwRemainStamp = 0;
    m_bySetBonusLevel = 0;
    m_byAdvancedLevel = 0;
    for (int i = 0; i < MAGIC_OPTION_SLOT_COUNT; ++i)
        m_aMagicOptions[i].dwId = (DWORD)-1;
    GetRentInfo()->Clear();
}

// =====================================================================================================
// Record helpers
// =====================================================================================================

// 0x8BA600
bool CSOItem::IsRarity2Or6(const SItemRecord* pRecord)
{
    return pRecord->dwRarity == 2 || pRecord->dwRarity == 6;
}

// 0x8BA640
bool CSOItem::IsHighRarity(const SItemRecord* pRecord)
{
    return (int)pRecord->dwRarity >= 3;
}

// 0x8BA6E0
int CSOItem::GetDegreeStep(const SItemRecord* pRecord)
{
    int nDegree = pRecord->byExt1D0;
    return nDegree - 3 * ((nDegree - 1) / 3) - 1;
}

// 0x8BA440
SItemRecord* CSOItem::GetRefObjData()
{
    if (!m_dwRefItemId)
        return NULL;
    return g_GlobalDataManager.GetItemData(m_dwRefItemId);
}

// 0x8BA620
DWORD CSOItem::GetRarity()
{
    SItemRecord* pRecord = GetRefObjData();
    return pRecord ? pRecord->dwRarity : 0;
}

// 0x8BA660
bool CSOItem::HasMagicOptions()
{
    for (int i = 0; i < MAGIC_OPTION_SLOT_COUNT; ++i)
    {
        if (m_aMagicOptions[i].dwId != (DWORD)-1)
            return true;
    }
    return false;
}

// 0x8BAC80
bool CSOItem::IsSameItem(CSOItem* pOther)
{
    if (!pOther || !pOther->m_bValid || !m_bValid)
        return false;
    return GetRefItemId() == pOther->GetRefItemId();
}

// 0x8BBEE0
LWString CSOItem::GetName()
{
    return m_strName;
}

// 0x8BC0C0
void CSOItem::SetExtraText(LWString strText)
{
    m_strExtraText = strText;
}

// 0x8BC130
LWString CSOItem::GetSetItemName()
{
    SItemRecord* pRecord = GetRefObjData();
    if (pRecord)
    {
        SRefSetItemGroup* pSet = g_GlobalDataManager.FindSetItemGroup(pRecord->dwSetId);
        if (pSet)
            return pSet->strSetName;
    }
    return LWString();
}

// =====================================================================================================
// Packet readers
// =====================================================================================================

// 0x8BB130
void CSOItem::ReadRentInfo(CMsgStreamBuffer* pMsg)
{
    DWORD dwFlags = 0;
    pMsg->ReadBytes(&dwFlags, 4);
    if (!(dwFlags & SRentItemRecord::RENT_FLAG_PERIOD) && !(dwFlags & SRentItemRecord::RENT_FLAG_DURATION))
        return;

    SRentItemRecord* pRent = GetRentInfo();
    pRent->AddFlags(dwFlags);
    WORD wValue = 0;
    pMsg->ReadBytes(&wValue, 2);
    pRent->SetValue08(wValue);
    if (dwFlags & SRentItemRecord::RENT_FLAG_PERIOD)
    {
        __time32_t tBegin = 0;
        __time32_t tEnd = 0;
        pMsg->ReadBytes(&tBegin, 4);
        pMsg->ReadBytes(&tEnd, 4);
        pRent->SetPeriod(tBegin, tEnd);
    }
    if (dwFlags & SRentItemRecord::RENT_FLAG_DURATION)
    {
        pMsg->ReadBytes(&wValue, 2);
        pRent->SetValue0A(wValue);
        DWORD dwSeconds = 0;
        pMsg->ReadBytes(&dwSeconds, 4);
        pRent->SetDuration((__int64)((unsigned __int64)dwSeconds * 1000));
    }
    pRent->UpdateState();
    pRent->SetCountDown(1);
}

// 0x8BB070. Two blocks, each a type byte and a count of (slot byte, 8-byte value) entries.
void CSOItem::ReadOptionData(CMsgStreamBuffer* pMsg)
{
    for (int nBlock = 0; nBlock < 2; ++nBlock)
    {
        BYTE byType = 0;
        BYTE byCount = 0;
        pMsg->ReadBytes(&byType, 1);
        pMsg->ReadBytes(&byCount, 1);
        for (int i = 0; i < byCount; ++i)
        {
            BYTE bySlot = 0;
            struct { DWORD dwLow; DWORD dwHigh; } value;
            pMsg->ReadBytes(&bySlot, 1);
            pMsg->ReadBytes(&value, 8);
            if (byType == 1)
            {
                // The fixed magic options: the id in the high dword, the option id
                // (the low WORD of dwLow; the server packs nOptLvl above it) as the value.
                // Keeping only the low byte truncated skill ids >= 256, and the socket
                // window's skill lookup then loaded a wrong/nonexistent skill.
                m_aMagicOptions[bySlot].dwId = value.dwHigh;
                m_aMagicOptions[bySlot].dwValue = (WORD)value.dwLow;
            }
            else if (byType == 2)
            {
                // The advanced plus (elixir) level adds to the plus value.
                m_byOptLevel = (BYTE)(m_byOptLevel + (BYTE)value.dwHigh);
                m_byAdvancedLevel = (BYTE)value.dwHigh;
            }
        }
    }
}

// 0x8BCDF0. The 3/3/14/2 items keep their first two values under the index; the other parameters
// are (id, value) pairs. A parameter of an unknown option is kept but not looked at (the original
// dereferences the NULL option).
void CSOItem::ReadMagicParams(CMsgStreamBuffer* pMsg)
{
    SItemRecord* pRecord = GetRefObjData();
    if (!pRecord)
        return;

    m_mapMagicParams.clear();
    pMsg->ReadBytes(&m_byMagicParamNum, 1);
    if (m_byMagicParamNum > MAX_MAGPARAM_PER_ITEM
        && !BSAssertDialog(378, s_szSOItemFile, "m_btMagicParamNum <= MAX_MAGPARAM_PER_ITEM"))
        __debugbreak();
    m_byPositiveParamNum = m_byMagicParamNum;

    STypeID type(pRecord->wTypeBits);
    for (int i = 0; i < m_byMagicParamNum; ++i)
    {
        struct { DWORD dwLow; DWORD dwHigh; } param;
        pMsg->ReadBytes(&param, 8);
        if (type.IsTypeId_3_3_14_2())
        {
            if (i < 2)
                m_mapMagicParams.insert(MagicParamMap::value_type((WORD)i, param.dwLow));
            continue;
        }

        m_mapMagicParams.insert(MagicParamMap::value_type((WORD)param.dwLow, param.dwHigh));
        CMagicOptionData* pOptionData = g_GlobalDataManager.FindMagicOption(param.dwLow);
        if (!pOptionData)
            continue;
        SMagicOptionRecord* pOption = pOptionData->GetData();
        if (pOption->strMOptName128 == s_szReinforceItem)
            m_bHasReinforceParam = 1;
        if (IsNegativeOption(pOption) && m_byPositiveParamNum)
            --m_byPositiveParamNum;
        // The option is on the item: drop it from the kind's still-missing options.
        for (CategoryOptionVec::iterator it = m_vecCategoryOptions.begin(); it != m_vecCategoryOptions.end(); ++it)
        {
            if ((*it)->strMOptName128 == pOption->strMOptName128)
            {
                m_vecCategoryOptions.erase(it);
                break;
            }
        }
    }
}

// 0x8BE4F0
void CSOItem::Read(CMsgStreamBuffer* pMsg, BYTE bValid)
{
    ReadRentInfo(pMsg);
    m_bValid = bValid;
    pMsg->ReadBytes(&m_dwRefItemId, 4);
    if (!m_dwRefItemId)
    {
        m_bValid = 0;
        return;
    }
    m_byMagicParamNum = 0;
    m_byPositiveParamNum = 0;
    m_mapMagicParams.clear();
    SItemRecord* pRecord = GetRefObjData();
    if (!pRecord)
        return;

    STypeID type(pRecord->wTypeBits);
    if (type.IsItem() && type.GetTID2() == 1)
    {
        // Equipment: the plus value, the stat rolls and the durability (time-limited pieces: the
        // time left in seconds, the sign bit as the state).
        pMsg->ReadBytes(&m_byOptLevel, 1);
        pMsg->ReadBytes(&m_qwVariance, 8);
        if (type.IsTypeId_3_1_14())
        {
            DWORD dwTime = 0;
            pMsg->ReadBytes(&dwTime, 4);
            SetState((BYTE)(dwTime >> 31));
            SetRemainTime((__int64)((unsigned __int64)(dwTime & 0x7FFFFFFF) * 1000));
            m_dwRemainStamp = g_dwFrameTime;   // 0x0110F800 the timer of this frame
        }
        else
        {
            pMsg->ReadBytes(&m_dwDurability, 4);
        }
        if (type.IsTypeId_3_1_13())
            CollectCategoryOptions();
        ReadMagicParams(pMsg);
        ReadOptionData(pMsg);
        ApplyAllStatRolls(pRecord->wTypeBits);
    }
    else if (pRecord->IsTypeId_3_3_8())
    {
        WORD wQuantity = 0;
        pMsg->ReadBytes(&wQuantity, 2);
        LString strText;
        *pMsg >> strText;     // 0x4F7A70
        m_strExtraText = MultiToLWString(strText);
        m_dwQuantity = wQuantity;
    }
    else if (type.IsExpendable())
    {
        if (type.IsGold())
        {
            pMsg->ReadBytes(&m_dwGoldAmount, 4);
        }
        else
        {
            WORD wQuantity = 0;
            pMsg->ReadBytes(&wQuantity, 2);
            if (type.IsTypeId_3_3_11_2() || type.IsTypeId_3_3_11_1())
                pMsg->ReadBytes(&m_byOptLevel, 1);
            if (type.IsTypeId_3_3_14_2())
                ReadMagicParams(pMsg);
            m_dwQuantity = wQuantity;
        }
    }
    else if (type.IsTypeId_3_2_3_1())
    {
        pMsg->ReadBytes(&m_dwGoldAmount, 4);
    }
    else if (type.IsCosItem())
    {
        m_dwQuantity = 1;
    }
    else if (!BSAssertDialog(267, s_szSOItemFile, "No Equip, No Expendable.. What Type Item????s"))
    {
        __debugbreak();
    }

    if (!type.IsCosItem())
        return;

    if (type.IsTypeId_3_2_1())
    {
        // A pet summoner: the state byte; a pet that exists carries its record, name, time and buffs.
        BYTE byState = 0;
        pMsg->ReadBytes(&byState, 1);
        if (byState != 1)
        {
            DWORD dwCosRefObjId = 0;
            pMsg->ReadBytes(&dwCosRefObjId, 4);
            SetCosRefObjId(dwCosRefObjId);
            SCharacterRecord* pCosRecord = g_GlobalDataManager.GetCharacterData(dwCosRefObjId);
            if (STypeID(pCosRecord->wTypeBits).IsTypeId_1_2_3_Tier34())
            {
                LString strNameA;
                LWString strName;
                *pMsg >> strNameA;     // 0x4F7A70
                MultiToWide(strNameA.c_str(), &strName);
                m_strName = strName;     // 0x8BC050 (the name taken by value)
                if (STypeID(pCosRecord->wTypeBits).IsTypeId_1_2_3_4())
                {
                    int nSeconds = 0;
                    pMsg->ReadBytes(&nSeconds, 4);
                    SetRemainTime((__int64)nSeconds * 1000);
                }

                BYTE byCount = 0;
                pMsg->ReadBytes(&byCount, 1);
                for (int i = 0; i < byCount; ++i)
                {
                    BYTE  byKind = 0;
                    DWORD dwId = 0;
                    int   nSeconds = 0;
                    pMsg->ReadBytes(&byKind, 1);
                    pMsg->ReadBytes(&dwId, 4);
                    pMsg->ReadBytes(&nSeconds, 4);
                    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(GetCosUniqueId());
                    if (byKind == 0)
                    {
                        if (pCos && nSeconds > 0)
                            pCos->SetCooldown(dwId, 1000 * nSeconds);
                        SetTimedEffect(0, dwId, 1000 * nSeconds, 0, 0);
                    }
                    else if (byKind == 5)
                    {
                        DWORD dwTag = 0;
                        BYTE  byValue = 0;
                        pMsg->ReadBytes(&dwTag, 4);
                        pMsg->ReadBytes(&byValue, 1);
                        if (pCos && nSeconds > 0 && dwTag == COS_TIMED_ENTRY_TAG)
                            pCos->AddTimedEntry(dwId, byValue, nSeconds);
                        SetTimedEffect(5, dwId, 1000 * nSeconds, dwTag, byValue);
                    }
                    else
                    {
                        // quirk: an unknown kind ends the read without the state.
                        return;
                    }
                }
            }
        }
        SetState(byState);
        return;
    }
    if (type.IsTypeId_3_2_2())
    {
        DWORD dwCosRefObjId = 0;
        pMsg->ReadBytes(&dwCosRefObjId, 4);
        SetCosRefObjId(dwCosRefObjId);
    }
}

// =====================================================================================================
// Magic parameters and timed state
// =====================================================================================================

// 0x8BBD40
void CSOItem::ClearMagicParams()
{
    m_mapMagicParams.clear();
    m_byMagicParamNum = 0;
}

// 0x8BD760
void CSOItem::AddMagicParam(WORD wId, DWORD dwValue)
{
    if (m_byMagicParamNum > MAX_MAGPARAM_PER_ITEM
        && !BSAssertDialog(1625, s_szSOItemFile, "m_btMagicParamNum <= MAX_MAGPARAM_PER_ITEM"))
        __debugbreak();
    m_mapMagicParams.insert(MagicParamMap::value_type(wId, dwValue));
}

// 0x8BBE10
void CSOItem::SetRemainTime(__int64 n64RemainMs)
{
    if (n64RemainMs > 0)
    {
        m_bRemainRunning = 1;
    }
    else if (m_bRemainRunning)
    {
        // The time ran out: the item's expiry effect (category 3) on the local player.
        SItemRecord* pRecord = GetRefObjData();
        CItemEffect::GetInstance()->AttachEffect(3, pRecord->strCodeName, pRecord->wTypeBits, g_pLocalPlayer);
        m_bRemainRunning = 0;
    }
    if (n64RemainMs >= 0)
        m_n64RemainMs = n64RemainMs;
}

// 0x8BAE30
bool CSOItem::IsRemainTimeRunning()
{
    SItemRecord* pRecord = GetRefObjData();
    if (!pRecord || !m_bValid)
        return false;
    STypeID type(pRecord->wTypeBits);
    if (type.IsTypeId_3_2_1() && pRecord->adwParamType[0] != (DWORD)-1)
        return m_byState == 2 || m_byState == 3;
    if (type.IsTypeId_3_1_14())
        return m_byState == 1;
    return false;
}

// 0x8BAED0
__int64 CSOItem::DecreaseRemainTime(int nElapsedMs)
{
    if (!IsRemainTimeRunning())
        return -1;
    m_n64RemainMs -= nElapsedMs;
    if (m_n64RemainMs < 0)
        m_n64RemainMs = 0;
    return m_n64RemainMs;
}

// 0x8BD7C0. Only the first entry that runs out is removed per call.
void CSOItem::UpdateTimedEffects(int nElapsedMs)
{
    for (TimedEffectVec::iterator it = m_vecTimedEffects.begin(); it != m_vecTimedEffects.end(); ++it)
    {
        STimedEffect* pEffect = *it;
        pEffect->dwRemainMs -= nElapsedMs;
        if ((int)pEffect->dwRemainMs / 1000 <= 0)
            pEffect->dwRemainMs = 0;
        if ((int)pEffect->dwRemainMs / 1000 == 0)
        {
            free(pEffect);      // allocated with ::operator new (malloc) in SetTimedEffect
            m_vecTimedEffects.erase(it);
            return;
        }
    }
}

// 0x8BE270
CSOItem::STimedEffect* CSOItem::SetTimedEffect(BYTE byKind, DWORD dwId, DWORD dwRemainMs, DWORD dwParam, BYTE byValue)
{
    for (TimedEffectVec::iterator it = m_vecTimedEffects.begin(); it != m_vecTimedEffects.end(); ++it)
    {
        STimedEffect* pEffect = *it;
        if (pEffect->dwId == dwId || !pEffect->byKind)
        {
            pEffect->dwId = dwId;
            pEffect->dwRemainMs = dwRemainMs;
            pEffect->byKind = byKind;
            pEffect->dwParam = dwParam;
            pEffect->dwValue = byValue;
            return pEffect;
        }
    }
    // ::operator new maps to malloc in this CRT; UpdateTimedEffects frees the entry with free.
    STimedEffect* pEffect = static_cast<STimedEffect*>(::operator new(sizeof(STimedEffect)));
    pEffect->byKind = byKind;
    pEffect->dwId = dwId;
    pEffect->dwRemainMs = dwRemainMs;
    pEffect->dwParam = dwParam;
    pEffect->dwValue = byValue;
    m_vecTimedEffects.push_back(pEffect);
    return pEffect;
}

// 0x8BCCE0
BOOL CSOItem::ConsumeReinforceCharge()
{
    if (!m_bHasReinforceParam)
        return FALSE;
    for (MagicParamMap::iterator it = m_mapMagicParams.begin(); it != m_mapMagicParams.end(); ++it)
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if (!pOption)
            continue;
        SMagicOptionRecord* pRecord = pOption->GetData();
        if (IsPositiveOption(pRecord) && pRecord->strMOptName128 == s_szReinforceItem)
        {
            if (it->second >= 1000)
                it->second -= 1000;
            else
                it->second = 0;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x8BE3A0. An item kind without a magicoptionassign.txt row has no options (the original reads
// through NULL).
void CSOItem::CollectCategoryOptions()
{
    SItemRecord* pRecord = GetRefObjData();
    SMagicOptionAssign* pAssign = g_GlobalDataManager.FindMagicOptionAssign(pRecord->GetTID3(), pRecord->GetTID4());
    if (!pAssign)
        return;
    for (LList<LWString>::Type::iterator it = pAssign->listOptions.begin(); it != pAssign->listOptions.end(); ++it)
    {
        LWString strName(*it);
        if (!strName.empty())
        {
            SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOptionByName(strName);
            if (pOption)
                m_vecCategoryOptions.push_back(pOption);
        }
    }
}

// =====================================================================================================
// Derived stats
// =====================================================================================================

// 0x8BD980
void CSOItem::ApplyStatRoll(WORD wTypeBits, BYTE byIndex, BYTE byRoll)
{
    SItemRecord* pRecord = GetRefObjData();
    if (!pRecord)
        return;

    // The plus value (a set piece also counts its set bonus level).
    BYTE byPlus = m_byOptLevel;
    if (pRecord->dwSetId)
        byPlus = (BYTE)(byPlus + GetSetBonusLevel());

    STypeID type(wTypeBits);
    SStats& stats = m_stats;
    if (type.IsWeapon())
    {
        switch (byIndex)
        {
        case 0:
            stats.byRollDurability = byRoll;
            stats.nDurability = RollInt(pRecord->dwExt1D8, pRecord->dwExt1DC, byRoll);
            ApplyDurabilityParams();
            break;
        case 1:
        {
            stats.byRollPhyReinforceW = byRoll;
            float fRatio = (float)RollRatio(byRoll);
            stats.fPhyReinforceMin = (pRecord->afExt280[1] - pRecord->afExt280[0]) * fRatio + pRecord->afExt280[0];
            stats.fPhyReinforceMax = fRatio * (pRecord->afExt280[3] - pRecord->afExt280[2]) + pRecord->afExt280[2];
            break;
        }
        case 2:
        {
            stats.byRollMagReinforceW = byRoll;
            float fRatio = (float)RollRatio(byRoll);
            stats.fMagReinforceMin = (pRecord->afExt280[5] - pRecord->afExt280[4]) * fRatio + pRecord->afExt280[4];
            stats.fMagReinforceMax = fRatio * (pRecord->afExt280[7] - pRecord->afExt280[6]) + pRecord->afExt280[6];
            break;
        }
        case 3:
            stats.byRollHitRate = byRoll;
            stats.nHitRate = RollIntPlus(pRecord->dwExt2A0, pRecord->dwExt2A4, byRoll, pRecord->fExt2A8, byPlus);
            ApplyHitRateParams();
            break;
        case 4:
            stats.byRollPhyAtk = byRoll;
            stats.nPhyAtkMin = RollIntPlus(pRecord->adwExt258[0], pRecord->adwExt258[1], byRoll, pRecord->fExt268, byPlus);
            stats.nPhyAtkMax = RollIntPlus(pRecord->adwExt258[2], pRecord->adwExt258[3], byRoll, pRecord->fExt268, byPlus);
            break;
        case 5:
            stats.byRollMagAtk = byRoll;
            stats.nMagAtkMin = RollIntPlus(pRecord->adwExt26C[0], pRecord->adwExt26C[1], byRoll, pRecord->fExt27C, byPlus);
            stats.nMagAtkMax = RollIntPlus(pRecord->adwExt26C[2], pRecord->adwExt26C[3], byRoll, pRecord->fExt27C, byPlus);
            break;
        case 6:
            stats.byRollCritical = byRoll;
            stats.nCritical = RollInt(pRecord->dwExt2AC, pRecord->dwExt2B0, byRoll);
            break;
        }
    }
    else if (type.IsShield())
    {
        switch (byIndex)
        {
        case 0:
            stats.byRollDurability = byRoll;
            stats.nDurability = RollInt(pRecord->dwExt1D8, pRecord->dwExt1DC, byRoll);
            ApplyDurabilityParams();
            break;
        case 1:
            stats.byRollPhyReinforce = byRoll;
            stats.fPhyReinforce = RollFloat(pRecord->afExt224[0], pRecord->afExt224[1], byRoll);
            break;
        case 2:
            stats.byRollMagReinforce = byRoll;
            stats.fMagReinforce = RollFloat(pRecord->afExt224[2], pRecord->afExt224[3], byRoll);
            break;
        case 3:
            stats.byRollBlockRate = byRoll;
            stats.nBlockRate = RollInt(pRecord->dwExt204, pRecord->dwExt208, byRoll);
            break;
        case 4:
            stats.byRollPhyDef = byRoll;
            stats.fPhyDef = RollFloatPlus(pRecord->fExt1E0, pRecord->fExt1E4, byRoll, pRecord->fExt1E8, byPlus);
            break;
        case 5:
            stats.byRollMagDef = byRoll;
            stats.fMagDef = RollFloatPlus(pRecord->afExt20C[0], pRecord->afExt20C[1], byRoll, pRecord->afExt20C[2], byPlus);
            break;
        }
    }
    else if (type.IsAccessory())
    {
        if (byIndex == 0)
        {
            stats.byRollPhyAbsorb = byRoll;
            stats.fPhyAbsorb = RollFloatPlus(pRecord->fExt1F8, pRecord->fExt1FC, byRoll, pRecord->fExt200, byPlus);
        }
        else if (byIndex == 1)
        {
            stats.byRollMagAbsorb = byRoll;
            stats.fMagAbsorb = RollFloatPlus(pRecord->afExt20C[3], pRecord->afExt20C[4], byRoll, pRecord->afExt20C[5], byPlus);
        }
    }
    else if (type.IsArmor())
    {
        switch (byIndex)
        {
        case 0:
            stats.byRollDurability = byRoll;
            stats.nDurability = RollInt(pRecord->dwExt1D8, pRecord->dwExt1DC, byRoll);
            ApplyDurabilityParams();
            break;
        case 1:
            stats.byRollPhyReinforce = byRoll;
            stats.fPhyReinforce = RollFloat(pRecord->afExt224[0], pRecord->afExt224[1], byRoll);
            break;
        case 2:
            stats.byRollMagReinforce = byRoll;
            stats.fMagReinforce = RollFloat(pRecord->afExt224[2], pRecord->afExt224[3], byRoll);
            break;
        case 3:
            stats.byRollPhyDef = byRoll;
            stats.fPhyDef = RollFloatPlus(pRecord->fExt1E0, pRecord->fExt1E4, byRoll, pRecord->fExt1E8, byPlus);
            break;
        case 4:
            stats.byRollMagDef = byRoll;
            stats.fMagDef = RollFloatPlus(pRecord->afExt20C[0], pRecord->afExt20C[1], byRoll, pRecord->afExt20C[2], byPlus);
            break;
        case 5:
            stats.byRollParry = byRoll;
            stats.nParry = RollIntPlus(pRecord->dwExt1EC, pRecord->dwExt1F0, byRoll, pRecord->fExt1F4, byPlus);
            ApplyParryParams();
            break;
        }
    }
}

// 0x8BE220
void CSOItem::ApplyAllStatRolls(WORD wTypeBits)
{
    for (int i = 0; i < STAT_ROLL_COUNT; ++i)
        ApplyStatRoll(wTypeBits, (BYTE)i, (BYTE)((m_qwVariance >> (5 * i)) & 0x1F));
}

// 0x8BD220
void CSOItem::ApplyDurabilityParams()
{
    int nPercent = 0;
    for (MagicParamMap::iterator it = m_mapMagicParams.begin(); it != m_mapMagicParams.end(); ++it)
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if (!pOption)
            continue;
        SMagicOptionRecord* pRecord = pOption->GetData();
        if (IsNegativeOption(pRecord))
        {
            if (pRecord->strMOptName128 == s_szDecMaxDur)
                nPercent -= (int)it->second;
            else if (pRecord->strMOptName128 == s_szNotReparable)
                nPercent += pRecord->anParam[2];
        }
        if (IsPositiveOption(pRecord)
            && (pRecord->strMOptName128 == s_szDur || pRecord->strMOptName128 == s_szDurSet))
            nPercent += (int)it->second;
    }
    if (nPercent)
        m_stats.nDurability = ApplyPercent(m_stats.nDurability, nPercent);
}

// 0x8BD3E0
void CSOItem::ApplyHitRateParams()
{
    int nPercent = 0;
    m_stats.nHitRateTotal = m_stats.nHitRate;
    for (MagicParamMap::iterator it = m_mapMagicParams.begin(); it != m_mapMagicParams.end(); ++it)
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if (!pOption)
            continue;
        SMagicOptionRecord* pRecord = pOption->GetData();
        if (IsPositiveOption(pRecord) && pRecord->strMOptName128 == s_szHitRate)
            nPercent += (int)it->second;
    }
    if (nPercent)
        m_stats.nHitRateTotal = ApplyPercent(m_stats.nHitRate, nPercent);
}

// 0x8BD510
void CSOItem::ApplyParryParams()
{
    int nPercent = 0;
    m_stats.nParryTotal = m_stats.nParry;
    for (MagicParamMap::iterator it = m_mapMagicParams.begin(); it != m_mapMagicParams.end(); ++it)
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if (!pOption)
            continue;
        SMagicOptionRecord* pRecord = pOption->GetData();
        if (IsPositiveOption(pRecord)
            && (pRecord->strMOptName128 == s_szParry || pRecord->strMOptName128 == s_szParrySet))
            nPercent += (int)it->second;
    }
    if (nPercent)
        m_stats.nParryTotal = ApplyPercent(m_stats.nParry, nPercent);
}

// 0x8BEAE0. The bonus of the largest equipped piece count with a bonus group whose option is
// MATTR_REINFORCE_ITEM_SET sets the set bonus level.
void CSOItem::UpdateSetBonus(BOOL bApply)
{
    SItemRecord* pRecord = GetRefObjData();
    if (!pRecord || !pRecord->dwSetId || !g_pLocalPlayer)
        return;

    if (bApply)
    {
        int nEquipped = static_cast<CCObjCharacter*>(g_pLocalPlayer->m_pAnimation)->GetEquippedSetCount(pRecord->dwSetId);
        // A set id without a refsetitemgroup.txt row gives no bonus (the original reads through
        // NULL).
        SRefSetItemGroup* pSet = g_GlobalDataManager.FindSetItemGroup(pRecord->dwSetId);
        if (nEquipped >= 2 && pSet)
        {
            int nCount = nEquipped;
            while (nCount > 0 && !pSet->adwBonusGroupId[nCount - 1])
                --nCount;
            if (nCount > 0)
            {
                LList<SMagicOptGroupRecord*>::Type groups;
                g_GlobalDataManager.CollectMagicOptGroups(pSet->adwBonusGroupId[nCount - 1], &groups);
                for (LList<SMagicOptGroupRecord*>::Type::iterator it = groups.begin(); it != groups.end(); ++it)
                {
                    SMagicOptGroupRecord* pGroup = *it;
                    SMagicOptionRecord* pOption = g_GlobalDataManager.GetMagicOptionRecord(pGroup->dwValue24);
                    if (pOption && pOption->strMOptName128 == s_szReinforceItemSet)
                    {
                        m_bySetBonusLevel = (BYTE)pGroup->dwValue2C;
                        ApplyAllStatRolls(pRecord->wTypeBits);
                        return;
                    }
                }
            }
        }
    }
    m_bySetBonusLevel = 0;
    ApplyAllStatRolls(pRecord->wTypeBits);
}

// =====================================================================================================
// Queries
// =====================================================================================================

// 0x8BACC0
int CSOItem::GetRepairCost()
{
    SItemRecord* pRecord = GetRefObjData();
    STypeID type(pRecord->wTypeBits);
    if (type.IsExpendable() || type.IsAccessory())
    {
        if (!BSAssertDialog(834, s_szSOItemFile, "Expendables or Accessory When Repair"))
            __debugbreak();
        return 0;
    }

    // A broken item also pays the revive cost.
    int nCost = 0;
    int nDurability = (int)GetDurability();
    if (!nDurability)
    {
        nCost = (int)GetRefObjData()->dwCostRevive;
        nDurability = 1;
    }
    int nMaxDurability = GetStats()->nDurability;
    DWORD dwCostRepair = GetRefObjData()->dwCostRepair;
    if (nMaxDurability - nDurability <= 0)
        return 0;
    double dPerPoint = (double)dwCostRepair / (double)nMaxDurability;
    if (dPerPoint < 1.0)
        dPerPoint = 1.0;
    else if (dPerPoint >= 9.9999997e37)
        dPerPoint = 9.9999997e37;
    return nCost + (int)(__int64)((double)(nMaxDurability - nDurability) * dPerPoint);
}

// 0x8BD0E0
bool CSOItem::IsRepairable()
{
    STypeID type(GetRefObjData()->wTypeBits);
    if (!(type.IsItem() && type.GetTID2() == 1))
        return true;
    for (MagicParamMap::iterator it = m_mapMagicParams.begin(); it != m_mapMagicParams.end(); ++it)
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if (!pOption)
            continue;
        SMagicOptionRecord* pRecord = pOption->GetData();
        if (IsNegativeOption(pRecord) && pRecord->strMOptName128 == s_szNotReparable)
            return false;
        if (pRecord->strMOptName128 == s_szRepair && (int)it->second <= 1)
            return false;
    }
    return true;
}

// 0x8BD660. A parameter of an unknown option is skipped (the original dereferences it).
bool CSOItem::HasRepairParam()
{
    for (MagicParamMap::iterator it = m_mapMagicParams.begin(); it != m_mapMagicParams.end(); ++it)
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if (pOption && pOption->GetData()->strMOptName128 == s_szRepair)
            return true;
    }
    return false;
}

// 0x8BAF10
bool CSOItem::CanTrade(BYTE bNotify)
{
    bool bCanTrade = false;
    int nTextId = TEXT_CANNOT_TRADE;
    SItemRecord* pRecord = GetRefObjData();
    if (pRecord && pRecord->byCanTrade)
    {
        bCanTrade = true;
        // A running time-limited equipment piece is not traded.
        if (GetRemainTime() > 0 && GetState() == 1 && STypeID(GetRefObjData()->wTypeBits).IsTypeId_3_1_14())
        {
            bCanTrade = false;
            nTextId = TEXT_CANNOT_TRADE_TIMED;
        }
    }
    if (bNotify == 1 && !bCanTrade)
        g_pCGInterface->ShowSystemMessage(1, nTextId, COLOR_SYSTEM_WARNING, 0, 1);
    return bCanTrade;
}

// 0x8BB570
bool CSOItem::CheckRequirements(WORD wChecks)
{
    if ((wChecks & REQ_VALID) && !m_bValid)
        return false;
    if (wChecks & REQ_EQUIPMENT)
    {
        STypeID type(GetRefObjData()->wTypeBits);
        if (!(type.IsItem() && type.GetTID2() == 1))
            return false;
    }
    if ((wChecks & REQ_DURABILITY) && GetStats()->nDurability && !GetDurability())
        return false;
    if ((wChecks & REQ_STRENGTH) && g_pLocalPlayer->m_wStrength < (int)GetRefObjData()->dwExt1C8)
        return false;
    if ((wChecks & REQ_INTELLECT) && g_pLocalPlayer->m_wIntellect < (int)GetRefObjData()->dwExt1CC)
        return false;

    if (wChecks & REQ_LEVEL)
    {
        // Any met character-level requirement passes; else an unmet one fails.
        bool bMet = true;
        for (int i = 0; i < 4; ++i)
        {
            if (GetRefObjData()->adwReqLevelType[i] != REQ_TYPE_LEVEL)
                continue;
            if (g_pLocalPlayer->m_byLevel >= (int)GetRefObjData()->adwReqLevel[i])
            {
                bMet = true;
                break;
            }
            bMet = false;
        }
        if (!bMet)
            return false;
    }

    if (wChecks & REQ_MASTERY)
    {
        bool bMet = true;
        for (int i = 0; i < 4; ++i)
        {
            if ((int)GetRefObjData()->adwReqLevelType[i] <= (int)REQ_TYPE_MASTERY_MIN)
                continue;
            SPlayerSkillLists::EntryMap& masteries =
                g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.masteries;
            SPlayerSkillLists::EntryMap::iterator itMastery = masteries.find(GetRefObjData()->adwReqLevelType[i]);
            if (itMastery == masteries.end() || !itMastery->second)
                continue;
            if (itMastery->second->byLevel >= (int)GetRefObjData()->adwReqLevel[i])
            {
                bMet = true;
                break;
            }
            bMet = false;
        }
        if (!bMet)
            return false;
    }

    if (wChecks & REQ_RACE)
    {
        SCharacterRecord* pChar = g_GlobalDataManager.GetCharacterData(g_pLocalPlayer->GetRefObjId());
        if (pChar->dwExt1C4 != GetRefObjData()->dwExt1C4 && GetRefObjData()->dwExt1C4 != 2)
            return false;
    }

    if (wChecks & REQ_GARMENT_SET)
    {
        // Garments and the other armors are not worn together.
        STypeID type(GetRefObjData()->wTypeBits);
        if (type.IsArmor() && !type.IsGarment())
        {
            for (int nSlot = 0; nSlot <= ARMOR_SLOT_LAST; ++nSlot)
            {
                CSOItem* pWorn = g_pCGInterface->GetMainPopup()->GetEquipment()->GetEquipSlotObject(nSlot);
                if (pWorn->m_bValid && pWorn->GetRefObjData()
                    && STypeID(pWorn->GetRefObjData()->wTypeBits).IsGarment())
                    return false;
            }
        }
        else if (type.IsGarment())
        {
            for (int nSlot = 0; nSlot <= ARMOR_SLOT_LAST; ++nSlot)
            {
                CSOItem* pWorn = g_pCGInterface->GetMainPopup()->GetEquipment()->GetEquipSlotObject(nSlot);
                if (pWorn->m_bValid && pWorn->GetRefObjData())
                {
                    STypeID worn(pWorn->GetRefObjData()->wTypeBits);
                    if (worn.IsArmor() && !worn.IsGarment())
                        return false;
                }
            }
        }
    }

    if (wChecks & REQ_COUNTRY)
    {
        SCharacterRecord* pChar = g_GlobalDataManager.GetCharacterData(g_pLocalPlayer->GetRefObjId());
        if (GetRefObjData()->byCountry != 3 && pChar->byCountry != GetRefObjData()->byCountry)
            return false;
    }

    if ((wChecks & REQ_GUILD_AUTHORITY) && g_pLocalPlayer && GetRefObjData()
        && STypeID(GetRefObjData()->wTypeBits).IsTypeId_3_1_6_16())
    {
        LWString strName = g_pLocalPlayer->GetCharName();
        SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(strName);
        if (pMember)
            return ((BYTE)GetRefObjData()->adwParamType[4] & pMember->byAuthority) != 0;
    }

    if (wChecks & REQ_RENT_ACTIVE)
    {
        DWORD dwState = GetRentInfo()->GetState();
        if (dwState == SRentItemRecord::RENT_STATE_NOT_YET || dwState == SRentItemRecord::RENT_STATE_EXPIRED)
            return false;
    }
    return true;
}

// 0x8BB9A0
bool CSOItem::CanUseFortressItem(BYTE byChecks)
{
    STypeID type(GetRefObjData()->wTypeBits);
    if (!type.IsTypeId_3_3_3(6) && !type.IsTypeId_3_3_3(7) && !type.IsTypeId_3_3_3(8)
        && !type.IsTypeId_3_3_3(9) && !type.IsTypeId_3_3_3(11)
        && !type.IsTypeId_3_3_6_2() && !type.IsTypeId_3_3_1_10())
        return true;

    if (byChecks & 1)
    {
        // The guild member's authority bits must meet the item's (when the item names any).
        LWString strName = g_pLocalPlayer->GetCharName();
        SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(strName);
        if (pMember && !((BYTE)GetRefObjData()->adwParamType[4] & pMember->byAuthority)
            && GetRefObjData()->adwParamType[4])
            return false;
    }
    if (byChecks & 2)
    {
        DWORD dwSiegeFlags = GetRefObjData()->adwParamType[1];
        if (((dwSiegeFlags & 1) && !g_pLocalPlayer->QuerySiegeFortress())
            || ((dwSiegeFlags & 2) && g_pLocalPlayer->QuerySiegeFortress()))
            return false;
    }
    if (byChecks & 4)
    {
        DWORD dwFortressId = g_charDependentData.m_guild.dwFortressId;
        if (((GetRefObjData()->adwParamType[2] & 1) && !g_GlobalDataManager.IsFortressWarActive(dwFortressId))
            || ((GetRefObjData()->adwParamType[2] & 2) && g_GlobalDataManager.IsFortressWarActive(dwFortressId)))
            return false;
    }
    if (STypeID(GetRefObjData()->wTypeBits).IsTypeId_3_3_3(8))
    {
        // The manual structure of the guild's side (an owner places barricades, an attacker camps).
        const wchar_t* pszOwnSide =
            g_charDependentData.IsSiegeGuild(g_charDependentData.m_guild.dwGuildId)
                ? L"ITEM_FORT_MANUAL_BATTLECAMP" : L"ITEM_FORT_MANUAL_BARRICADE";
        if (GetRefObjData()->strCodeName == pszOwnSide)
            return false;
    }
    return true;
}
