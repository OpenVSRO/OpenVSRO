#include "project/client_runtime_report.h"
#include "client/Data/CSkillData.h"

#include <stdarg.h>                             // va_list (FormatEffectLine)
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset

#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW, STRING_SEPARATORS_W
#include "client/RefDataString.h"               // SetRefDataString
#include "client/StringConvert.h"               // WideToLString
#include "client/CGlobalDataManager.h"          // g_GlobalDataManager (FindSkillDataOnDemand, FindMasteryData)
#include "client/CTextStringManager.h"          // g_TextStringManager (the tooltip texts)
#include "client/Data/MasteryData.h"            // CMasteryData, SMasteryRecord
#include "client/Data/SSkillTooltipInfo.h"      // SSkillTooltipInfo, SSkillTooltipRow

// 0x9609E0. The record's other members are written by ParseRecord.
CSkillData::CSkillData()
{
    memset(&m_params, 0, sizeof(m_params));
    memset(&m_accumulatedParams, 0, sizeof(m_accumulatedParams));
}

// 0x960240 (scalar deleting dtor 0x960980): the level lists, then the record.
CSkillData::~CSkillData()
{
}

// 0x9602B0
DWORD CSkillData::ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators)
{
    LWString strToken;

    m_record.dwID      = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwGroupID = (DWORD)pLine->ReadInt(NULL, true);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicCode, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strBasicGroup, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_record.dwBasicOriginal = (DWORD)pLine->ReadInt(NULL, true);
    m_record.byBasicLevel    = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byBasicActivity = (BYTE)pLine->ReadInt(NULL, true);

    m_record.dwBasicChainCode       = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwBasicRecycleCost     = (DWORD)pLine->ReadInt(NULL, true);
    m_record.nActionPreparingTime   = pLine->ReadInt(NULL, true);
    m_record.nActionCastingTime     = pLine->ReadInt(NULL, true);
    m_record.nActionDuration        = pLine->ReadInt(NULL, true);
    m_record.nActionReuseDelay      = pLine->ReadInt(NULL, true);
    m_record.nActionCoolTime        = pLine->ReadInt(NULL, true);
    m_record.nActionFlyingSpeed     = pLine->ReadInt(NULL, true);
    m_record.dwActionInterruptable  = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionOverlap        = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionAutoAttackType = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwActionInTown         = (DWORD)pLine->ReadInt(NULL, true);
    m_record.nActionRange           = pLine->ReadInt(NULL, true);

    m_record.byTargetRequired          = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeAnimal        = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeLand          = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetTypeBuilding      = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupSelf         = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupAlly         = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupParty        = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupEnemyM       = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupEnemyP       = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupNeutral      = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetGroupDontCare     = (BYTE)pLine->ReadInt(NULL, true);
    m_record.byTargetEtcSelectDeadBody = (BYTE)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 2; ++i)
        m_record.adwReqCommonMastery[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.abyReqCommonMasteryLevel[i] = (BYTE)pLine->ReadInt(NULL, true);
    m_record.nReqCommonStr = pLine->ReadInt(NULL, true);
    m_record.nReqCommonInt = pLine->ReadInt(NULL, true);
    for (int i = 0; i < 3; ++i)
        m_record.adwReqLearnSkill[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 3; ++i)
        m_record.abyReqLearnSkillLevel[i] = (BYTE)pLine->ReadInt(NULL, true);
    m_record.dwReqLearnSP   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwReqLearnRace = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.adwReqRestriction[i] = (DWORD)pLine->ReadInt(NULL, true);
    for (int i = 0; i < 2; ++i)
        m_record.adwReqCastWeapon[i] = (DWORD)pLine->ReadInt(NULL, true);

    m_record.nConsumeHP      = pLine->ReadInt(NULL, true);
    m_record.nConsumeMP      = pLine->ReadInt(NULL, true);
    m_record.wConsumeHPRatio = (WORD)pLine->ReadInt(NULL, true);
    m_record.wConsumeMPRatio = (WORD)pLine->ReadInt(NULL, true);
    m_record.dwConsumeWHAN   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillTab    = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillPage   = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillColumn = (DWORD)pLine->ReadInt(NULL, true);
    m_record.dwUISkillRow    = (DWORD)pLine->ReadInt(NULL, true);

    // The icon file is a narrow column; the texts are text-table keys.
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUIIconFile, WideToLString(strToken.c_str()).c_str(), REFDATA_FOLDER_ICON);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillName, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillToolTip, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillToolTipDesc, strToken.c_str(), REFDATA_FOLDER_NONE);
    pLine->ReadToken(&strToken, pSeparators, true, false);
    SetRefDataString(&m_record.strUISkillStudyDesc, strToken.c_str(), REFDATA_FOLDER_NONE);
    m_record.nAIAttackChance = pLine->ReadInt(NULL, true);
    m_record.dwAISkillType   = (DWORD)pLine->ReadInt(NULL, true);

    for (int i = 0; i < 50; ++i)
        m_record.anParam[i] = pLine->ReadInt(NULL, true);

    // The chain ids are set by CGlobalDataManager::BuildSkillChains.
    m_record.dwChainRootID = 0;
    m_record.dwChainPrevID = 0;
    m_record.bEnabled = (m_record.dwReqLearnSP != 0);
    BindSkillParameterPointers(this);
    return m_record.dwID;
}

// 0x95FF90
void CSkillData::ClearLevelLinks()
{
    m_listPreviousLevels.clear();
    m_listNextLevels.clear();
}

// 0x96CF90
void CSkillData::AddPreviousLevel(CSkillData* pSkill)
{
    m_listPreviousLevels.push_back(pSkill);
}

// 0x96CFD0
void CSkillData::AddNextLevel(CSkillData* pSkill)
{
    m_listNextLevels.push_back(pSkill);
}

// 0x95FC40
void CSkillData::ClearEffects()
{
    for (int i = 0; i < 24; ++i)
    {
        m_anEffectValue[i] = 0;
        m_abyEffectFlag[i] = 0;
    }
    memset(&m_accumulatedParams, 0, sizeof(m_accumulatedParams));
}

// 0x95F510: a skill that hurts its target - not a passive (Param1 4), needs a target, no 'abnb' -
// with an attack, imbue, abnormal-state, damage-over-time or aggro code (CICPlayer picks the
// auto-attack target with it).
BOOL CSkillData::HasActiveEffects() const
{
    if (m_record.anParam[0] == 4 || !m_record.byTargetRequired || m_params.pAbnb)
        return FALSE;
    return m_params.pAtt || m_params.pColdImbue1 || m_params.pColdImbue2 || m_params.pLightningImbue
        || m_params.pFireImbue || m_params.pPs || m_params.pZb
        || m_params.pSe || m_params.pRt || m_params.pSl || m_params.pFe || m_params.pMy || m_params.pBl
        || m_params.pDn || m_params.pSt || m_params.pDs || m_params.pCa || m_params.pCssr
        || m_params.pCsit || m_params.pCspd || m_params.pCsmd || m_params.pCshp || m_params.pCsmp
        || m_params.pLfst || m_params.pTb || m_params.pCk || m_params.pPdmg || m_params.pTerd
        || m_params.pThrd || m_params.pHitm || m_params.pTnt2;
}

namespace
{
    // The effect slots of AccumulateEffects (m_anEffectValue / m_abyEffectFlag) in slot order:
    // 0..4 the imbues, 5..20 the abnormal states, 21 'tb', 22 'kb' (its first value), 23 'ko'.
    const DWORD* SSkillParamPointers::* const s_apEffectSlotParam[24] =
    {
        &SSkillParamPointers::pColdImbue1, &SSkillParamPointers::pColdImbue2,
        &SSkillParamPointers::pLightningImbue, &SSkillParamPointers::pFireImbue, &SSkillParamPointers::pPs,
        &SSkillParamPointers::pSe,   &SSkillParamPointers::pRt,   &SSkillParamPointers::pSl,
        &SSkillParamPointers::pFe,   &SSkillParamPointers::pMy,   &SSkillParamPointers::pBl,
        &SSkillParamPointers::pDn,   &SSkillParamPointers::pSt,   &SSkillParamPointers::pDs,
        &SSkillParamPointers::pCa,   &SSkillParamPointers::pCssr, &SSkillParamPointers::pCsit,
        &SSkillParamPointers::pCspd, &SSkillParamPointers::pCsmd, &SSkillParamPointers::pCshp,
        &SSkillParamPointers::pCsmp, &SSkillParamPointers::pTb,
        &SSkillParamPointers::pKb,   &SSkillParamPointers::pKo,
    };
    const int kKnockbackEffectSlot = 22;
    const int kKnockdownEffectSlot = 23;
}

// 0x95F690: for every effect code of one chain level: take its values into pAccumulated, the
// probability (the first value of 'kb') into the slot value and add the hit count ('mc' second
// value, 1 without 'mc') to the slot count. 'ko' also keeps its level.
void CSkillData::AccumulateEffects(const SSkillParamPointers* pLevelParams, SSkillParamPointers* pAccumulated)
{
    for (int nSlot = 0; nSlot < 24; ++nSlot)
    {
        const DWORD* SSkillParamPointers::* pParam = s_apEffectSlotParam[nSlot];
        const DWORD* pValues = pLevelParams->*pParam;
        if (!pValues)
            continue;
        pAccumulated->*pParam = pValues;
        m_anEffectValue[nSlot] = (int)(nSlot == kKnockbackEffectSlot ? pValues[0] : pValues[1]);
        if (nSlot == kKnockdownEffectSlot)
            m_nKnockdownLevel = (int)pValues[0];
        if (pLevelParams->pMc)
            m_abyEffectFlag[nSlot] += (BYTE)pLevelParams->pMc[1];
        else
            ++m_abyEffectFlag[nSlot];
    }
}

// ================================================================================================
// The tooltip builders (0x96B150 .. 0x96E480)
// ================================================================================================

namespace
{
    // The UI text of the text key pszKey.
    const wchar_t* UiText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // Append pszLine and a line break.
    void AppendLine(LWString* pText, const wchar_t* pszLine)
    {
        pText->append(pszLine);
        pText->append(1, L'\n');
    }

    // The name key of a weapon type of the skill / item tables (ReqCast_Weapon, 'reqi' second value);
    // NULL for the others.
    const wchar_t* WeaponTypeKey(DWORD dwWeaponType)
    {
        switch (dwWeaponType)
        {
        case 2:  return L"PARAM_WEAPON_SWORD";
        case 3:  return L"PARAM_WEAPON_BLADE";
        case 4:  return L"PARAM_WEAPON_SPEAR";
        case 5:  return L"PARAM_WEAPON_TBLADE";
        case 6:  return L"PARAM_WEAPON_BOW";
        case 7:  return L"UIO_NEWCHAR_STT_EU_ONEHANDSWORD";
        case 8:  return L"UIO_NEWCHAR_STT_EU_TWOHANDSWORD";
        case 9:  return L"UIO_NEWCHAR_STT_EU_DUELAXE";
        case 10: return L"UIO_NEWCHAR_STT_EU_DARKSTAFF";
        case 11: return L"UIO_NEWCHAR_STT_EU_TWOHANDSTAFF";
        case 12: return L"UIO_NEWCHAR_STT_EU_CROSSBOW";
        case 13: return L"UIO_NEWCHAR_STT_EU_DAGGER";
        case 14: return L"UIO_NEWCHAR_STT_EU_HARP";
        case 15: return L"UIO_NEWCHAR_STT_EU_ONEHANDSTAFF";
        }
        return NULL;
    }

    // One accumulated effect line of AppendAccumulatedEffectDescription: the effect slot's name key
    // and the parameter code whose values the line shows.
    struct SEffectLine
    {
        const wchar_t*                      pszKey;
        const DWORD* SSkillParamPointers::* pParam;
    };

    // Effect slots 0..4: the imbues (slot 3, 'bu', also shows its level).
    const SEffectLine s_aImbueLines[5] =
    {
        { L"PARAM_FZ", &SSkillParamPointers::pColdImbue1 },
        { L"PARAM_FB", &SSkillParamPointers::pColdImbue2 },
        { L"PARAM_ES", &SSkillParamPointers::pLightningImbue },
        { L"PARAM_BU", &SSkillParamPointers::pFireImbue },
        { L"PARAM_PS", &SSkillParamPointers::pPs },
    };
    const int kFireImbueSlot = 3;

    // Effect slots 5..20: the abnormal states (grade, probability, count, duration).
    const SEffectLine s_aStateLines[16] =
    {
        { L"PARAM_SLEEP",     &SSkillParamPointers::pSe },
        { L"PARAM_ROOT",      &SSkillParamPointers::pRt },
        { L"PARAM_SLOW",      &SSkillParamPointers::pSl },
        { L"PARAM_FEAR",      &SSkillParamPointers::pFe },
        { L"PARAM_MYOPIA",    &SSkillParamPointers::pMy },
        { L"PARAM_BLOOD",     &SSkillParamPointers::pBl },
        { L"PARAM_DN",        &SSkillParamPointers::pDn },
        { L"PARAM_STUN",      &SSkillParamPointers::pSt },
        { L"PARAM_DISEASE",   &SSkillParamPointers::pDs },
        { L"PARAM_CHAOS",     &SSkillParamPointers::pCa },
        { L"PARAM_CURSE_STR", &SSkillParamPointers::pCssr },
        { L"PARAM_CURSE_INT", &SSkillParamPointers::pCsit },
        { L"PARAM_CURSE_PD",  &SSkillParamPointers::pCspd },
        { L"PARAM_CURSE_MD",  &SSkillParamPointers::pCsmd },
        { L"PARAM_CURSE_HP",  &SSkillParamPointers::pCshp },
        { L"PARAM_CURSIE_MP", &SSkillParamPointers::pCsmp },
    };
    const int kFirstStateSlot = 5;
    const int kTimeBombSlot   = 21;     // 'tb'
    const int kKnockbackSlot  = 22;     // 'kb'
    const int kKnockdownSlot  = 23;     // 'ko'

    // Append one requirement row to pInfo->listRows.
    void AddTooltipRow(SSkillTooltipInfo* pInfo, DWORD dwKind, DWORD dwValue, const wchar_t* pszText)
    {
        SSkillTooltipRow row;
        row.dwKind  = dwKind;
        row.dwValue = dwValue;
        row.strText.assign(pszText);
        pInfo->listRows.push_back(row);
    }
}

// ------------------------------------------------------------------------------------------------
// AppendEffectDescription 0x960B50: one line per parameter code of the skill, in a fixed code order.
// The original formats every line into one 512-character stack buffer and appends it; a few codes
// append the buffer without formatting it first (the previous line again). Here such a code adds no
// line; the buffer is still shared by the line groups below.
// ------------------------------------------------------------------------------------------------

namespace
{
    const int kEffectLineSize = 512;

    // swprintf_s into the shared line buffer.
    void FormatEffectLine(wchar_t* pszLine, const wchar_t* pszFormat, ...)
    {
        va_list args;
        va_start(args, pszFormat);
        vswprintf_s(pszLine, kEffectLineSize, pszFormat, args);
        va_end(args);
    }

    // The most common line: "<key> <value> <suffix key>" in pszFormat ("%s %d %s", "%s %d%% %s").
    void AppendStatLine(LWString* pText, wchar_t* pszLine, const wchar_t* pszFormat, const wchar_t* pszKey,
                        DWORD dwValue, const wchar_t* pszSuffixKey)
    {
        FormatEffectLine(pszLine, pszFormat, UiText(pszKey), dwValue, UiText(pszSuffixKey));
        AppendLine(pText, pszLine);
    }

    // A two-value increase code: the flat value (first) and the ratio (second), each when nonzero.
    void AppendFlatAndRatioLines(LWString* pText, wchar_t* pszLine, const DWORD* pValues,
                                 const wchar_t* pszFlatKey, const wchar_t* pszRatioKey,
                                 const wchar_t* pszSuffixKey)
    {
        if (pValues[0])
            AppendStatLine(pText, pszLine, L"%s %d %s", pszFlatKey, pValues[0], pszSuffixKey);
        if (pValues[1])
            AppendStatLine(pText, pszLine, L"%s %d%% %s", pszRatioKey, pValues[1], pszSuffixKey);
    }

    // A physical / magical code: the first value's bits 4 (physical) and 8 (magical) pick the line.
    void AppendPhysicalMagicalLines(LWString* pText, wchar_t* pszLine, const wchar_t* pszFormat,
                                    const DWORD* pValues, const wchar_t* pszSuffixKey)
    {
        if (pValues[0] & 4)
            AppendStatLine(pText, pszLine, pszFormat, L"UIIT_STT_PHY_DAMAGE", pValues[1], pszSuffixKey);
        if (pValues[0] & 8)
            AppendStatLine(pText, pszLine, pszFormat, L"UIIT_STT_MAG_DAMAGE", pValues[1], pszSuffixKey);
    }

    // The duration, link, attack and defence codes ('dura' .. 'mc').
    void AppendCombatEffectLines(const SSkillParamPointers& params, LWString* pText, wchar_t* pszLine)
    {
        if (const DWORD* pDura = params.pDura)
        {
            if (pDura[0] < 10000)
                FormatEffectLine(pszLine, L"%s %.1f %s", UiText(L"PARAM_DURA"), (double)pDura[0] / 1000.0,
                                 UiText(L"PARAM_SECOND"));
            else if (pDura[0] <= 86400000)
                FormatEffectLine(pszLine, L"%s %d %s", UiText(L"PARAM_DURA"), pDura[0] / 1000,
                                 UiText(L"PARAM_SECOND"));
            else
                FormatEffectLine(pszLine, L"%s %d%s", UiText(L"PARAM_DURA"), pDura[0] / 1000 / 86400,
                                 UiText(L"PARAM_DAY"));
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pLnks = params.pLnks)
        {
            if (pLnks[1])
                AppendStatLine(pText, pszLine, L"%s %d%s", L"UIIT_STT_EU_LINK_INTERVAL", pLnks[1] / 10,
                               L"UIIT_STT_DISTANCE_UNIT");
            if (pLnks[2])
            {
                FormatEffectLine(pszLine, L"%s %d", UiText(L"UIIT_STT_EU_LINK_AMOUNT"), pLnks[2]);
                AppendLine(pText, pszLine);
            }
        }
        // 'att': kind bits, probability, minimum, maximum.
        if (const DWORD* pAtt = params.pAtt)
        {
            if (pAtt[2] && pAtt[3])
            {
                if (pAtt[0] & 4)
                    FormatEffectLine(pszLine, L"%s %d~%d (%d%%)", UiText(L"PARAM_PA"), pAtt[2], pAtt[3], pAtt[1]);
                else if (pAtt[0] & 8)
                    FormatEffectLine(pszLine, L"%s %d~%d (%d%%)", UiText(L"PARAM_MA"), pAtt[2], pAtt[3], pAtt[1]);
                if (pAtt[0] & (4 | 8))
                    AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pKo = params.pKo)
        {
            FormatEffectLine(pszLine, L"%s %d%%(%s %d)", UiText(L"PARAM_KO"), pKo[1], UiText(L"UIIT_STT_LEVEL_LV"),
                             pKo[0]);
            AppendLine(pText, pszLine);
        }
        // 'da': the damage ratio in percent (100: unchanged); 'reqc' adds the "no stacking" note.
        if (const DWORD* pDa = params.pDa)
        {
            if (pDa[0] != 100)
            {
                FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_DA"), pDa[0] - 100, UiText(L"PARAM_INCREASE"));
                pText->append(pszLine);
                if (params.pReqc && params.pReqc[0])
                    pText->append(UiText(L"PARAM_SKILL_ABILITY_NST"));
                pText->append(1, L'\n');
            }
        }
        if (const DWORD* pCr = params.pCr)
            AppendFlatAndRatioLines(pText, pszLine, pCr, L"PARAM_CRITICAL", L"PARAM_CRITICAL", L"PARAM_INCREASE");
        if (const DWORD* pCk = params.pCk)
        {
            FormatEffectLine(pszLine, L"%s %d%%", UiText(L"PARAM_CK"), pCk[0]);
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pRu = params.pRu)
        {
            FormatEffectLine(pszLine, L"%s %.1fm %s", UiText(L"PARAM_RU"), (double)pRu[0] / 10.0,
                             UiText(L"PARAM_INCREASE"));
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pKb = params.pKb)
        {
            FormatEffectLine(pszLine, L"%s %d%%", UiText(L"PARAM_KB"), pKb[0]);
            AppendLine(pText, pszLine);
        }
        // 'defp': physical / magical defence, then the passive-skill limit (its text is the format).
        if (const DWORD* pDefp = params.pDefp)
        {
            if (pDefp[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_PD", pDefp[0], L"PARAM_INCREASE");
            if (pDefp[1])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_MD", pDefp[1], L"PARAM_INCREASE");
            if (pDefp[2])
            {
                FormatEffectLine(pszLine, UiText(L"UIIT_STT_EU_PSKILL_LIMIT_APPLY"), pDefp[2]);
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pDefr = params.pDefr)
        {
            if (pDefr[0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_PD", pDefr[0], L"PARAM_INCREASE");
            if (pDefr[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_MD", pDefr[1], L"PARAM_INCREASE");
        }
        if (const DWORD* pAr = params.pAr)
        {
            if (pAr[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_PR", pAr[0], L"PARAM_INCREASE");
            if (pAr[1])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_MR", pAr[1], L"PARAM_INCREASE");
        }
        // 'dar': the damage-decrease ratio ("<damage> <decrease ratio> <value>").
        if (const DWORD* pDar = params.pDar)
        {
            if (pDar[0] & 4)
            {
                FormatEffectLine(pszLine, L"%s %s %d", UiText(L"UIIT_STT_PHY_DAMAGE"), UiText(L"PARAM_DECREASE_RATIO"),
                                 pDar[1]);
                AppendLine(pText, pszLine);
            }
            if (pDar[0] & 8)
            {
                FormatEffectLine(pszLine, L"%s %s %d", UiText(L"UIIT_STT_MAG_DAMAGE"), UiText(L"PARAM_DECREASE_RATIO"),
                                 pDar[1]);
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pOdar = params.pOdar)
            AppendPhysicalMagicalLines(pText, pszLine, L"%s %d%% %s", pOdar, L"PARAM_ABSORB");
        if (const DWORD* pDru = params.pDru)
        {
            if (pDru[0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"UIIT_STT_PHY_DAMAGE", pDru[0], L"PARAM_INCREASE");
            if (pDru[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"UIIT_STT_MAG_DAMAGE", pDru[1], L"PARAM_INCREASE");
        }
        if (const DWORD* pBr = params.pBr)
        {
            if (pBr[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_BLOCKING", pBr[1], L"PARAM_INCREASE");
        }
        if (const DWORD* pHr = params.pHr)
            AppendFlatAndRatioLines(pText, pszLine, pHr, L"PARAM_HR", L"PARAM_HR", L"PARAM_INCREASE");
        if (const DWORD* pHwir = params.pHwir)
        {
            if (pHwir[0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"UIIT_CTL_TC_ACQUISITION_WHAN", pHwir[0],
                               L"PARAM_INCREASE");
        }
        if (const DWORD* pEr = params.pEr)
            AppendFlatAndRatioLines(pText, pszLine, pEr, L"PARAM_ER", L"PARAM_ER", L"PARAM_INCREASE");
        // 'onff': the MP a toggled skill consumes per period (its text is the format); nothing without
        // the MP value.
        if (const DWORD* pOnff = params.pOnff)
        {
            if (pOnff[1])
            {
                FormatEffectLine(pszLine, UiText(L"PARAM_ONFF_CONSUME_MP"), pOnff[0] / 1000, pOnff[1]);
                AppendLine(pText, pszLine);
            }
        }
        // 'mc': kind 2 hits the target pMc[1] times.
        if (const DWORD* pMc = params.pMc)
        {
            if (pMc[0] == 2 && pMc[1] >= 2)
                AppendStatLine(pText, pszLine, L"%s %d%s", L"PARAM_MC_COUNT", pMc[1], L"UIIT_STT_COUNT");
        }
    }

    // One 'efr' area line: the area kind (second value) picks the text; 1 near, 2 front (radius,
    // simultaneous targets), 3 / 4 piercing (count, damage decrease), 5 blank, 6 transition (distance,
    // count). Other kinds leave the buffer as it is and give false.
    bool FormatAreaLine(wchar_t* pszLine, const DWORD* pEfr)
    {
        switch (pEfr[1])
        {
        case 1:
        case 2:
        {
            const wchar_t* pszRange = UiText(pEfr[1] == 1 ? L"UIIT_STT_NEAR_RANGE" : L"UIIT_STT_FRONT_RANGE");
            if (pEfr[3])
                FormatEffectLine(pszLine, L"%s %s %.1fm (%s %d)", pszRange, UiText(L"UIIT_STT_RADIUS"),
                                 (double)pEfr[2] / 10.0, UiText(L"UIIT_STT_SAME_TIME_ATTACK"), pEfr[3]);
            else
                FormatEffectLine(pszLine, L"%s %s %.1fm", pszRange, UiText(L"UIIT_STT_RADIUS"),
                                 (double)pEfr[2] / 10.0);
            break;
        }
        case 3:
        case 4:
            if (pEfr[4])
                FormatEffectLine(pszLine, L"%s (%s %d), %s %s -%d%%", UiText(L"UIIT_STT_PIERCING_RANGE"),
                                 UiText(L"UIIT_STT_PIERCING_NUM"), pEfr[3], UiText(L"UIIT_STT_DAMAGE"),
                                 UiText(L"PARAM_DECREASE"), pEfr[4]);
            else
                FormatEffectLine(pszLine, L"%s (%s %d)", UiText(L"UIIT_STT_PIERCING_RANGE"),
                                 UiText(L"UIIT_STT_PIERCING_NUM"), pEfr[3]);
            break;
        case 5:
            FormatEffectLine(pszLine, L" ");
            break;
        case 6:
            if (pEfr[3])
                FormatEffectLine(pszLine, L"%s %s %.1fm (%s %d)", UiText(L"UIIT_STT_TRANSITION_RANGE"),
                                 UiText(L"UIIT_STT_DISTANCE"), (double)pEfr[2] / 10.0,
                                 UiText(L"UIIT_STT_TRANSITION_COUNT"), pEfr[3]);
            else
                FormatEffectLine(pszLine, L"%s %s %.1fm", UiText(L"UIIT_STT_TRANSITION_RANGE"),
                                 UiText(L"UIIT_STT_DISTANCE"), (double)pEfr[2] / 10.0);
            break;
        default:
            return false;
        }
        return true;
    }

    // The three 'efr' area codes. A trap of the fire wizard skips its third area (first value 3); an
    // unknown kind adds no line (the original appends the buffer for it, except kind 7 of the first).
    void AppendAreaLines(const SSkillParamPointers& params, const SSkillRecord& record, LWString* pText,
                         wchar_t* pszLine)
    {
        for (int i = 0; i < 3; ++i)
        {
            const DWORD* pEfr = params.apEfr[i];
            if (!pEfr)
                continue;
            if (pEfr[0] == 3 && (record.strUISkillName == L"SN_SKILL_EU_WIZARD_FIREA_TRAP_A"
                                 || record.strUISkillName == L"SN_SKILL_EU_WIZARD_FIREA_TRAP_B"))
                continue;
            if (FormatAreaLine(pszLine, pEfr))
                AppendLine(pText, pszLine);
        }
    }

    // The HP / MP, heal, power, haste, regeneration, attack-power and teleport codes ('hpi' .. 'summ').
    void AppendSupportEffectLines(const SSkillParamPointers& params, LWString* pText, wchar_t* pszLine)
    {
        if (const DWORD* pHpi = params.pHpi)
        {
            if (pHpi[0])
            {
                FormatEffectLine(pszLine, L"%s%s %d %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_HP"), pHpi[0],
                                 UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
            if (pHpi[1])
            {
                FormatEffectLine(pszLine, L"%s%s %d%% %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_HP"), pHpi[1],
                                 UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pMpi = params.pMpi)
        {
            if (pMpi[0])
            {
                FormatEffectLine(pszLine, L"%s%s %d %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MP"), pMpi[0],
                                 UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
            if (pMpi[1])
            {
                FormatEffectLine(pszLine, L"%s%s %d%% %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MP"), pMpi[1],
                                 UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
        }
        // 'rhru': the received HP heal and (second value) the received MP heal.
        if (const DWORD* pRhru = params.pRhru)
        {
            if (pRhru[0])
            {
                FormatEffectLine(pszLine, L"%s %s %s %d%% %s", UiText(L"PARAM_HP"), UiText(L"UIIT_STT_EU_HEAL"),
                                 UiText(L"UIIT_STT_EU_RECEIVE_AMOUNT"), pRhru[0], UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
            if (pRhru[1])
            {
                // (The original's format has one %s too few: the text pointer is printed as the number
                // and the value lands in the last %s.)
                FormatEffectLine(pszLine, L"%s %s %d%% %s", UiText(L"PARAM_PSKILL_CONSUME_MP"),
                                 UiText(L"UIIT_STT_EU_RECEIVE_AMOUNT"), pRhru[1], UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pDcmp = params.pDcmp)
        {
            if (pDcmp[0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_PSKILL_CONSUME_MP", pDcmp[0], L"PARAM_DECREASE");
        }
        // 'pw': kind bits, HP, attack (physical / magical), resistance (physical / magical).
        if (const DWORD* pPw = params.pPw)
        {
            if (pPw[1])
            {
                FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_HP"), pPw[1]);
                AppendLine(pText, pszLine);
            }
            if (pPw[2])
            {
                if (pPw[0] & 4)
                {
                    FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_PD"), pPw[2]);
                    AppendLine(pText, pszLine);
                }
                if (pPw[0] & 8)
                {
                    FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_MD"), pPw[2]);
                    AppendLine(pText, pszLine);
                }
            }
            if (pPw[3])
            {
                if (pPw[0] & 4)
                {
                    FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_PR"), pPw[3]);
                    AppendLine(pText, pszLine);
                }
                if (pPw[0] & 8)
                {
                    FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_MR"), pPw[3]);
                    AppendLine(pText, pszLine);
                }
            }
        }
        // 'hste' / 'hst2' / 'hst3': the movement speed.
        const DWORD* apHaste[3] = { params.pHste, params.pHst2, params.pHst3 };
        for (int i = 0; i < 3; ++i)
        {
            if (apHaste[i] && apHaste[i][0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_HSTE", apHaste[i][0], L"PARAM_INCREASE");
        }
        // 'irgc': the HP / MP regeneration.
        if (const DWORD* pIrgc = params.pIrgc)
        {
            if (pIrgc[0])
            {
                FormatEffectLine(pszLine, L"%s %s %d%% %s", UiText(L"PARAM_HP"), UiText(L"PARAM_IRGC"), pIrgc[0],
                                 UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
            if (pIrgc[1])
            {
                FormatEffectLine(pszLine, L"%s %s %d%% %s", UiText(L"PARAM_MP"), UiText(L"PARAM_IRGC"), pIrgc[1],
                                 UiText(L"PARAM_INCREASE"));
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pApru = params.pApru)
        {
            if (pApru[0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_PA", pApru[0], L"PARAM_INCREASE");
            if (pApru[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_MA", pApru[1], L"PARAM_INCREASE");
        }
        if (const DWORD* pApau = params.pApau)
        {
            if (pApau[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_PA", pApau[0], L"PARAM_INCREASE");
            if (pApau[1])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_MA", pApau[1], L"PARAM_INCREASE");
        }
        // 'spda': speed decrease ratio, attack power increase.
        if (const DWORD* pSpda = params.pSpda)
        {
            if (pSpda[0])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_SPD", pSpda[0], L"PARAM_DECREASE");
            if (pSpda[1])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_PA", pSpda[1], L"PARAM_INCREASE");
        }
        if (const DWORD* pTerd = params.pTerd)
        {
            if (pTerd[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_ER", pTerd[0], L"PARAM_DECREASE");
        }
        if (const DWORD* pThrd = params.pThrd)
        {
            if (pThrd[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_HR", pThrd[0], L"PARAM_DECREASE");
        }
        // 'tele' / 'tel2': the teleport distance (decimetres).
        if (params.pTele && params.pTele[0])
        {
            FormatEffectLine(pszLine, L"%s %.1fm", UiText(L"PARAM_TELE"), (double)params.pTele[1] / 10.0);
            AppendLine(pText, pszLine);
        }
        if (params.pTel2 && params.pTel2[1])
        {
            FormatEffectLine(pszLine, L"%s %.1fm", UiText(L"PARAM_TELE"), (double)params.pTel2[1] / 10.0);
            AppendLine(pText, pszLine);
        }
        if (params.pPola && params.pPola[1])
        {
            FormatEffectLine(pszLine, L"%s(%s %d)", UiText(L"PARAM_POLA"), UiText(L"UIIT_STT_LEVEL_LV"),
                             params.pPola[1]);
            AppendLine(pText, pszLine);
        }
        // 'summ': duration (when the skill has no 'dura'), attack power, magic power of the summon.
        if (const DWORD* pSumm = params.pSumm)
        {
            if (!params.pDura)
                AppendStatLine(pText, pszLine, L"%s %d%s", L"PARAM_DURA", pSumm[0] / 1000, L"PARAM_SECOND");
            if (pSumm[3])
            {
                FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_PA"), pSumm[3]);
                AppendLine(pText, pszLine);
            }
            if (pSumm[4])
            {
                FormatEffectLine(pszLine, L"%s %d", UiText(L"PARAM_MA"), pSumm[4]);
                AppendLine(pText, pszLine);
            }
        }
    }

    // The imbues, the abnormal states and the time bomb (the effect slots of AccumulateEffects, one
    // level only).
    void AppendStateEffectLines(const SSkillParamPointers& params, LWString* pText, wchar_t* pszLine)
    {
        for (int nSlot = 0; nSlot < 5; ++nSlot)
        {
            const DWORD* pValues = params.*s_aImbueLines[nSlot].pParam;
            if (!pValues)
                continue;
            if (nSlot == kFireImbueSlot)
                FormatEffectLine(pszLine, L"%s%s %d%% (%s%d, %s %d)", UiText(s_aImbueLines[nSlot].pszKey),
                                 UiText(L"UIIT_STT_PROBABILITY"), pValues[1], UiText(L"PARAM_POWER"), pValues[0],
                                 UiText(L"UIIT_STT_LEVEL_LV"), pValues[2]);
            else
                FormatEffectLine(pszLine, L"%s%s %d%% (%s%d)", UiText(s_aImbueLines[nSlot].pszKey),
                                 UiText(L"UIIT_STT_PROBABILITY"), pValues[1], UiText(L"PARAM_POWER"), pValues[0]);
            AppendLine(pText, pszLine);
        }

        // The states: duration (ms), probability, grade. Bleeding also shows a multi-hit count.
        for (int i = 0; i < 16; ++i)
        {
            const DWORD* pValues = params.*s_aStateLines[i].pParam;
            if (!pValues)
                continue;
            const DWORD* pMc = params.pMc;
            if (s_aStateLines[i].pParam == &SSkillParamPointers::pBl && pMc && pMc[0] == 2 && pMc[1] >= 2)
                FormatEffectLine(pszLine, L"%s %d%s (%s%d%% %d%s, %.1f%s)", UiText(s_aStateLines[i].pszKey),
                                 pValues[2], UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"), pValues[1],
                                 pMc[1], UiText(L"UIIT_STT_COUNT"), (double)pValues[0] / 1000.0,
                                 UiText(L"PARAM_SECOND"));
            else
                FormatEffectLine(pszLine, L"%s %d%s (%s%d%%, %.1f%s)", UiText(s_aStateLines[i].pszKey), pValues[2],
                                 UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"), pValues[1],
                                 (double)pValues[0] / 1000.0, UiText(L"PARAM_SECOND"));
            AppendLine(pText, pszLine);
        }

        if (const DWORD* pTb = params.pTb)
        {
            FormatEffectLine(pszLine, L"%s %d%s (%s%d%%)", UiText(L"PARAM_TIME_BOMB"), pTb[2],
                             UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"), pTb[1]);
            AppendLine(pText, pszLine);
        }
    }

    // The link, absorb, reflect and maximum-decrease codes ('lkdr' .. 'pmdg'). 'msch' only shows in
    // the short description.
    void AppendLinkEffectLines(const SSkillParamPointers& params, BYTE bExtended, LWString* pText,
                               wchar_t* pszLine)
    {
        if (const DWORD* pLkdr = params.pLkdr)
            AppendPhysicalMagicalLines(pText, pszLine, L"%s %d%% %s", pLkdr, L"PARAM_ABSORB");
        if (const DWORD* pLkag = params.pLkag)
            AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_AGGRO", pLkag[0], L"PARAM_ABSORB");
        if (const DWORD* pLkdd = params.pLkdd)
        {
            FormatEffectLine(pszLine, L"%s %s %d%%", UiText(L"UIIT_STT_DAMAGE"),
                             UiText(L"UIIT_STT_EU_DISPERSION_RATIO"), pLkdd[0]);
            AppendLine(pText, pszLine);
        }
        // The weapon-ratio reflections: physical 'pwtt' / 'pwdt', the others magical.
        const struct
        {
            const DWORD* pValues;
            const wchar_t* pszKey;
        } aReflect[7] =
        {
            { params.pPwtt, L"PARAM_WEAPON_PA_RATIO" }, { params.pMwtt, L"PARAM_WEAPON_MA_RATIO" },
            { params.pPwdt, L"PARAM_WEAPON_PA_RATIO" }, { params.pMwdt, L"PARAM_WEAPON_MA_RATIO" },
            { params.pMwhh, L"PARAM_WEAPON_MA_RATIO" }, { params.pMwmh, L"PARAM_WEAPON_MA_RATIO" },
            { params.pMwhs, L"PARAM_WEAPON_MA_RATIO" },
        };
        for (int i = 0; i < 7; ++i)
        {
            if (aReflect[i].pValues)
                AppendStatLine(pText, pszLine, L"%s %d%% %s", aReflect[i].pszKey, aReflect[i].pValues[0],
                               L"PARAM_REFLECT");
        }
        // 'lkdh': the damage absorbed into HP (first) / MP (second), up to the third value.
        if (const DWORD* pLkdh = params.pLkdh)
        {
            if (pLkdh[0])
            {
                FormatEffectLine(pszLine, L"%s %d%% %s%s (%s%d)", UiText(L"UIIT_STT_DAMAGE"), pLkdh[0],
                                 UiText(L"PARAM_HP"), UiText(L"PARAM_ABSORB"), UiText(L"PARAM_MAX"), pLkdh[2]);
                AppendLine(pText, pszLine);
            }
            if (pLkdh[1])
            {
                FormatEffectLine(pszLine, L"%s %d%% %s%s (%s%d)", UiText(L"UIIT_STT_DAMAGE"), pLkdh[1],
                                 UiText(L"PARAM_MP"), UiText(L"PARAM_ABSORB"), UiText(L"PARAM_MAX"), pLkdh[2]);
                AppendLine(pText, pszLine);
            }
        }
        // 'mcap': the monster capture of the transformation item, up to monster level pMcap[0].
        if (const DWORD* pMcap = params.pMcap)
        {
            FormatEffectLine(pszLine, L"%s %s (%s %s %s %d)", UiText(L"SN_ITEM_ETC_TRANS_MONSTER"),
                             UiText(L"UIIT_STT_EU_MAKE"), UiText(L"UIIT_STT_EU_POSSIBLE"), UiText(L"UIIT_STT_MONSTER"),
                             UiText(L"PARAM_LV"), pMcap[0]);
            AppendLine(pText, pszLine);
        }
        if (!bExtended && params.pMsch && params.pMsch[1])
        {
            FormatEffectLine(pszLine, L"%s %s %s %s %d", UiText(L"PARAM_MAX"), UiText(L"UIIT_STT_EU_TRANS"),
                             UiText(L"UIIT_STT_EU_POSSIBLE"), UiText(L"PARAM_LV"), params.pMsch[1]);
            AppendLine(pText, pszLine);
        }
        // 'pmhp' / 'pmmp' / 'pmdp': the maximum HP / MP (flat, ratio) and PD / MD (ratio) decrease.
        if (const DWORD* pPmhp = params.pPmhp)
        {
            if (pPmhp[1])
            {
                FormatEffectLine(pszLine, L"%s%s %d %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_HP"), pPmhp[1],
                                 UiText(L"PARAM_DECREASE"));
                AppendLine(pText, pszLine);
            }
            if (pPmhp[2])
            {
                FormatEffectLine(pszLine, L"%s%s %d%% %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_HP"), pPmhp[2],
                                 UiText(L"PARAM_DECREASE"));
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pPmmp = params.pPmmp)
        {
            if (pPmmp[1])
            {
                FormatEffectLine(pszLine, L"%s%s %d %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MP"), pPmmp[1],
                                 UiText(L"PARAM_DECREASE"));
                AppendLine(pText, pszLine);
            }
            if (pPmmp[2])
            {
                FormatEffectLine(pszLine, L"%s%s %d%% %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MP"), pPmmp[2],
                                 UiText(L"PARAM_DECREASE"));
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pPmdp = params.pPmdp)
        {
            if (pPmdp[1])
            {
                FormatEffectLine(pszLine, L"%s%s %d%% %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_PD"), pPmdp[1],
                                 UiText(L"PARAM_DECREASE"));
                AppendLine(pText, pszLine);
            }
            if (pPmdp[2])
            {
                FormatEffectLine(pszLine, L"%s%s %d%% %s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MD"), pPmdp[2],
                                 UiText(L"PARAM_DECREASE"));
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pPmdg = params.pPmdg)
        {
            if (pPmdg[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"UIIT_STT_PHY_DAMAGE", pPmdg[1], L"PARAM_DECREASE");
            if (pPmdg[2])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"UIIT_STT_MAG_DAMAGE", pPmdg[2], L"PARAM_DECREASE");
        }
    }

    // 'chcr' / 'cmcr': the HP / MP lost when the buff ends ("<HP> <end of buff> " + the ratio text).
    void AppendEndBuffLine(LWString* pText, wchar_t* pszLine, const wchar_t* pszStatKey, DWORD dwRatio)
    {
        FormatEffectLine(pszLine, L"%s %s ", UiText(L"UIIT_STT_EU_END_BUFF"), UiText(pszStatKey));
        pText->append(pszLine);
        FormatEffectLine(pszLine, UiText(L"PARAM_TO_DECREASE_RATIO"), dwRatio);
        AppendLine(pText, pszLine);
    }

    // The recovery, resurrection, cure-all, alchemy, luck and sympathy codes ('dgmp' .. 'saps').
    void AppendRecoveryEffectLines(const SSkillParamPointers& params, LWString* pText, wchar_t* pszLine)
    {
        if (params.pDgmp && params.pDgmp[0])
        {
            FormatEffectLine(pszLine, L"%s %d%% %s %s", UiText(L"UIIT_STT_DAMAGE"), params.pDgmp[0],
                             UiText(L"PARAM_MP"), UiText(L"PARAM_ABSORB"));
            AppendLine(pText, pszLine);
        }
        if (params.pChcr && params.pChcr[0])
            AppendEndBuffLine(pText, pszLine, L"PARAM_HP", params.pChcr[0]);
        if (params.pCmcr && params.pCmcr[0])
            AppendEndBuffLine(pText, pszLine, L"PARAM_MP", params.pCmcr[0]);
        // 'heal': HP (flat, ratio), MP (flat, ratio).
        if (const DWORD* pHeal = params.pHeal)
        {
            if (pHeal[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_HP", pHeal[0], L"PARAM_RECOVERY");
            if (pHeal[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_HP", pHeal[1], L"PARAM_RECOVERY");
            if (pHeal[2])
                AppendStatLine(pText, pszLine, L"%s %d %s", L"PARAM_MP", pHeal[2], L"PARAM_RECOVERY");
            if (pHeal[3])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_MP", pHeal[3], L"PARAM_RECOVERY");
        }
        // 'resu': the level the target may have, the lost experience restored.
        if (const DWORD* pResu = params.pResu)
        {
            if (pResu[1])
                FormatEffectLine(pszLine, L"%s(%s %d, %s %d%% %s)", UiText(L"PARAM_RESU"),
                                 UiText(L"UIIT_STT_LEVEL_LV"), pResu[0], UiText(L"PARAM_LOSE_EXP"), pResu[1],
                                 UiText(L"PARAM_RESTORE"));
            else if (pResu[0])
                FormatEffectLine(pszLine, L"%s(%s %d)", UiText(L"PARAM_RESU"), UiText(L"UIIT_STT_LEVEL_LV"),
                                 pResu[0]);
            else
                FormatEffectLine(pszLine, L"%s", UiText(L"PARAM_RESU"));
            AppendLine(pText, pszLine);
        }
        if (params.pCura && params.pCura[0])
        {
            FormatEffectLine(pszLine, L"%s %d", UiText(L"UIIT_STT_CURE_ALL"), params.pCura[0]);
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pAlcu = params.pAlcu)
            AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_ALCU", pAlcu[0], L"PARAM_INCREASE");
        if (const DWORD* pLuck = params.pLuck)
            AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_LUCK", pLuck[0], L"PARAM_INCREASE");
        // 'saps': the sympathy of the physical (bit 4) / magical (bit 8) skills.
        if (const DWORD* pSaps = params.pSaps)
        {
            if (pSaps[0] & 4)
            {
                FormatEffectLine(pszLine, L"%s %d%%", UiText(L"PARAM_PSKILL_SYMPATHY"), pSaps[1]);
                AppendLine(pText, pszLine);
            }
            if (pSaps[0] & 8)
            {
                FormatEffectLine(pszLine, L"%s %d%%", UiText(L"PARAM_MSKILL_SYMPATHY"), pSaps[1]);
                AppendLine(pText, pszLine);
            }
        }
    }

    // One 'setv' row: a four-character effect code of a set item ([0]) and its values ([1], [2]).
    void AppendSetEffectLine(LWString* pText, wchar_t* pszLine, const DWORD* pSetv)
    {
        const DWORD dwValue = pSetv[1];
        switch (pSetv[0])
        {
        case 'E1SA':
        case 'E2SA':
        case 'E2AA':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_PA"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'E2AH':
            FormatEffectLine(pszLine, L"%s %d %s ", UiText(L"PARAM_HR"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'WIMD':
            FormatEffectLine(pszLine, L"%s %d%% %s ", UiText(L"PARAM_PSKILL_CONSUME_MP"), dwValue,
                             UiText(L"PARAM_DECREASE"));
            break;
        case 'WIRU':
        case 'CBRA':
            FormatEffectLine(pszLine, L"%s %.1fm %s ", UiText(L"PARAM_RU"), (double)dwValue / 10.0,
                             UiText(L"PARAM_INCREASE"));
            break;
        case 'DSER':
        case 'MUER':
            FormatEffectLine(pszLine, L"%s %.1fm %s ", UiText(L"PARAM_EFF_RANGE"), (double)dwValue / 10.0,
                             UiText(L"PARAM_INCREASE"));
            break;
        case 'EAAT':
        case 'COAT':
        case 'FIAT':
        case 'LIAT':
            FormatEffectLine(pszLine, L"%s %d%% %s ", UiText(L"PARAM_MA"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'RPDU':
            FormatEffectLine(pszLine, L"%s %d %s ", UiText(L"PARAM_POISON_DAMAGE"), dwValue,
                             UiText(L"PARAM_INCREASE"));
            break;
        case 'RPTU':
            FormatEffectLine(pszLine, L"%s %s %d %s ", UiText(L"PARAM_PS"), UiText(L"PARAM_POWER"), dwValue,
                             UiText(L"PARAM_INCREASE"));
            break;
        case 'RPBU':
        case 'STDU':
            FormatEffectLine(pszLine, L"%s %.1f%s %s ", UiText(L"PARAM_DURA"), (double)dwValue / 1000.0,
                             UiText(L"PARAM_SECOND"), UiText(L"PARAM_INCREASE"));
            break;
        case 'STSP':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_HSTE"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'CBAT':
        case 'DGAT':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_PA"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'DTDR':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_DURA"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'DTAT':
        case 'BLAT':
        case 'TRAT':
        case 'MUAT':
        case 'HLAT':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_MA"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'DGAA':
            FormatEffectLine(pszLine, L"%s %d %s", UiText(L"PARAM_PA"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'DGHR':
            FormatEffectLine(pszLine, L"%s %d %s", UiText(L"PARAM_HR"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'BSHP':
            FormatEffectLine(pszLine, L"%s %d %s", UiText(L"PARAM_LIFE_STEAL"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'SAAA':
            FormatEffectLine(pszLine, L"%s %d %s", UiText(L"UIIT_STT_EU_CRUALSPELL_ATTACK"), dwValue,
                             UiText(L"PARAM_INCREASE"));
            break;
        case 'TRAA':
            FormatEffectLine(pszLine, L"%s %d %s", UiText(L"UIIT_STT_EU_TRAP_DEMAGE"), dwValue,
                             UiText(L"PARAM_INCREASE"));
            break;
        case 'MUCR':
        case 'DSCR':
            FormatEffectLine(pszLine, L"%s %d %s", UiText(L"PARAM_RESIST"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'DSMD':
            FormatEffectLine(pszLine, L"%s %d %s (%s %d %s)", UiText(L"PARAM_PSKILL_CONSUME_MP"), pSetv[2],
                             UiText(L"PARAM_DECREASE"), UiText(L"PARAM_MAX"), dwValue, UiText(L"PARAM_DECREASE"));
            break;
        case 'HLRU':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_HEAL_HP"), dwValue, UiText(L"PARAM_INCREASE"));
            break;
        case 'BDMD':
        case 'HLMD':
            FormatEffectLine(pszLine, L"%s %d%% %s", UiText(L"PARAM_PSKILL_CONSUME_MP"), dwValue,
                             UiText(L"PARAM_DECREASE"));
            break;
        case 'HLFS':
        case 'HLMI':
        case 'HLBP':
        case 'HLSM':
        {
            // The blessing bonuses: STR, INT, PD, MD.
            const wchar_t* pszStatKey = pSetv[0] == 'HLFS' ? L"PARAM_STR"
                                      : pSetv[0] == 'HLMI' ? L"PARAM_INT"
                                      : pSetv[0] == 'HLBP' ? L"PARAM_PD" : L"PARAM_MD";
            FormatEffectLine(pszLine, L"%s %s %d %s", UiText(L"UIIT_STT_EU_WHEN_A_BLESSING"), UiText(pszStatKey),
                             dwValue, UiText(L"PARAM_INCREASE"));
            break;
        }
        default:
            return;     // other codes show nothing
        }
        AppendLine(pText, pszLine);
    }

    // The set effects ('setv', first five rows) and the damage, aggro, STR / INT, life-steal,
    // transfer, skill-point, hwan, return, MP-absorb and gold-drop codes ('pdmg' .. 'gdr').
    void AppendItemEffectLines(const SSkillParamPointers& params, LWString* pText, wchar_t* pszLine)
    {
        for (int i = 0; i < 5; ++i)
        {
            if (params.apSetv[i])
                AppendSetEffectLine(pText, pszLine, params.apSetv[i]);
        }
        if (const DWORD* pPdmg = params.pPdmg)
        {
            FormatEffectLine(pszLine, L"%s %s %d", UiText(L"UIIT_STT_EU_ABSOLUTE"), UiText(L"UIIT_STT_DAMAGE"),
                             pPdmg[0]);
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pDmgt = params.pDmgt)
        {
            for (int i = 0; i < 2; ++i)
            {
                if (pDmgt[i])
                {
                    FormatEffectLine(pszLine, L"%s %d%%", UiText(L"UIIT_STT_EU_ABSORB_RATIO"), pDmgt[i]);
                    AppendLine(pText, pszLine);
                }
            }
        }
        if (const DWORD* pTnt2 = params.pTnt2)
        {
            if (pTnt2[0])
            {
                FormatEffectLine(pszLine, L"%s %d", UiText(L"UIIT_STT_EU_TAUNT"), pTnt2[0]);
                AppendLine(pText, pszLine);
            }
            if (pTnt2[1])
                AppendStatLine(pText, pszLine, L"%s %d%% %s", L"PARAM_AGGRO", pTnt2[1], L"PARAM_INCREASE");
        }
        if (const DWORD* pDtnt = params.pDtnt)
            AppendFlatAndRatioLines(pText, pszLine, pDtnt, L"PARAM_AGGRO", L"PARAM_AGGRO", L"PARAM_DECREASE");
        // 'stri' / 'inti': STR / INT, then the passive-skill limit (its text is the format).
        const struct
        {
            const DWORD* pValues;
            const wchar_t* pszKey;
        } aStatBonus[2] = { { params.pStri, L"PARAM_STR" }, { params.pInti, L"PARAM_INT" } };
        for (int i = 0; i < 2; ++i)
        {
            const DWORD* pValues = aStatBonus[i].pValues;
            if (!pValues)
                continue;
            if (pValues[0])
                AppendStatLine(pText, pszLine, L"%s %d %s", aStatBonus[i].pszKey, pValues[0], L"PARAM_INCREASE");
            if (pValues[1])
            {
                FormatEffectLine(pszLine, UiText(L"UIIT_STT_EU_PSKILL_LIMIT_APPLY"), pValues[1]);
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pLfst = params.pLfst)
        {
            FormatEffectLine(pszLine, L"%s %s %d", UiText(L"PARAM_HP"), UiText(L"PARAM_ABSORB"), pLfst[0]);
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pTran = params.pTran)
        {
            if (pTran[0])
            {
                FormatEffectLine(pszLine, L"%s %s %d", UiText(L"PARAM_HP"), UiText(L"PARAM_TRANS"), pTran[0]);
                AppendLine(pText, pszLine);
            }
            if (pTran[1])
            {
                FormatEffectLine(pszLine, L"%s %s %d", UiText(L"PARAM_MP"), UiText(L"PARAM_TRANS"), pTran[1]);
                AppendLine(pText, pszLine);
            }
        }
        // Codes whose text is the format of their first value.
        const struct
        {
            const DWORD* pValues;
            const wchar_t* pszKey;
        } aTextFormat[2] =
        {
            { params.pSpi,  L"PARAM_SKILL_POINT_AMOUNT" },
            { params.pHwit, L"PARAM_HWAN_TIME_INCREASE" },
        };
        for (int i = 0; i < 2; ++i)
        {
            if (aTextFormat[i].pValues)
            {
                FormatEffectLine(pszLine, UiText(aTextFormat[i].pszKey), aTextFormat[i].pValues[0]);
                AppendLine(pText, pszLine);
            }
        }
        // 'bldr': the physical / magical damage returned.
        if (const DWORD* pBldr = params.pBldr)
        {
            if (pBldr[1])
            {
                FormatEffectLine(pszLine, L"%s %s %d%%", UiText(L"UIIT_STT_PHY_DAMAGE"), UiText(L"PARAM_RETURN"),
                                 pBldr[1]);
                AppendLine(pText, pszLine);
            }
            if (pBldr[2])
            {
                FormatEffectLine(pszLine, L"%s %s %d%%", UiText(L"UIIT_STT_MAG_DAMAGE"), UiText(L"PARAM_RETURN"),
                                 pBldr[2]);
                AppendLine(pText, pszLine);
            }
        }
        if (const DWORD* pMsr = params.pMsr)
        {
            FormatEffectLine(pszLine, UiText(L"PARAM_MP_ABSORB_RATE"), pMsr[0]);
            AppendLine(pText, pszLine);
        }
        if (const DWORD* pGdr = params.pGdr)
        {
            FormatEffectLine(pszLine, UiText(L"PARAM_GOLD_DROP_RATE"), pGdr[0]);
            AppendLine(pText, pszLine);
        }
    }

    // The cure / resistance codes name the cured states by bit. All bits of a group show the group's
    // name, otherwise the members set are listed (the original shows the group for any of its bits,
    // so the members were never listed). The member lists are kept as the original has them.
    struct SStateBit
    {
        DWORD           dwMask;
        const wchar_t*  pszKey;
    };

    const SStateBit s_aImbueWeakBits[3]   = { { 0x04, L"PARAM_ES" }, { 0x08, L"PARAM_BU" }, { 0x10, L"PARAM_PS" } };
    const SStateBit s_aImbueRestrictBits[2] = { { 0x01, L"PARAM_FZ" }, { 0x02, L"PARAM_FB" } };
    const SStateBit s_aStateWeakBits[6] =
    {
        { 0x000800, L"PARAM_BLOOD" },     { 0x002000, L"PARAM_DN" },        { 0x020000, L"PARAM_CURSE_PD" },
        { 0x040000, L"PARAM_CURSE_MD" },  { 0x080000, L"PARAM_CURSE_STR" }, { 0x100000, L"PARAM_CURSE_INT" },
    };
    const SStateBit s_aStateRestrictBits[3] =
    {
        { 0x040, L"PARAM_SLEEP" }, { 0x080, L"PARAM_ROOT" }, { 0x100, L"PARAM_SLOW" },
    };
    // The first entry ('zb', bit 0x20) is outside the cursing group mask and does show.
    const SStateBit s_aStateCurseBits[9] =
    {
        { 0x0000020, L"PARAM_ZB" },        { 0x0000200, L"PARAM_FEAR" },      { 0x0000400, L"PARAM_MYOPIA" },
        { 0x0008000, L"PARAM_DISEASE" },   { 0x0010000, L"PARAM_CHAOS" },     { 0x0200000, L"PARAM_CURSE_HP" },
        { 0x0400000, L"PARAM_CURSIE_MP" }, { 0x0800000, L"PARAM_CUNTROL" },   { 0x1000000, L"PARAM_TIME_BOMB" },
    };
    const DWORD kImbueWeakGroup    = 0x1C;
    const DWORD kImbueRestrictGroup = 0x03;
    const DWORD kImbueCurse        = 0x20;
    const DWORD kStateStone        = 0x1000;
    const DWORD kStateStun         = 0x4000;
    const DWORD kStateWeakGroup    = 0x1E2800;
    const DWORD kStateRestrictGroup = 0x1C0;
    const DWORD kStateCurseGroup   = 0x1E18600;

    // The line styles of the cure / resistance codes.
    enum ECureLineStyle
    {
        CURE_LINE_POWER,        // "<state><action> (<power> <pValues[1]>)"  ('curt', 'reat', 'bgra')
        CURE_LINE_GRADE,        // "<state><action> (<pValues[2]> <grade>)"  ('curl')
        CURE_LINE_PROBABILITY,  // "<state><probability> <pValues[1]>% <action> (<pValues[2]> <grade>)" ('real')
    };

    void AppendCureLine(LWString* pText, wchar_t* pszLine, ECureLineStyle eStyle, const wchar_t* pszStateKey,
                        const wchar_t* pszActionKey, const DWORD* pValues)
    {
        switch (eStyle)
        {
        case CURE_LINE_POWER:
            FormatEffectLine(pszLine, L"%s%s (%s %d)", UiText(pszStateKey), UiText(pszActionKey),
                             UiText(L"PARAM_POWER"), pValues[1]);
            break;
        case CURE_LINE_GRADE:
            FormatEffectLine(pszLine, L"%s%s (%d %s)", UiText(pszStateKey), UiText(pszActionKey), pValues[2],
                             UiText(L"UIIT_STT_GRADE"));
            break;
        case CURE_LINE_PROBABILITY:
            FormatEffectLine(pszLine, L"%s%s %d%% %s (%d %s)", UiText(pszStateKey),
                             UiText(L"UIIT_STT_PROBABILITY"), pValues[1], UiText(pszActionKey), pValues[2],
                             UiText(L"UIIT_STT_GRADE"));
            break;
        }
        AppendLine(pText, pszLine);
    }

    // A group of state bits: the group line when every group bit is set, else the member lines.
    void AppendCureGroup(LWString* pText, wchar_t* pszLine, ECureLineStyle eStyle, const DWORD* pValues,
                         DWORD dwGroupMask, const wchar_t* pszGroupKey, const SStateBit* pMembers, int nMembers,
                         const wchar_t* pszActionKey)
    {
        if ((pValues[0] & dwGroupMask) == dwGroupMask)
        {
            AppendCureLine(pText, pszLine, eStyle, pszGroupKey, pszActionKey, pValues);
            return;
        }
        for (int i = 0; i < nMembers; ++i)
        {
            if (pValues[0] & pMembers[i].dwMask)
                AppendCureLine(pText, pszLine, eStyle, pMembers[i].pszKey, pszActionKey, pValues);
        }
    }

    // 'curt' / 'reat' / 'bgra': the imbue states (weakness group, restriction group, cursing).
    void AppendImbueCureLines(LWString* pText, wchar_t* pszLine, const DWORD* pValues, const wchar_t* pszActionKey)
    {
        AppendCureGroup(pText, pszLine, CURE_LINE_POWER, pValues, kImbueWeakGroup, L"PARAM_WEAKLY",
                        s_aImbueWeakBits, 3, pszActionKey);
        AppendCureGroup(pText, pszLine, CURE_LINE_POWER, pValues, kImbueRestrictGroup, L"PARAM_RESTRICTION",
                        s_aImbueRestrictBits, 2, pszActionKey);
        if (pValues[0] & kImbueCurse)
            AppendCureLine(pText, pszLine, CURE_LINE_POWER, L"PARAM_CURSING", pszActionKey, pValues);
    }

    // 'curl' / 'real': the abnormal states (stone, stun, then the weakness, restriction and cursing
    // groups). 'curl' shows the 'zb' member with its power.
    void AppendStateCureLines(LWString* pText, wchar_t* pszLine, ECureLineStyle eStyle, const DWORD* pValues,
                              const wchar_t* pszActionKey)
    {
        if (pValues[0] & kStateStone)
            AppendCureLine(pText, pszLine, eStyle, L"PARAM_STONE", pszActionKey, pValues);
        if (pValues[0] & kStateStun)
            AppendCureLine(pText, pszLine, eStyle, L"PARAM_STUN", pszActionKey, pValues);
        AppendCureGroup(pText, pszLine, eStyle, pValues, kStateWeakGroup, L"PARAM_WEAKLY", s_aStateWeakBits, 6,
                        pszActionKey);
        AppendCureGroup(pText, pszLine, eStyle, pValues, kStateRestrictGroup, L"PARAM_RESTRICTION",
                        s_aStateRestrictBits, 3, pszActionKey);
        if (pValues[0] & kStateCurseGroup)
        {
            AppendCureLine(pText, pszLine, eStyle, L"PARAM_CURSING", pszActionKey, pValues);
            return;
        }
        for (int i = 0; i < 9; ++i)
        {
            if (!(pValues[0] & s_aStateCurseBits[i].dwMask))
                continue;
            if (i == 0 && eStyle == CURE_LINE_GRADE)
            {
                // 'curl' 'zb': "<zb><cure> (<power> <pValues[2]>)"
                FormatEffectLine(pszLine, L"%s%s (%s %d)", UiText(L"PARAM_ZB"), UiText(pszActionKey),
                                 UiText(L"PARAM_POWER"), pValues[2]);
                AppendLine(pText, pszLine);
            }
            else
                AppendCureLine(pText, pszLine, eStyle, s_aStateCurseBits[i].pszKey, pszActionKey, pValues);
        }
    }

    // A stealth / detection code: bit 1 stealth, bit 2 invisibility, at grade pValues[1].
    void AppendStealthLines(LWString* pText, wchar_t* pszLine, const DWORD* pValues, const wchar_t* pszDetectKey)
    {
        const wchar_t* apszKey[2] = { L"PARAM_STEALTH", L"PARAM_INVISIBLE" };
        for (int i = 0; i < 2; ++i)
        {
            if (!(pValues[0] & (1u << i)))
                continue;
            if (pszDetectKey)
                FormatEffectLine(pszLine, L"%s %s %d %s", UiText(apszKey[i]), UiText(pszDetectKey), pValues[1],
                                 UiText(L"UIIT_STT_GRADE"));
            else
                FormatEffectLine(pszLine, L"%s %d %s", UiText(apszKey[i]), pValues[1], UiText(L"UIIT_STT_GRADE"));
            AppendLine(pText, pszLine);
        }
    }

    // The cure, resistance, damage-return, stealth, critical, cursing-stone and experience codes
    // ('curt' .. 'expu').
    void AppendCureEffectLines(const SSkillParamPointers& params, LWString* pText, wchar_t* pszLine)
    {
        if (params.pCurt)
            AppendImbueCureLines(pText, pszLine, params.pCurt, L"PARAM_CURE");
        if (params.pCurl)
            AppendStateCureLines(pText, pszLine, CURE_LINE_GRADE, params.pCurl, L"PARAM_CURE");
        if (params.pReat)
            AppendImbueCureLines(pText, pszLine, params.pReat, L"PARAM_DECREASE");
        if (params.pBgra)
            AppendImbueCureLines(pText, pszLine, params.pBgra, L"PARAM_DECREASE");
        if (params.pReal)
            AppendStateCureLines(pText, pszLine, CURE_LINE_PROBABILITY, params.pReal, L"PARAM_DECREASE");

        // 'dmgr': probability, physical / magical ratio, radius of the returned damage.
        if (const DWORD* pDmgr = params.pDmgr)
        {
            if (pDmgr[0])
            {
                FormatEffectLine(pszLine, L"%s %s %s %d%%", UiText(L"UIIT_STT_DAMAGE"), UiText(L"PARAM_RETURN"),
                                 UiText(L"UIIT_STT_PROBABILITY"), pDmgr[0]);
                AppendLine(pText, pszLine);
            }
            if (pDmgr[1])
            {
                FormatEffectLine(pszLine, L"%s %s %s %d%%", UiText(L"UIIT_STT_PHY_DAMAGE"), UiText(L"PARAM_RETURN"),
                                 UiText(L"UIIT_STT_EU_RATIO"), pDmgr[1]);
                AppendLine(pText, pszLine);
            }
            if (pDmgr[2])
            {
                FormatEffectLine(pszLine, L"%s %s %s %d%%", UiText(L"UIIT_STT_MAG_DAMAGE"), UiText(L"PARAM_RETURN"),
                                 UiText(L"UIIT_STT_EU_RATIO"), pDmgr[2]);
                AppendLine(pText, pszLine);
            }
            if (pDmgr[3])
            {
                FormatEffectLine(pszLine, L"%s %s %s %.1fm", UiText(L"UIIT_STT_DAMAGE"), UiText(L"PARAM_RETURN"),
                                 UiText(L"UIIT_STT_RADIUS"), (double)pDmgr[3] / 10.0);
                AppendLine(pText, pszLine);
            }
        }
        if (params.pAbnb && params.pAbnb[0])
            AppendStatLine(pText, pszLine, L"%s %d%s", L"UIIT_STT_EU_ABNORMAL_VALID_RANGE", params.pAbnb[0] / 10,
                           L"UIIT_STT_DISTANCE_UNIT");
        if (params.pDtt)
            AppendStealthLines(pText, pszLine, params.pDtt, L"PARAM_DETECT");
        if (params.pDttp)
            AppendStealthLines(pText, pszLine, params.pDttp, L"PARAM_DETECT");
        if (params.pHide)
            AppendStealthLines(pText, pszLine, params.pHide, NULL);
        if (params.pDcri && params.pDcri[0])
        {
            FormatEffectLine(pszLine, L"%s %s %d %s", UiText(L"PARAM_CRITICAL"), UiText(L"PARAM_ER"), params.pDcri[0],
                             UiText(L"PARAM_INCREASE"));
            AppendLine(pText, pszLine);
        }
        // 'stns': the cursing stone (duration; period and count). The texts are the formats.
        if (const DWORD* pStns = params.pStns)
        {
            if (pStns[0])
            {
                FormatEffectLine(pszLine, UiText(L"UIIT_TOOLTIP_CURSING_STONE_01"), pStns[0] / 1000);
                AppendLine(pText, pszLine);
            }
            if (pStns[2] && pStns[1])
            {
                FormatEffectLine(pszLine, UiText(L"UIIT_TOOLTIP_CURSING_STONE_02"), pStns[2] / 1000, pStns[1]);
                AppendLine(pText, pszLine);
            }
        }
        if (params.pExpu && params.pExpu[0])
        {
            FormatEffectLine(pszLine, L"%s %d %%", UiText(L"PARAM_EXPU"), params.pExpu[0]);
            AppendLine(pText, pszLine);
        }
    }
}

// 0x960B50: the effect lines of this skill (one level). bExtended (the chain view of
// BuildSkillTooltip) hides the 'msch' line.
void CSkillData::AppendEffectDescription(LWString* pText, BYTE bExtended)
{
    wchar_t szLine[kEffectLineSize];
    szLine[0] = L'\0';      // the original's buffer is uninitialised

    AppendCombatEffectLines(m_params, pText, szLine);
    AppendAreaLines(m_params, m_record, pText, szLine);
    AppendSupportEffectLines(m_params, pText, szLine);
    AppendStateEffectLines(m_params, pText, szLine);
    AppendLinkEffectLines(m_params, bExtended, pText, szLine);
    AppendRecoveryEffectLines(m_params, pText, szLine);
    AppendItemEffectLines(m_params, pText, szLine);
    AppendCureEffectLines(m_params, pText, szLine);
}

// 0x96B150
void CSkillData::AppendAccumulatedEffectDescription(LWString* pText, const SSkillParamPointers* pAccumulated)
{
    wchar_t szLine[256];

    for (int nSlot = 0; nSlot < 5; ++nSlot)
    {
        if (!m_abyEffectFlag[nSlot])
            continue;
        const SEffectLine& line   = s_aImbueLines[nSlot];
        const DWORD*       pValue = pAccumulated->*line.pParam;
        if (nSlot == kFireImbueSlot)
            swprintf_s(szLine, 256, L"%s%s %d%% (%d%s %s%d, %s %d)", UiText(line.pszKey),
                       UiText(L"UIIT_STT_PROBABILITY"), m_anEffectValue[nSlot], m_abyEffectFlag[nSlot],
                       UiText(L"UIIT_STT_COUNT"), UiText(L"PARAM_POWER"), pValue[0],
                       UiText(L"UIIT_STT_LEVEL_LV"), pValue[2]);
        else
            swprintf_s(szLine, 256, L"%s%s %d%% (%d%s %s%d)", UiText(line.pszKey),
                       UiText(L"UIIT_STT_PROBABILITY"), m_anEffectValue[nSlot], m_abyEffectFlag[nSlot],
                       UiText(L"UIIT_STT_COUNT"), UiText(L"PARAM_POWER"), pValue[0]);
        AppendLine(pText, szLine);
    }

    for (int i = 0; i < 16; ++i)
    {
        const int nSlot = kFirstStateSlot + i;
        if (!m_abyEffectFlag[nSlot])
            continue;
        const DWORD* pValue = pAccumulated->*s_aStateLines[i].pParam;
        swprintf_s(szLine, 256, L"%s %d%s (%s%d%% %d%s, %.1f%s)", UiText(s_aStateLines[i].pszKey),
                   pValue[2], UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"),
                   m_anEffectValue[nSlot], m_abyEffectFlag[nSlot], UiText(L"UIIT_STT_COUNT"),
                   (double)pValue[0] / 1000.0, UiText(L"PARAM_SECOND"));
        AppendLine(pText, szLine);
    }

    if (m_abyEffectFlag[kTimeBombSlot])
    {
        swprintf_s(szLine, 256, L"%s %d%s (%s%d%% %d%s)", UiText(L"PARAM_TIME_BOMB"),
                   pAccumulated->pTb[2], UiText(L"UIIT_STT_GRADE"), UiText(L"UIIT_STT_PROBABILITY"),
                   m_anEffectValue[kTimeBombSlot], m_abyEffectFlag[kTimeBombSlot],
                   UiText(L"UIIT_STT_COUNT"));
        AppendLine(pText, szLine);
    }
    if (m_abyEffectFlag[kKnockbackSlot])
    {
        swprintf_s(szLine, 256, L"%s %d%% (%d%s)", UiText(L"PARAM_KB"), m_anEffectValue[kKnockbackSlot],
                   m_abyEffectFlag[kKnockbackSlot], UiText(L"UIIT_STT_COUNT"));
        AppendLine(pText, szLine);
    }
    if (m_abyEffectFlag[kKnockdownSlot])
    {
        swprintf_s(szLine, 256, L"%s %d%%(%d%s, %s %d)", UiText(L"PARAM_KO"), m_anEffectValue[kKnockdownSlot],
                   m_abyEffectFlag[kKnockdownSlot], UiText(L"UIIT_STT_COUNT"),
                   UiText(L"UIIT_STT_LEVEL_LV"), m_nKnockdownLevel);
        AppendLine(pText, szLine);
    }
}

// 0x96D0E0
void CSkillData::BuildMasterySummaryRows(SSkillTooltipInfo* pInfo)
{
    wchar_t szRow[256];

    CMasteryData* pMastery = g_GlobalDataManager.FindMasteryData(m_record.adwReqCommonMastery[0]);
    if (pMastery)
    {
        pInfo->listRows.clear();
        swprintf_s(szRow, 256, L"%s : %s Lv %d", UiText(L"PARAM_MASTERY_LEVEL"),
                   g_TextStringManager.GetText(pMastery->GetData()->strNameCode)->c_str(),
                   m_record.abyReqCommonMasteryLevel[0]);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_MASTERY, m_record.abyReqCommonMasteryLevel[0], szRow);
    }
    if (m_record.nReqCommonStr)
    {
        swprintf_s(szRow, 256, L"%s : %d", UiText(L"PARAM_STR"), m_record.nReqCommonStr);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_STR, m_record.nReqCommonStr, szRow);
    }
    if (m_record.nReqCommonInt)
    {
        swprintf_s(szRow, 256, L"%s : %d", UiText(L"PARAM_INT"), m_record.nReqCommonInt);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_INT, m_record.nReqCommonInt, szRow);
    }

    // The previous skills of another skill line, numbered by their place in the whole list.
    bool bOtherLine = false;
    for (LevelList::iterator it = m_listPreviousLevels.begin(); it != m_listPreviousLevels.end(); ++it)
    {
        if ((*it)->GetRecord()->dwGroupID != m_record.dwGroupID)
        {
            bOtherLine = true;
            break;
        }
    }
    if (bOtherLine)
    {
        int nIndex = 1;
        for (LevelList::iterator it = m_listPreviousLevels.begin(); it != m_listPreviousLevels.end();
             ++it, ++nIndex)
        {
            const SSkillRecord* pPrevious = (*it)->GetRecord();
            if (pPrevious->dwGroupID == m_record.dwGroupID)
                continue;
            swprintf_s(szRow, 256, L"%s%d : %s %s %d", UiText(L"PARAM_REQ_PREV_SKILL"), nIndex,
                       g_TextStringManager.GetText(pPrevious->strUISkillName)->c_str(),
                       UiText(L"UIIT_STT_LEVEL_LV"), pPrevious->byBasicLevel);
            AddTooltipRow(pInfo, SSkillTooltipRow::KIND_PREVIOUS, pPrevious->dwID, szRow);
        }
    }

    if (m_record.dwReqLearnSP)
    {
        swprintf_s(szRow, 256, L"%s : %d", UiText(L"PARAM_REQ_SP"), m_record.dwReqLearnSP);
        AddTooltipRow(pInfo, SSkillTooltipRow::KIND_SP, m_record.dwReqLearnSP, szRow);
    }
}

// 0x96D7E0
void CSkillData::AppendSkillRequirementText(SSkillTooltipInfo* pInfo)
{
    wchar_t   szLine[256];
    LWString* pRequirements = &pInfo->strRequirements;

    pRequirements->assign(L"");
    if (m_record.nConsumeHP > 0)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_HP"), m_record.nConsumeHP);
        AppendLine(pRequirements, szLine);
    }
    if (m_record.nConsumeMP > 0)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_MP"), m_record.nConsumeMP);
        AppendLine(pRequirements, szLine);
    }
    if (m_record.wConsumeHPRatio)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_HP_RATIO"), m_record.wConsumeHPRatio);
        AppendLine(pRequirements, szLine);
    }
    if (m_record.wConsumeMPRatio)
    {
        swprintf_s(szLine, 256, UiText(L"PARAM_REQ_MP_RATIO"), m_record.wConsumeMPRatio);
        AppendLine(pRequirements, szLine);
    }

    // The original looks the mastery up here and drops the result.
    g_GlobalDataManager.FindMasteryData(m_record.adwReqCommonMastery[0]);

    // The two weapon types the skill can be cast with (255: none).
    wchar_t aszWeapon[2][128];
    for (int i = 0; i < 2; ++i)
    {
        const wchar_t* pszKey = WeaponTypeKey(m_record.adwReqCastWeapon[i]);
        swprintf_s(aszWeapon[i], 128, L"%s", pszKey ? UiText(pszKey) : L"");
    }
    if (m_record.adwReqCastWeapon[0] != 255)
    {
        if (m_record.adwReqCastWeapon[1] == 255)
            swprintf_s(szLine, 256, L"%s: %s\n", UiText(L"PARAM_REQ_WEAPON_TYPE"), aszWeapon[0]);
        else
            swprintf_s(szLine, 256, L"%s: %s, %s\n", UiText(L"PARAM_REQ_WEAPON_TYPE"), aszWeapon[0],
                       aszWeapon[1]);
        pRequirements->append(szLine);
    }

    // The required items ('reqi'); with 'reqn' all of them are needed.
    LWString strHeader;
    LWString strItems;
    if (m_params.pReqn)
    {
        swprintf_s(szLine, 256, L"%s: ", UiText(L"UIIT_STT_EU_ESSENTIAL_ITEM"));
        pInfo->bEssentialItem = 1;
    }
    else
    {
        swprintf_s(szLine, 256, L"%s: ", UiText(L"UIIT_STT_EU_REQUIRE_ITEM"));
    }
    strHeader.assign(szLine);

    enum { ITEM_NONE, ITEM_WEAPON, ITEM_ARMOR, ITEM_SHIELD, ITEM_ACCESSORY };
    int nItemKind = ITEM_NONE;      // kept from the previous row for an unknown TypeID3
    for (int i = 0; i < 5; ++i)
    {
        const DWORD* pItem = m_params.apReqi[i];   // [0] TypeID3, [1] TypeID4 (0: any)
        if (!pItem)
            continue;
        pInfo->vecRequiredItems.push_back((WORD)(((pItem[0] & 0xFF) << 8) | (pItem[1] & 0xFFFF)));
        if (!strItems.empty())
            strItems.append(L", ");

        const wchar_t* pszKindKey = NULL;
        switch (pItem[0])
        {
        case 1:  pszKindKey = L"UIO_NEWCHAR_STT_CLOTHES";         nItemKind = ITEM_ARMOR;     break;
        case 2:  pszKindKey = L"UIO_NEWCHAR_STT_LIGHT_ARMOR";     nItemKind = ITEM_ARMOR;     break;
        case 3:  pszKindKey = L"UIO_NEWCHAR_STT_HEAVY_ARMOR";     nItemKind = ITEM_ARMOR;     break;
        case 4:  pszKindKey = L"SN_TAB_SHIELD";                   nItemKind = ITEM_SHIELD;    break;
        case 5:  pszKindKey = L"UIIT_CTL_WNETWORK_CH_ACCESSORY";  nItemKind = ITEM_ACCESSORY; break;
        case 6:  pszKindKey = L"SN_TAB_WEAPON";                   nItemKind = ITEM_WEAPON;    break;
        case 9:  pszKindKey = L"UIO_NEWCHAR_STT_EU_ROBE";         nItemKind = ITEM_ARMOR;     break;
        case 10: pszKindKey = L"UIO_NEWCHAR_STT_EU_LIGHT_ARMOR";  nItemKind = ITEM_ARMOR;     break;
        case 11: pszKindKey = L"UIO_NEWCHAR_STT_EU_HEAVY_ARMOR";  nItemKind = ITEM_ARMOR;     break;
        case 12: pszKindKey = L"UIIT_CTL_WNETWORK_EU_ACCESSORY";  nItemKind = ITEM_ACCESSORY; break;
        }
        // The kind name only when no TypeID4 narrows it (an armor row with a TypeID4 shows nothing).
        if (pszKindKey && !pItem[1])
            strItems.append(UiText(pszKindKey));
        if (!pItem[1])
            continue;

        if (nItemKind == ITEM_WEAPON)
        {
            const wchar_t* pszWeaponKey = WeaponTypeKey(pItem[1]);
            if (pszWeaponKey)
                strItems.append(UiText(pszWeaponKey));
        }
        else if (nItemKind == ITEM_SHIELD && (pItem[1] == 1 || pItem[1] == 2))
        {
            strItems.append(UiText(L"UIIT_STT_SHIELD"));
        }
    }
    if (!strItems.empty())
    {
        pInfo->strItemRequirements.append(strHeader + strItems);
        pInfo->strItemRequirements.append(L"\n");
    }
}

// 0x96E480
void CSkillData::BuildSkillTooltip(BYTE nParts, SSkillTooltipInfo* pInfo, BYTE bExtended)
{
    if (nParts & 1)
        AppendSkillRequirementText(pInfo);

    if (nParts & 2)
    {
        LWString* pEffect = &pInfo->strEffect;
        pEffect->assign(L"");

        if (!m_record.dwBasicChainCode)
        {
            AppendEffectDescription(pEffect, bExtended);
            // 'rmut': the effect lines of a related skill follow.
            if (m_params.pRmut && *m_params.pRmut)
            {
                CSkillData* pRelated = g_GlobalDataManager.FindSkillDataOnDemand(*m_params.pRmut);
                if (pRelated)
                    pRelated->AppendEffectDescription(pEffect, bExtended);
            }
        }
        else
        {
            // A chain skill: average the attack over the levels, count the hits, sum the effects.
            wchar_t      szLine[128];
            DWORD        dwRatioSum   = 0;
            DWORD        dwMinSum     = 0;
            DWORD        dwMaxSum     = 0;
            DWORD        dwLevelCount = 0;
            int          nHitCount    = 0;
            bool         bHitMaximum  = false;
            const DWORD* pAttack      = NULL;     // [0] flags, [1] ratio %, [2] min, [3] max
            CSkillData*  pLast        = this;
            szLine[0] = L'\0';

            ClearEffects();
            for (CSkillData* pLevel = this; pLevel; )
            {
                pLast   = pLevel;
                pAttack = pLevel->m_params.pAtt;
                dwRatioSum += pAttack[1];
                dwMinSum   += pAttack[2];
                dwMaxSum   += pAttack[3];
                ++dwLevelCount;
                if (m_params.pMc)
                {
                    if (pLevel->m_params.pMc)
                    {
                        if (pLevel->m_params.pKb || pLevel->m_params.pKo)
                            bHitMaximum = true;
                        nHitCount += pLevel->m_params.pMc[1];
                    }
                }
                else
                {
                    ++nHitCount;
                }
                AccumulateEffects(&pLevel->m_params, &m_accumulatedParams);

                const DWORD dwNext = pLevel->GetRecord()->dwBasicChainCode;
                if (!dwNext)
                    break;
                pLevel = g_GlobalDataManager.FindSkillDataOnDemand(dwNext);
            }

            const wchar_t* pszAttackKey = NULL;
            if (pAttack[0] & 4)
                pszAttackKey = L"PARAM_PA";
            else if (pAttack[0] & 8)
                pszAttackKey = L"PARAM_MA";
            if (pszAttackKey)
            {
                swprintf_s(szLine, 128, L"%s %d~%d (%d%%)", UiText(pszAttackKey), dwMinSum / dwLevelCount,
                           dwMaxSum / dwLevelCount, dwRatioSum / dwLevelCount);
                AppendLine(pEffect, szLine);
            }

            AppendAccumulatedEffectDescription(pEffect, &m_accumulatedParams);

            if (nHitCount)
            {
                if (bHitMaximum)
                    swprintf_s(szLine, 128, L"%s %s %d%s", UiText(L"PARAM_MAX"), UiText(L"PARAM_MC_COUNT"),
                               nHitCount, UiText(L"UIIT_STT_COUNT"));
                else
                    swprintf_s(szLine, 128, L"%s %d%s", UiText(L"PARAM_MC_COUNT"), nHitCount,
                               UiText(L"UIIT_STT_COUNT"));
                AppendLine(pEffect, szLine);
            }

            // The area of the last level ('efr'); the Fire Trap A / B skills show none.
            const DWORD*    pArea   = pLast->m_params.apEfr[0];
            const LWString& strName = pLast->GetRecord()->strUISkillName;
            if (pArea && !(pArea[0] == 3 && (strName == L"SN_SKILL_EU_WIZARD_FIREA_TRAP_A" ||
                                             strName == L"SN_SKILL_EU_WIZARD_FIREA_TRAP_B")))
            {
                const wchar_t* pszAreaKey  = NULL;
                const wchar_t* pszSizeKey  = NULL;
                const wchar_t* pszCountKey = NULL;
                bool bAreaLine = true;
                switch (pArea[1])
                {
                case 1:
                    pszAreaKey  = L"UIIT_STT_NEAR_RANGE";
                    pszSizeKey  = L"UIIT_STT_RADIUS";
                    pszCountKey = L"UIIT_STT_SAME_TIME_ATTACK";
                    break;
                case 2:
                    pszAreaKey  = L"UIIT_STT_FRONT_RANGE";
                    pszSizeKey  = L"UIIT_STT_RADIUS";
                    pszCountKey = L"UIIT_STT_SAME_TIME_ATTACK";
                    break;
                case 6:
                    pszAreaKey  = L"UIIT_STT_TRANSITION_RANGE";
                    pszSizeKey  = L"UIIT_STT_DISTANCE";
                    pszCountKey = L"UIIT_STT_TRANSITION_COUNT";
                    break;
                case 3:
                case 4:
                    if (pArea[4])
                        swprintf_s(szLine, 128, L"%s (%s %d), %s %s -%d%%", UiText(L"UIIT_STT_PIERCING_RANGE"),
                                   UiText(L"UIIT_STT_PIERCING_NUM"), pArea[3], UiText(L"UIIT_STT_DAMAGE"),
                                   UiText(L"PARAM_DECREASE"), pArea[4]);
                    else
                        swprintf_s(szLine, 128, L"%s (%s %d)", UiText(L"UIIT_STT_PIERCING_RANGE"),
                                   UiText(L"UIIT_STT_PIERCING_NUM"), pArea[3]);
                    break;
                case 5:
                    swprintf_s(szLine, 128, L" ");
                    break;
                default:
                    // An unknown area kind adds no line (the original appends the line buffer as it is:
                    // the previous line, or uninitialised text).
                    bAreaLine = false;
                    break;
                }
                if (pszAreaKey)
                    swprintf_s(szLine, 128, L"%s %s %.1fm (%s %d)", UiText(pszAreaKey), UiText(pszSizeKey),
                               (double)pArea[2] / 10.0, UiText(pszCountKey), pArea[3]);
                if (bAreaLine)
                    AppendLine(pEffect, szLine);
            }

            const DWORD* pDamage = pLast->m_params.pDa;
            if (pDamage && pDamage[0] != 100)
            {
                swprintf_s(szLine, 128, L"%s %d%% %s", UiText(L"PARAM_DA"), pDamage[0] - 100,
                           UiText(L"PARAM_INCREASE"));
                pEffect->append(szLine);
                if (m_params.pReqc && *m_params.pReqc)
                    pEffect->append(UiText(L"PARAM_SKILL_ABILITY_NST"));
                pEffect->append(1, L'\n');
            }

            const DWORD* pCritical = pLast->m_params.pCr;
            if (pCritical)
            {
                if (pCritical[0])
                {
                    swprintf_s(szLine, 128, L"%s %d %s", UiText(L"PARAM_CRITICAL"), pCritical[0],
                               UiText(L"PARAM_INCREASE"));
                    AppendLine(pEffect, szLine);
                }
                if (pCritical[1])
                {
                    swprintf_s(szLine, 128, L"%s %d%% %s", UiText(L"PARAM_CRITICAL"), pCritical[1],
                               UiText(L"PARAM_INCREASE"));
                    AppendLine(pEffect, szLine);
                }
            }

            // The first level's 'tnt2' is read only when it exists (the original tests the last
            // level's but reads this one, which is NULL when only the later levels taunt).
            const DWORD* pTaunt = m_params.pTnt2;
            if (pLast->m_params.pTnt2 && pTaunt)
            {
                if (pTaunt[0])
                {
                    swprintf_s(szLine, 128, L"%s %d", UiText(L"UIIT_STT_EU_TAUNT"), pTaunt[0]);
                    AppendLine(pEffect, szLine);
                }
                if (pTaunt[1])
                {
                    swprintf_s(szLine, 128, L"%s %d%% %s", UiText(L"PARAM_AGGRO"), pTaunt[1],
                               UiText(L"PARAM_INCREASE"));
                    AppendLine(pEffect, szLine);
                }
            }
        }
    }

    if (nParts & 4)
        BuildMasterySummaryRows(pInfo);
}

// ================================================================================================
// BindSkillParameterPointers 0x9BBCA0
// ================================================================================================

namespace
{
    // The codes of the parameter list that are not in the tables below.
    const DWORD PARAM_CODE_EFR  = 'efr';    // the slot by the first value (1..3), 6 values
    const DWORD PARAM_CODE_SETV = 'setv';   // the first free of five slots, 3 values
    const DWORD PARAM_CODE_REQI = 'reqi';   // the first free of five slots, 2 values
    const DWORD PARAM_CODE_GETV = 'getv';   // the slot by the second tag (the first value), 1 value

    // The parameter list: Param2 .. Param50 of the record (Param1 is not a code).
    const int PARAM_FIRST = 1;
    const int PARAM_COUNT = 50;

    // nAdvance: the code and its values (the list position moves by it); PARAM_BIND_LAST: the rest
    // of the list belongs to the code (the scan stops).
    const int PARAM_BIND_LAST = 0;

    struct SParamBinding
    {
        DWORD                               dwCode;
        const DWORD* SSkillParamPointers::* pSlot;
        int                                 nAdvance;
    };

    const SParamBinding s_aParamBindings[] =
    {
        { 'abir', &SSkillParamPointers::pAbir,             3 },
        { 'abnb', &SSkillParamPointers::pAbnb,             2 },
        { 'agac', &SSkillParamPointers::pAgac,             3 },
        { 'alcu', &SSkillParamPointers::pAlcu,             2 },
        { 'ao',   &SSkillParamPointers::pAo,               1 },
        { 'apau', &SSkillParamPointers::pApau,             3 },
        { 'apru', &SSkillParamPointers::pApru,             3 },
        { 'ar',   &SSkillParamPointers::pAr,               3 },
        { 'atca', &SSkillParamPointers::pAtca,             3 },
        { 'att',  &SSkillParamPointers::pAtt,              6 },
        { 'bbuf', &SSkillParamPointers::pBbuf,             1 },
        { 'bcnt', &SSkillParamPointers::pBcnt,             2 },
        { 'bgra', &SSkillParamPointers::pBgra,             3 },
        { 'bl',   &SSkillParamPointers::pBl,               6 },
        { 'bldr', &SSkillParamPointers::pBldr,             5 },
        { 'br',   &SSkillParamPointers::pBr,               3 },
        { 'bu',   &SSkillParamPointers::pFireImbue,        4 },
        { 'ca',   &SSkillParamPointers::pCa,               4 },
        { 'cabf', &SSkillParamPointers::pCabf,             2 },
        { 'cbuf', &SSkillParamPointers::pCbuf,             1 },
        { 'chcr', &SSkillParamPointers::pChcr,             2 },
        { 'chpi', &SSkillParamPointers::pChpi,             2 },
        { 'chst', &SSkillParamPointers::pChst,             2 },
        { 'civi', &SSkillParamPointers::pCivi,             2 },
        { 'ck',   &SSkillParamPointers::pCk,               2 },
        { 'cmcr', &SSkillParamPointers::pCmcr,             2 },
        { 'cnsm', &SSkillParamPointers::pCnsm,             4 },
        { 'cr',   &SSkillParamPointers::pCr,               3 },
        { 'cshp', &SSkillParamPointers::pCshp,             7 },
        { 'csit', &SSkillParamPointers::pCsit,             5 },
        { 'csmd', &SSkillParamPointers::pCsmd,             5 },
        { 'csmp', &SSkillParamPointers::pCsmp,             7 },
        { 'cspd', &SSkillParamPointers::pCspd,             5 },
        { 'cssr', &SSkillParamPointers::pCssr,             5 },
        { 'csum', &SSkillParamPointers::pCsum,             2 },
        { 'cura', &SSkillParamPointers::pCura,             2 },
        { 'curl', &SSkillParamPointers::pCurl,             4 },
        { 'curt', &SSkillParamPointers::pCurt,             3 },
        { 'da',   &SSkillParamPointers::pDa,               2 },
        { 'dac',  &SSkillParamPointers::pDac,              2 },
        { 'dar',  &SSkillParamPointers::pDar,              3 },
        { 'dcmp', &SSkillParamPointers::pDcmp,             2 },
        { 'dcri', &SSkillParamPointers::pDcri,             2 },
        { 'defp', &SSkillParamPointers::pDefp,             4 },
        { 'defr', &SSkillParamPointers::pDefr,             3 },
        { 'dgmp', &SSkillParamPointers::pDgmp,             2 },
        { 'dmgr', &SSkillParamPointers::pDmgr,             5 },
        { 'dmgt', &SSkillParamPointers::pDmgt,             3 },
        { 'dn',   &SSkillParamPointers::pDn,               5 },
        { 'dra2', &SSkillParamPointers::pDra2,             2 },
        { 'dru',  &SSkillParamPointers::pDru,              3 },
        { 'dru2', &SSkillParamPointers::pDru2,             3 },
        { 'ds',   &SSkillParamPointers::pDs,               5 },
        { 'dspl', &SSkillParamPointers::pDspl,             3 },
        { 'dtnt', &SSkillParamPointers::pDtnt,             3 },
        { 'dtt',  &SSkillParamPointers::pDtt,              3 },
        { 'dttp', &SSkillParamPointers::pDttp,             3 },
        { 'dura', &SSkillParamPointers::pDura,             2 },
        { 'efta', &SSkillParamPointers::pEfta,             1 },
        { 'er',   &SSkillParamPointers::pEr,               3 },
        { 'es',   &SSkillParamPointers::pLightningImbue,   4 },
        { 'eshp', &SSkillParamPointers::pEshp,             1 },
        { 'esht', &SSkillParamPointers::pEsht,             3 },
        { 'expi', &SSkillParamPointers::pExpi,             3 },
        { 'expu', &SSkillParamPointers::pExpu,             3 },
        { 'fb',   &SSkillParamPointers::pColdImbue2,       3 },
        { 'fe',   &SSkillParamPointers::pFe,               4 },
        { 'fitp', &SSkillParamPointers::pFitp,             2 },
        { 'fz',   &SSkillParamPointers::pColdImbue1,       3 },
        { 'gdr',  &SSkillParamPointers::pGdr,              2 },
        { 'heal', &SSkillParamPointers::pHeal,             5 },
        { 'hel2', &SSkillParamPointers::pHel2,             5 },
        { 'hide', &SSkillParamPointers::pHide,             4 },
        { 'hitm', &SSkillParamPointers::pHitm,             1 },
        { 'hntp', &SSkillParamPointers::pHntp,             1 },
        { 'hpi',  &SSkillParamPointers::pHpi,              3 },
        { 'hr',   &SSkillParamPointers::pHr,               3 },
        { 'hst2', &SSkillParamPointers::pHst2,             2 },
        { 'hst3', &SSkillParamPointers::pHst3,             2 },
        { 'hste', &SSkillParamPointers::pHste,             2 },
        { 'hwir', &SSkillParamPointers::pHwir,             2 },
        { 'hwit', &SSkillParamPointers::pHwit,             2 },
        { 'iddm', &SSkillParamPointers::pIddm,             2 },
        { 'inti', &SSkillParamPointers::pInti,             3 },
        { 'irgc', &SSkillParamPointers::pIrgc,             3 },
        { 'iwky', &SSkillParamPointers::pIwky,             1 },
        { 'jobs', &SSkillParamPointers::pJobs,             2 },
        { 'kb',   &SSkillParamPointers::pKb,               3 },
        { 'ko',   &SSkillParamPointers::pKo,               3 },
        { 'lfst', &SSkillParamPointers::pLfst,             2 },
        { 'lkag', &SSkillParamPointers::pLkag,             3 },
        { 'lkcp', &SSkillParamPointers::pLkcp,             2 },
        { 'lkdd', &SSkillParamPointers::pLkdd,             2 },
        { 'lkdh', &SSkillParamPointers::pLkdh,             4 },
        { 'lkdr', &SSkillParamPointers::pLkdr,             4 },
        { 'lks2', &SSkillParamPointers::pLks2,             1 },
        { 'lnks', &SSkillParamPointers::pLnks,             5 },
        { 'luck', &SSkillParamPointers::pLuck,             2 },
        { 'mc',   &SSkillParamPointers::pMc,               3 },
        { 'mcap', &SSkillParamPointers::pMcap,             3 },
        { 'mom',  &SSkillParamPointers::pMom,              5 },
        { 'mpi',  &SSkillParamPointers::pMpi,              3 },
        { 'mscc', &SSkillParamPointers::pMscc,             2 },
        { 'msch', &SSkillParamPointers::pMsch,             3 },
        { 'msid', &SSkillParamPointers::pMsid,             2 },
        { 'msr',  &SSkillParamPointers::pMsr,              3 },
        { 'mstc', &SSkillParamPointers::pMstc,             2 },
        { 'mwdt', &SSkillParamPointers::pMwdt,             2 },
        { 'mwhh', &SSkillParamPointers::pMwhh,             2 },
        { 'mwhs', &SSkillParamPointers::pMwhs,             2 },
        { 'mwmh', &SSkillParamPointers::pMwmh,             2 },
        { 'mwtt', &SSkillParamPointers::pMwtt,             2 },
        { 'my',   &SSkillParamPointers::pMy,               5 },
        { 'nbuf', &SSkillParamPointers::pNbuf,             1 },
        { 'nmf',  &SSkillParamPointers::pNmf,              1 },
        { 'nmh',  &SSkillParamPointers::pNmh,              1 },
        { 'odar', &SSkillParamPointers::pOdar,             3 },
        { 'onff', &SSkillParamPointers::pOnff,             3 },
        { 'ovl2', &SSkillParamPointers::pOvl2,             2 },
        { 'pao',  &SSkillParamPointers::pPao,              2 },
        { 'pcdu', &SSkillParamPointers::pPcdu,             3 },
        { 'pchr', &SSkillParamPointers::pPchr,             2 },
        { 'pdm2', &SSkillParamPointers::pPdm2,             2 },
        { 'pdmg', &SSkillParamPointers::pPdmg,             2 },
        { 'php1', &SSkillParamPointers::pPhp1,             1 },
        { 'pls2', &SSkillParamPointers::pPls2,             5 },
        { 'pmdg', &SSkillParamPointers::pPmdg,             5 },
        { 'pmdp', &SSkillParamPointers::pPmdp,             5 },
        { 'pmhp', &SSkillParamPointers::pPmhp,             5 },
        { 'pmmp', &SSkillParamPointers::pPmmp,             5 },
        { 'pmp1', &SSkillParamPointers::pPmp1,             1 },
        { 'pola', &SSkillParamPointers::pPola,             3 },
        { 'ps',   &SSkillParamPointers::pPs,               4 },
        { 'puls', &SSkillParamPointers::pPuls,             2 },
        { 'pw',   &SSkillParamPointers::pPw,               5 },
        { 'pwdt', &SSkillParamPointers::pPwdt,             2 },
        { 'pwtt', &SSkillParamPointers::pPwtt,             2 },
        { 'qest', &SSkillParamPointers::pQest,             5 },
        { 'rcur', &SSkillParamPointers::pRcur,             2 },
        { 'real', &SSkillParamPointers::pReal,             4 },
        { 'reat', &SSkillParamPointers::pReat,             3 },
        { 'reqa', &SSkillParamPointers::pReqa,             2 },
        { 'reqc', &SSkillParamPointers::pReqc,             2 },
        { 'reqn', &SSkillParamPointers::pReqn,             1 },
        { 'resu', &SSkillParamPointers::pResu,             3 },
        { 'rhru', &SSkillParamPointers::pRhru,             3 },
        { 'rmut', &SSkillParamPointers::pRmut,             2 },
        { 'rpkt', &SSkillParamPointers::pRpkt,             1 },
        { 'rsag', &SSkillParamPointers::pRsag,             1 },
        { 'rt',   &SSkillParamPointers::pRt,               4 },
        { 'ru',   &SSkillParamPointers::pRu,               2 },
        { 'saps', &SSkillParamPointers::pSaps,             3 },
        { 'scls', &SSkillParamPointers::pScls,             2 },
        { 'se',   &SSkillParamPointers::pSe,               4 },
        { 'skc',  &SSkillParamPointers::pSkc,              4 },
        { 'sl',   &SSkillParamPointers::pSl,               4 },
        { 'slcc', &SSkillParamPointers::pSlcc,             1 },
        { 'smac', &SSkillParamPointers::pSmac,             3 },
        { 'spda', &SSkillParamPointers::pSpda,             3 },
        { 'spi',  &SSkillParamPointers::pSpi,              2 },
        { 'ssou', &SSkillParamPointers::pSsou,             PARAM_BIND_LAST },
        { 'sstt', &SSkillParamPointers::pSstt,             PARAM_BIND_LAST },
        { 'st',   &SSkillParamPointers::pSt,               4 },
        { 'stns', &SSkillParamPointers::pStns,             4 },
        { 'stri', &SSkillParamPointers::pStri,             3 },
        { 'summ', &SSkillParamPointers::pSumm,             6 },
        { 'tant', &SSkillParamPointers::pTant,             3 },
        { 'tb',   &SSkillParamPointers::pTb,               5 },
        { 'tcmd', &SSkillParamPointers::pTcmd,             3 },
        { 'tctc', &SSkillParamPointers::pTctc,             1 },
        { 'tel2', &SSkillParamPointers::pTel2,             3 },
        { 'tel3', &SSkillParamPointers::pTel3,             3 },
        { 'tel4', &SSkillParamPointers::pTel4,             3 },
        { 'tele', &SSkillParamPointers::pTele,             3 },
        { 'terd', &SSkillParamPointers::pTerd,             2 },
        { 'thld', &SSkillParamPointers::pThld,             2 },
        { 'thrd', &SSkillParamPointers::pThrd,             2 },
        { 'tkss', &SSkillParamPointers::pTkss,             2 },
        { 'tnt2', &SSkillParamPointers::pTnt2,             3 },
        { 'tpad', &SSkillParamPointers::pTpad,             2 },
        { 'tpdd', &SSkillParamPointers::pTpdd,             2 },
        { 'tran', &SSkillParamPointers::pTran,             3 },
        { 'trap', &SSkillParamPointers::pTrap,             1 },
        { 'zb',   &SSkillParamPointers::pZb,               3 },
    };

    // The second tags of 'getv' (the slot points at the tag, the list moves by 2).
    struct SGetvBinding
    {
        DWORD                               dwTag;
        const DWORD* SSkillParamPointers::* pSlot;
    };

    const SGetvBinding s_aGetvBindings[] =
    {
        { 'BDMD', &SSkillParamPointers::pGetvBDMD },
        { 'BLAT', &SSkillParamPointers::pGetvBLAT },
        { 'BSHP', &SSkillParamPointers::pGetvBSHP },
        { 'CBAT', &SSkillParamPointers::pGetvCBAT },
        { 'CBRA', &SSkillParamPointers::pGetvCBRA },
        { 'COAT', &SSkillParamPointers::pGetvCOAT },
        { 'CYAT', &SSkillParamPointers::pGetvCYAT },
        { 'DGAA', &SSkillParamPointers::pGetvDGAA },
        { 'DGAT', &SSkillParamPointers::pGetvDGAT },
        { 'DGHR', &SSkillParamPointers::pGetvDGHR },
        { 'DSCR', &SSkillParamPointers::pGetvDSCR },
        { 'DSER', &SSkillParamPointers::pGetvDSER },
        { 'DTAT', &SSkillParamPointers::pGetvDTAT },
        { 'DTDR', &SSkillParamPointers::pGetvDTDR },
        { 'E1SA', &SSkillParamPointers::pGetvE1SA },
        { 'E2AA', &SSkillParamPointers::pGetvE2AA },
        { 'E2AH', &SSkillParamPointers::pGetvE2AH },
        { 'E2SA', &SSkillParamPointers::pGetvE2SA },
        { 'EAAT', &SSkillParamPointers::pGetvEAAT },
        { 'FIAT', &SSkillParamPointers::pGetvFIAT },
        { 'HLAT', &SSkillParamPointers::pGetvHLAT },
        { 'HLBP', &SSkillParamPointers::pGetvHLBP },
        { 'HLFS', &SSkillParamPointers::pGetvHLFS },
        { 'HLMD', &SSkillParamPointers::pGetvHLMD },
        { 'HLMI', &SSkillParamPointers::pGetvHLMI },
        { 'HLRU', &SSkillParamPointers::pGetvHLRU },
        { 'HLSM', &SSkillParamPointers::pGetvHLSM },
        { 'LIAT', &SSkillParamPointers::pGetvLIAT },
        { 'MAAT', &SSkillParamPointers::pGetvMAAT },
        { 'MUAT', &SSkillParamPointers::pGetvMUAT },
        { 'MUCR', &SSkillParamPointers::pGetvMUCR },
        { 'MUER', &SSkillParamPointers::pGetvMUER },
        { 'RPBU', &SSkillParamPointers::pGetvRPBU },
        { 'RPDU', &SSkillParamPointers::pGetvRPDU },
        { 'RPTU', &SSkillParamPointers::pGetvRPTU },
        { 'SAAA', &SSkillParamPointers::pGetvSAAA },
        { 'STDU', &SSkillParamPointers::pGetvSTDU },
        { 'STSP', &SSkillParamPointers::pGetvSTSP },
        { 'TRAA', &SSkillParamPointers::pGetvTRAA },
        { 'WIMD', &SSkillParamPointers::pGetvWIMD },
        { 'WIRU', &SSkillParamPointers::pGetvWIRU },
    };

    const SParamBinding* FindParamBinding(DWORD dwCode)
    {
        for (size_t i = 0; i < sizeof(s_aParamBindings) / sizeof(s_aParamBindings[0]); ++i)
        {
            if (s_aParamBindings[i].dwCode == dwCode)
                return &s_aParamBindings[i];
        }
        return NULL;
    }

    const SGetvBinding* FindGetvBinding(DWORD dwTag)
    {
        for (size_t i = 0; i < sizeof(s_aGetvBindings) / sizeof(s_aGetvBindings[0]); ++i)
        {
            if (s_aGetvBindings[i].dwTag == dwTag)
                return &s_aGetvBindings[i];
        }
        return NULL;
    }

    // The first empty slot of a five-slot code; NULL when all five are taken.
    const DWORD** FindFreeSlot(const DWORD* apSlots[5])
    {
        for (int i = 0; i < 5; ++i)
        {
            if (!apSlots[i])
                return &apSlots[i];
        }
        return NULL;
    }
}

// 0xEC4AB0 / 0xEEF5E4: the list position and its value pointer, kept in globals by the original
// (written at the end of every call, read nowhere else).
static int          s_nParamIndex  = 1;
static const DWORD* s_pParamCursor = NULL;

// 0x9BBCA0. Every code points its slot at the value after it and moves the position over its
// values; a zero is skipped, and so is a nonzero value that is not a known code (or a 'getv' with an
// unknown tag; the original does not move the position there, and the scan never ends).
void BindSkillParameterPointers(CSkillData* pSkill)
{
    SSkillParamPointers& params = pSkill->m_params;
    // anParam as the DWORD values the slots point at.
    const DWORD* pParams = reinterpret_cast<const DWORD*>(pSkill->GetRecord()->anParam);

    int nIndex = PARAM_FIRST;
    const DWORD* pCursor = &pParams[nIndex];
    s_nParamIndex  = nIndex;
    s_pParamCursor = pCursor;
    while (nIndex < PARAM_COUNT)
    {
        DWORD dwCode = *pCursor;
        const int nRemaining = PARAM_COUNT - nIndex;
        if (!dwCode)
        {
            ++nIndex;
            ++pCursor;
        }
        else if (dwCode == PARAM_CODE_EFR)
        {
            if (nRemaining < 7)
                break;
            DWORD dwKind = pCursor[1];
            if (dwKind >= 1 && dwKind <= 3)
                params.apEfr[dwKind - 1] = &pCursor[1];
            nIndex += 7;
            pCursor += 7;
        }
        else if (dwCode == PARAM_CODE_SETV || dwCode == PARAM_CODE_REQI)
        {
            bool bSetv = (dwCode == PARAM_CODE_SETV);
            const int nFields = bSetv ? 4 : 3;
            if (nRemaining < nFields)
                break;
            const DWORD** ppSlot = FindFreeSlot(bSetv ? params.apSetv : params.apReqi);
            if (ppSlot)
                *ppSlot = pCursor + 1;
            nIndex += nFields;
            pCursor += nFields;
        }
        else if (dwCode == PARAM_CODE_GETV)
        {
            if (nRemaining < 2)
                break;
            const SGetvBinding* pGetv = FindGetvBinding(pCursor[1]);
            if (pGetv)
                params.*(pGetv->pSlot) = &pCursor[1];
            nIndex += 2;
            pCursor += 2;
        }
        else if (const SParamBinding* pBinding = FindParamBinding(dwCode))
        {
            const int nFields = pBinding->nAdvance == PARAM_BIND_LAST ? 2 : pBinding->nAdvance;
            if (nRemaining < nFields)
                break;
            params.*(pBinding->pSlot) = nRemaining == 1 ? pCursor : pCursor + 1;
            if (pBinding->nAdvance == PARAM_BIND_LAST)
            {
                s_nParamIndex  = nIndex + 1;
                s_pParamCursor = &pCursor[1];
                return;
            }
            nIndex += pBinding->nAdvance;
            pCursor += pBinding->nAdvance;
        }
        else
        {
            ClientRuntimeReport::Event("SKILL_UNKNOWN_PARAMETER",pSkill->GetRecord()->dwID,nIndex,(int)dwCode,_ReturnAddress());
            ++nIndex;
            ++pCursor;
        }
    }
    s_nParamIndex  = nIndex;
    s_pParamCursor = pCursor;
}
