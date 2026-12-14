#pragma once

// CSkillData.h: a static game-data row of the skill table (skilldataenc.txt / skilldata_*.txt),
// sibling of CItemData / CCharacterData. RTTI .?AVCSkillData@@, vftable 1 slot (scalar deleting
// dtor 0x960980). Created by CGlobalDataManager::CreateAndRegisterSkillRecord 0x936E40 (operator
// new(0xAD0), ctor 0x9609E0, ParseRecord 0x9602B0) and filed in its skill map (+0x16C).
//
// Layout from the ctor 0x9609E0 (two 0x3B8 blocks cleared, the record's strings, the two level
// lists), ParseRecord (the record columns), ClearEffects 0x95FC40 (+0x9E0 / +0xA40) and the
// inline accessors 0x95F4D0 (record), 0x95F4E0 (+0x9DC), 0x95F4F0 (+0xAB8).
//
// Members: ctor, dtor, ParseRecord, the record, the level lists, ClearEffects, HasActiveEffects,
// AccumulateEffects and the tooltip builders (AppendEffectDescription 0x960B50,
// AppendAccumulatedEffectDescription 0x96B150, BuildMasterySummaryRows 0x96D0E0,
// AppendSkillRequirementText 0x96D7E0, BuildSkillTooltip 0x96E480). The parameter pointer block
// (+0x004) is filled by the free BindSkillParameterPointers 0x9BBCA0 (CSkillData.cpp).

#include <windows.h>

#include "BSLib/PoolStl.h"          // LString, LWString, LList

class CStringProcessW;
struct STRING_SEPARATORS_W;
struct SSkillTooltipInfo;

// SSkillRecord (0x26C): the skilldata row (record part at CSkillData+0x774, accessor 0x95F4D0;
// CGlobalDataManager::GetSkillData 0x93F5D0 returns it). Columns in file order after the service
// column (the loader reads that one). Member names after the skilldata columns (the server's
// _RefSkill row, ServerCommon/RefRecords.h; the client reads most narrow columns as DWORDs).
// Construction 0x960010 builds only the strings; ParseRecord writes the rest.
struct SSkillRecord
{
    DWORD       dwID;                       // +000 ID
    DWORD       dwGroupID;                  // +004 GroupID (the skill line; one per UI slot)
    LWString    strBasicCode;               // +008 Basic_Code ("SKILL_CH_SWORD_SMASH_A_01")
    LWString    strBasicName;               // +024 Basic_Name
    LWString    strBasicGroup;              // +040 Basic_Group (code name of the skill line)
    DWORD       dwBasicOriginal;            // +05C Basic_Original (0: an original skill)
    BYTE        byBasicLevel;               // +060 Basic_Level
    BYTE        byBasicActivity;            // +061 Basic_Activity (nonzero: the spawn packet carries
                                            //      a token for the skill)
    BYTE        abyPad062[2];
    DWORD       dwBasicChainCode;           // +064 Basic_ChainCode: the next skill of the chain
    DWORD       dwBasicRecycleCost;         // +068
    int         nActionPreparingTime;       // +06C
    int         nActionCastingTime;         // +070
    int         nActionDuration;            // +074 Action_ActionDuration
    int         nActionReuseDelay;          // +078
    int         nActionCoolTime;            // +07C
    int         nActionFlyingSpeed;         // +080
    DWORD       dwActionInterruptable;      // +084
    union
    {
        DWORD   dwActionOverlap;            // +088 (read as one DWORD)
        struct
        {
            BYTE abyActionOverlap[3];
            BYTE byCoolTimeGroup;           // +08B the cool-down group: skills / items of one
                                            //      group share their cool down (CSkillCoolTimeManager)
        };
    };
    DWORD       dwActionAutoAttackType;     // +08C
    DWORD       dwActionInTown;             // +090
    int         nActionRange;               // +094
    BYTE        byTargetRequired;           // +098
    BYTE        byTargetTypeAnimal;         // +099
    BYTE        byTargetTypeLand;           // +09A
    BYTE        byTargetTypeBuilding;       // +09B
    BYTE        byTargetGroupSelf;          // +09C
    BYTE        byTargetGroupAlly;          // +09D
    BYTE        byTargetGroupParty;         // +09E
    BYTE        byTargetGroupEnemyM;        // +09F
    BYTE        byTargetGroupEnemyP;        // +0A0
    BYTE        byTargetGroupNeutral;       // +0A1
    BYTE        byTargetGroupDontCare;      // +0A2
    BYTE        byTargetEtcSelectDeadBody;  // +0A3
    DWORD       adwReqCommonMastery[2];     // +0A4 ReqCommon_Mastery1 / 2 (mastery ids)
    BYTE        abyReqCommonMasteryLevel[2]; // +0AC ReqCommon_MasteryLevel1 / 2
    BYTE        abyPad0AE[2];
    int         nReqCommonStr;              // +0B0
    int         nReqCommonInt;              // +0B4
    DWORD       adwReqLearnSkill[3];        // +0B8 ReqLearn_Skill1..3 (skill group ids)
    BYTE        abyReqLearnSkillLevel[3];   // +0C4 ReqLearn_SkillLevel1..3
    BYTE        byPad0C7;
    DWORD       dwReqLearnSP;               // +0C8 (nonzero: the skill can be learned, bEnabled)
    DWORD       dwReqLearnRace;             // +0CC
    DWORD       adwReqRestriction[2];       // +0D0 Req_Restriction1 / 2
    DWORD       adwReqCastWeapon[2];        // +0D8 ReqCast_Weapon1 / 2 (CICMonster / CICCos pick
                                            //      the disguise gear by the first one)
    int         nConsumeHP;                 // +0E0
    int         nConsumeMP;                 // +0E4
    WORD        wConsumeHPRatio;            // +0E8
    WORD        wConsumeMPRatio;            // +0EA
    DWORD       dwConsumeWHAN;              // +0EC
    DWORD       dwUISkillTab;               // +0F0
    DWORD       dwUISkillPage;              // +0F4
    DWORD       dwUISkillColumn;            // +0F8 the slot row index of the mastery window
                                            //      (SMasterySlotTable::vecRows)
    DWORD       dwUISkillRow;               // +0FC the slot place in that row
    int         nAIAttackChance;            // +100
    DWORD       dwAISkillType;              // +104
    LString     strUIIconFile;              // +108 UI_IconFile (narrow, "icon\" in front)
    LWString    strUISkillName;             // +124
    LWString    strUISkillToolTip;          // +140
    LWString    strUISkillToolTipDesc;      // +15C
    LWString    strUISkillStudyDesc;        // +178
    int         anParam[50];                // +194 Param1..Param50
    DWORD       dwChainPrevID;              // +25C the skill before this one in its chain
                                            //      (CGlobalDataManager::PropagateSkillChainIds)
    DWORD       dwChainRootID;              // +260 the first skill of the chain
    DWORD       dwIdleEffectId;             // +264 the imbue skill nearest to this one's imbue value
                                            //      (CGlobalDataManager::ResolveRelatedSkill, "T" / "H"
                                            //      SKILL skills only); the skill a disguised monster
                                            //      shows (CICMonster::BuildJobDisguise)
    BYTE        bEnabled;                   // +268 dwReqLearnSP != 0 (ParseRecord; accessor 0x95F4E0)
    BYTE        abyPad269[3];
};

C_ASSERT(FIELD_OFFSET(SSkillRecord, strBasicCode)           == 0x008);
C_ASSERT(FIELD_OFFSET(SSkillRecord, strBasicGroup) == (sizeof(void*) == 8 ? 72 : 0x040));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwBasicOriginal) == (sizeof(void*) == 8 ? 104 : 0x05C));
C_ASSERT(FIELD_OFFSET(SSkillRecord, byBasicLevel) == (sizeof(void*) == 8 ? 108 : 0x060));
C_ASSERT(FIELD_OFFSET(SSkillRecord, byBasicActivity) == (sizeof(void*) == 8 ? 109 : 0x061));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwBasicChainCode) == (sizeof(void*) == 8 ? 112 : 0x064));
C_ASSERT(FIELD_OFFSET(SSkillRecord, byCoolTimeGroup) == (sizeof(void*) == 8 ? 151 : 0x08B));
C_ASSERT(FIELD_OFFSET(SSkillRecord, nActionRange) == (sizeof(void*) == 8 ? 160 : 0x094));
C_ASSERT(FIELD_OFFSET(SSkillRecord, byTargetEtcSelectDeadBody) == (sizeof(void*) == 8 ? 175 : 0x0A3));
C_ASSERT(FIELD_OFFSET(SSkillRecord, adwReqCommonMastery) == (sizeof(void*) == 8 ? 176 : 0x0A4));
C_ASSERT(FIELD_OFFSET(SSkillRecord, abyReqCommonMasteryLevel) == (sizeof(void*) == 8 ? 184 : 0x0AC));
C_ASSERT(FIELD_OFFSET(SSkillRecord, adwReqLearnSkill) == (sizeof(void*) == 8 ? 196 : 0x0B8));
C_ASSERT(FIELD_OFFSET(SSkillRecord, abyReqLearnSkillLevel) == (sizeof(void*) == 8 ? 208 : 0x0C4));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwReqLearnSP) == (sizeof(void*) == 8 ? 212 : 0x0C8));
C_ASSERT(FIELD_OFFSET(SSkillRecord, adwReqCastWeapon) == (sizeof(void*) == 8 ? 228 : 0x0D8));
C_ASSERT(FIELD_OFFSET(SSkillRecord, wConsumeHPRatio) == (sizeof(void*) == 8 ? 244 : 0x0E8));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwUISkillColumn) == (sizeof(void*) == 8 ? 260 : 0x0F8));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwUISkillRow) == (sizeof(void*) == 8 ? 264 : 0x0FC));
C_ASSERT(FIELD_OFFSET(SSkillRecord, strUIIconFile) == (sizeof(void*) == 8 ? 280 : 0x108));
C_ASSERT(FIELD_OFFSET(SSkillRecord, strUISkillName) == (sizeof(void*) == 8 ? 312 : 0x124));
C_ASSERT(FIELD_OFFSET(SSkillRecord, strUISkillStudyDesc) == (sizeof(void*) == 8 ? 408 : 0x178));
C_ASSERT(FIELD_OFFSET(SSkillRecord, anParam) == (sizeof(void*) == 8 ? 440 : 0x194));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwChainPrevID) == (sizeof(void*) == 8 ? 640 : 0x25C));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwChainRootID) == (sizeof(void*) == 8 ? 644 : 0x260));
C_ASSERT(FIELD_OFFSET(SSkillRecord, dwIdleEffectId) == (sizeof(void*) == 8 ? 648 : 0x264));
C_ASSERT(FIELD_OFFSET(SSkillRecord, bEnabled) == (sizeof(void*) == 8 ? 652 : 0x268));
C_ASSERT(sizeof(SSkillRecord) == (sizeof(void*) == 8 ? 656 : 0x26C));

// SSkillParamPointers (0x3B8): one pointer per parameter code of the skill, into anParam: to the
// first value after the code (NULL when the skill has no such code); filled by
// BindSkillParameterPointers 0x9BBCA0. Members are named after their code (the four-letter tags of
// the skilldata Param columns, 'getv' entries after their second tag), the comment gives the values
// the code takes. The imbue slots keep the names of their CGlobalDataManager::BuildSkillIndexes use
// (the first value is a key of the imbue maps).
struct SSkillParamPointers
{
    const DWORD*    pAtt;                   // +000 'att' 5 values
    const DWORD*    pPdmg;                  // +004 'pdmg' 1 value
    const DWORD*    pPdm2;                  // +008 'pdm2' 1 value
    const DWORD*    pKo;                    // +00C 'ko' 2 values
    const DWORD*    pDa;                    // +010 'da' 1 value
    const DWORD*    pCr;                    // +014 'cr' 2 values
    const DWORD*    pCk;                    // +018 'ck' 1 value
    const DWORD*    pGdr;                   // +01C 'gdr' 1 value
    const DWORD*    pHr;                    // +020 'hr' 2 values
    const DWORD*    pRu;                    // +024 'ru' 1 value
    const DWORD*    pKb;                    // +028 'kb' 2 values
    const DWORD*    pSaps;                  // +02C 'saps' 2 values
    const DWORD*    pDefp;                  // +030 'defp' 3 values
    const DWORD*    pDefr;                  // +034 'defr' 2 values
    const DWORD*    pAr;                    // +038 'ar' 2 values
    const DWORD*    pDar;                   // +03C 'dar' 2 values
    const DWORD*    pOdar;                  // +040 'odar' 2 values
    const DWORD*    pAo;                    // +044 'ao' no own value (the next code)
    const DWORD*    pBr;                    // +048 'br' 2 values
    const DWORD*    pEr;                    // +04C 'er' 2 values
    const DWORD*    pDura;                  // +050 'dura' 1 value
    const DWORD*    pOnff;                  // +054 'onff' 2 values
    const DWORD*    pMc;                    // +058 'mc' 2 values
    const DWORD*    apEfr[3];               // +05C 'efr' by its first value 1..3 (6 values)
    const DWORD*    pEshp;                  // +068 'eshp' no own value (the next code)
    const DWORD*    pStns;                  // +06C 'stns' 3 values
    const DWORD*    pEsht;                  // +070 'esht' 2 values
    const DWORD*    pFitp;                  // +074 'fitp' 1 value
    const DWORD*    pCnsm;                  // +078 'cnsm' 3 values
    const DWORD*    pRhru;                  // +07C 'rhru' 2 values
    const DWORD*    pDcmp;                  // +080 'dcmp' 1 value
    const DWORD*    pHpi;                   // +084 'hpi' 2 values
    const DWORD*    pMpi;                   // +088 'mpi' 2 values
    const DWORD*    pPw;                    // +08C 'pw' 4 values
    const DWORD*    pHste;                  // +090 'hste' 1 value
    const DWORD*    pHst2;                  // +094 'hst2' 1 value
    const DWORD*    pHst3;                  // +098 'hst3' 1 value
    const DWORD*    pTctc;                  // +09C 'tctc' no own value (the next code)
    const DWORD*    pHitm;                  // +0A0 'hitm' no own value (the next code)
    const DWORD*    pRpkt;                  // +0A4 'rpkt' no own value (the next code)
    const DWORD*    pIrgc;                  // +0A8 'irgc' 2 values
    const DWORD*    pApru;                  // +0AC 'apru' 2 values
    const DWORD*    pApau;                  // +0B0 'apau' 2 values
    const DWORD*    pTerd;                  // +0B4 'terd' 1 value
    const DWORD*    pThrd;                  // +0B8 'thrd' 1 value
    const DWORD*    pTpdd;                  // +0BC 'tpdd' 1 value
    const DWORD*    pTpad;                  // +0C0 'tpad' 1 value
    const DWORD*    pTele;                  // +0C4 'tele' 2 values
    const DWORD*    pTel2;                  // +0C8 'tel2' 2 values
    const DWORD*    pTel3;                  // +0CC 'tel3' 2 values
    const DWORD*    pReat;                  // +0D0 'reat' 2 values
    const DWORD*    pBgra;                  // +0D4 'bgra' 2 values
    const DWORD*    pReal;                  // +0D8 'real' 3 values
    const DWORD*    pPola;                  // +0DC 'pola' 2 values
    const DWORD*    pSumm;                  // +0E0 'summ' 5 values
    const DWORD*    pColdImbue1;            // +0E4 'fz' 2 values
    const DWORD*    pColdImbue2;            // +0E8 'fb' 2 values
    const DWORD*    pLightningImbue;        // +0EC 'es' 3 values
    const DWORD*    pFireImbue;             // +0F0 'bu' 3 values
    const DWORD*    pPs;                    // +0F4 'ps' 3 values
    const DWORD*    pZb;                    // +0F8 'zb' 2 values
    const DWORD*    pHeal;                  // +0FC 'heal' 4 values
    const DWORD*    pResu;                  // +100 'resu' 2 values
    const DWORD*    pCura;                  // +104 'cura' 1 value
    const DWORD*    pMsid;                  // +108 'msid' 1 value
    const DWORD*    pMom;                   // +10C 'mom' 4 values
    const DWORD*    pPmhp;                  // +110 'pmhp' 4 values
    const DWORD*    pPmmp;                  // +114 'pmmp' 4 values
    const DWORD*    pPmdp;                  // +118 'pmdp' 4 values
    const DWORD*    pPmdg;                  // +11C 'pmdg' 4 values
    const DWORD*    pPhp1;                  // +120 'php1' no own value (the next code)
    const DWORD*    pPmp1;                  // +124 'pmp1' no own value (the next code)
    const DWORD*    pPao;                   // +128 'pao' 1 value
    const DWORD*    pSsou;                  // +12C 'ssou' the rest of the list
    const DWORD*    pCbuf;                  // +130 'cbuf' no own value (the next code)
    const DWORD*    pNbuf;                  // +134 'nbuf' no own value (the next code)
    const DWORD*    pNmf;                   // +138 'nmf' no own value (the next code)
    const DWORD*    pNmh;                   // +13C 'nmh' no own value (the next code)
    const DWORD*    pBcnt;                  // +140 'bcnt' 1 value
    const DWORD*    pJobs;                  // +144 'jobs' 1 value
    const DWORD*    pChst;                  // +148 'chst' 1 value
    const DWORD*    pChpi;                  // +14C 'chpi' 1 value
    const DWORD*    pCsum;                  // +150 'csum' 1 value
    const DWORD*    pCivi;                  // +154 'civi' 1 value
    const DWORD*    pCabf;                  // +158 'cabf' 1 value
    const DWORD*    pTel4;                  // +15C 'tel4' 2 values
    const DWORD*    pSstt;                  // +160 'sstt' the rest of the list
    const DWORD*    pRsag;                  // +164 'rsag' no own value (the next code)
    const DWORD*    pIwky;                  // +168 'iwky' no own value (the next code)
    const DWORD*    pSmac;                  // +16C 'smac' 2 values
    const DWORD*    pAgac;                  // +170 'agac' 2 values
    const DWORD*    pDac;                   // +174 'dac' 1 value
    const DWORD*    pPls2;                  // +178 'pls2' 4 values
    const DWORD*    pHel2;                  // +17C 'hel2' 4 values
    const DWORD*    pBbuf;                  // +180 'bbuf' no own value (the next code)
    const DWORD*    pPcdu;                  // +184 'pcdu' 2 values
    const DWORD*    pChcr;                  // +188 'chcr' 1 value
    const DWORD*    pCmcr;                  // +18C 'cmcr' 1 value
    const DWORD*    pLnks;                  // +190 'lnks' 4 values
    const DWORD*    pLks2;                  // +194 'lks2' no own value (the next code)
    const DWORD*    pLkcp;                  // +198 'lkcp' 1 value
    const DWORD*    pOvl2;                  // +19C 'ovl2' 1 value
    const DWORD*    pScls;                  // +1A0 'scls' 1 value
    const DWORD*    pPuls;                  // +1A4 'puls' 1 value
    const DWORD*    apSetv[5];              // +1A8 'setv' the first five rows (3 values each)
    const DWORD*    pReqc;                  // +1BC 'reqc' 1 value
    const DWORD*    apReqi[5];              // +1C0 'reqi' the first five rows (2 values each)
    const DWORD*    pReqn;                  // +1D4 'reqn' no own value (the next code)
    const DWORD*    pReqa;                  // +1D8 'reqa' 1 value
    const DWORD*    pAtca;                  // +1DC 'atca' 2 values
    const DWORD*    pTant;                  // +1E0 'tant' 2 values
    const DWORD*    pTnt2;                  // +1E4 'tnt2' 2 values
    const DWORD*    pDtnt;                  // +1E8 'dtnt' 2 values
    const DWORD*    pDmgt;                  // +1EC 'dmgt' 2 values
    const DWORD*    pDru;                   // +1F0 'dru' 2 values
    const DWORD*    pDru2;                  // +1F4 'dru2' 2 values
    const DWORD*    pStri;                  // +1F8 'stri' 2 values
    const DWORD*    pSpda;                  // +1FC 'spda' 2 values
    const DWORD*    pExpi;                  // +200 'expi' 2 values
    const DWORD*    pInti;                  // +204 'inti' 2 values
    const DWORD*    pAbir;                  // +208 'abir' 2 values
    const DWORD*    pTkss;                  // +20C 'tkss' 1 value
    const DWORD*    pLfst;                  // +210 'lfst' 1 value
    const DWORD*    pTran;                  // +214 'tran' 2 values
    const DWORD*    pCurt;                  // +218 'curt' 2 values
    const DWORD*    pCurl;                  // +21C 'curl' 3 values
    const DWORD*    pRcur;                  // +220 'rcur' 1 value
    const DWORD*    pDmgr;                  // +224 'dmgr' 4 values
    const DWORD*    pDgmp;                  // +228 'dgmp' 1 value
    const DWORD*    pDra2;                  // +22C 'dra2' 1 value
    const DWORD*    pHwir;                  // +230 'hwir' 1 value
    const DWORD*    pAbnb;                  // +234 'abnb' 1 value
    const DWORD*    pDtt;                   // +238 'dtt' 2 values
    const DWORD*    pDttp;                  // +23C 'dttp' 2 values
    const DWORD*    pHide;                  // +240 'hide' 3 values
    const DWORD*    pDcri;                  // +244 'dcri' 1 value
    const DWORD*    pSe;                    // +248 'se' 3 values
    const DWORD*    pRt;                    // +24C 'rt' 3 values
    const DWORD*    pSl;                    // +250 'sl' 3 values
    const DWORD*    pFe;                    // +254 'fe' 3 values
    const DWORD*    pMy;                    // +258 'my' 4 values
    const DWORD*    pBl;                    // +25C 'bl' 5 values
    const DWORD*    pDn;                    // +260 'dn' 4 values
    const DWORD*    pSt;                    // +264 'st' 3 values
    const DWORD*    pDs;                    // +268 'ds' 4 values
    const DWORD*    pCa;                    // +26C 'ca' 3 values
    const DWORD*    pCssr;                  // +270 'cssr' 4 values
    const DWORD*    pCsit;                  // +274 'csit' 4 values
    const DWORD*    pCspd;                  // +278 'cspd' 4 values
    const DWORD*    pCsmd;                  // +27C 'csmd' 4 values
    const DWORD*    pCshp;                  // +280 'cshp' 6 values
    const DWORD*    pCsmp;                  // +284 'csmp' 6 values
    const DWORD*    pTb;                    // +288 'tb' 4 values
    const DWORD*    pLkdr;                  // +28C 'lkdr' 3 values
    const DWORD*    pLkag;                  // +290 'lkag' 2 values
    const DWORD*    pLkdd;                  // +294 'lkdd' 1 value
    const DWORD*    pThld;                  // +298 'thld' 1 value
    const DWORD*    pTcmd;                  // +29C 'tcmd' 2 values
    const DWORD*    pHntp;                  // +2A0 'hntp' no own value (the next code)
    const DWORD*    pSkc;                   // +2A4 'skc' 3 values
    const DWORD*    pSlcc;                  // +2A8 'slcc' no own value (the next code)
    const DWORD*    pPchr;                  // +2AC 'pchr' 1 value
    const DWORD*    pQest;                  // +2B0 'qest' 4 values
    const DWORD*    pTrap;                  // +2B4 'trap' no own value (the next code)
    const DWORD*    pMsch;                  // +2B8 'msch' 2 values
    const DWORD*    pMcap;                  // +2BC 'mcap' 2 values
    const DWORD*    pRmut;                  // +2C0 'rmut' 1 value
    const DWORD*    pEfta;                  // +2C4 'efta' no own value (the next code)
    const DWORD*    pAlcu;                  // +2C8 'alcu' 1 value
    const DWORD*    pLuck;                  // +2CC 'luck' 1 value
    const DWORD*    pPwtt;                  // +2D0 'pwtt' 1 value
    const DWORD*    pMwtt;                  // +2D4 'mwtt' 1 value
    const DWORD*    pPwdt;                  // +2D8 'pwdt' 1 value
    const DWORD*    pMwdt;                  // +2DC 'mwdt' 1 value
    const DWORD*    pMwhh;                  // +2E0 'mwhh' 1 value
    const DWORD*    pMwmh;                  // +2E4 'mwmh' 1 value
    const DWORD*    pMwhs;                  // +2E8 'mwhs' 1 value
    const DWORD*    pMstc;                  // +2EC 'mstc' 1 value
    const DWORD*    pMscc;                  // +2F0 'mscc' 1 value
    const DWORD*    pLkdh;                  // +2F4 'lkdh' 3 values
    const DWORD*    pGetvE1SA;              // +2F8 'getv' E1SA
    const DWORD*    pGetvE2SA;              // +2FC 'getv' E2SA
    const DWORD*    pGetvE2AA;              // +300 'getv' E2AA
    const DWORD*    pGetvE2AH;              // +304 'getv' E2AH
    const DWORD*    pGetvWIMD;              // +308 'getv' WIMD
    const DWORD*    pGetvWIRU;              // +30C 'getv' WIRU
    const DWORD*    pGetvEAAT;              // +310 'getv' EAAT
    const DWORD*    pGetvCOAT;              // +314 'getv' COAT
    const DWORD*    pGetvFIAT;              // +318 'getv' FIAT
    const DWORD*    pGetvLIAT;              // +31C 'getv' LIAT
    const DWORD*    pGetvCYAT;              // +320 'getv' CYAT
    const DWORD*    pGetvRPDU;              // +324 'getv' RPDU
    const DWORD*    pGetvRPTU;              // +328 'getv' RPTU
    const DWORD*    pGetvRPBU;              // +32C 'getv' RPBU
    const DWORD*    pGetvCBRA;              // +330 'getv' CBRA
    const DWORD*    pGetvCBAT;              // +334 'getv' CBAT
    const DWORD*    pGetvSTSP;              // +338 'getv' STSP
    const DWORD*    pGetvSTDU;              // +33C 'getv' STDU
    const DWORD*    pGetvDGAT;              // +340 'getv' DGAT
    const DWORD*    pGetvDGHR;              // +344 'getv' DGHR
    const DWORD*    pGetvDGAA;              // +348 'getv' DGAA
    const DWORD*    pGetvDTAT;              // +34C 'getv' DTAT
    const DWORD*    pGetvDTDR;              // +350 'getv' DTDR
    const DWORD*    pGetvBLAT;              // +354 'getv' BLAT
    const DWORD*    pGetvBSHP;              // +358 'getv' BSHP
    const DWORD*    pGetvSAAA;              // +35C 'getv' SAAA
    const DWORD*    pGetvTRAA;              // +360 'getv' TRAA
    const DWORD*    pGetvMUAT;              // +364 'getv' MUAT
    const DWORD*    pGetvMUER;              // +368 'getv' MUER
    const DWORD*    pGetvMUCR;              // +36C 'getv' MUCR
    const DWORD*    pGetvDSER;              // +370 'getv' DSER
    const DWORD*    pGetvDSCR;              // +374 'getv' DSCR
    const DWORD*    pGetvBDMD;              // +378 'getv' BDMD
    const DWORD*    pGetvHLRU;              // +37C 'getv' HLRU
    const DWORD*    pGetvHLMD;              // +380 'getv' HLMD
    const DWORD*    pGetvHLAT;              // +384 'getv' HLAT
    const DWORD*    pGetvHLFS;              // +388 'getv' HLFS
    const DWORD*    pGetvHLMI;              // +38C 'getv' HLMI
    const DWORD*    pGetvHLBP;              // +390 'getv' HLBP
    const DWORD*    pGetvHLSM;              // +394 'getv' HLSM
    const DWORD*    pGetvMAAT;              // +398 'getv' MAAT
    const DWORD*    pSpi;                   // +39C 'spi' 1 value
    const DWORD*    pHwit;                  // +3A0 'hwit' 1 value
    const DWORD*    pBldr;                  // +3A4 'bldr' 4 values
    const DWORD*    pMsr;                   // +3A8 'msr' 2 values
    const DWORD*    pExpu;                  // +3AC 'expu' 2 values
    const DWORD*    pDspl;                  // +3B0 'dspl' 2 values
    const DWORD*    pIddm;                  // +3B4 'iddm' 1 value
};

C_ASSERT(FIELD_OFFSET(SSkillParamPointers, apEfr) == (sizeof(void*) == 8 ? 184 : 0x05C));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pColdImbue1) == (sizeof(void*) == 8 ? 456 : 0x0E4));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pFireImbue) == (sizeof(void*) == 8 ? 480 : 0x0F0));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, apSetv) == (sizeof(void*) == 8 ? 848 : 0x1A8));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, apReqi) == (sizeof(void*) == 8 ? 896 : 0x1C0));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pDtt) == (sizeof(void*) == 8 ? 1136 : 0x238));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pHide) == (sizeof(void*) == 8 ? 1152 : 0x240));
C_ASSERT(FIELD_OFFSET(SSkillParamPointers, pEfta) == (sizeof(void*) == 8 ? 1416 : 0x2C4));
C_ASSERT(sizeof(SSkillParamPointers) == (sizeof(void*) == 8 ? 1904 : 0x3B8));

class CSkillData
{
public:
    typedef LList<CSkillData*>::Type LevelList;

    // The values of the stealth / detection codes ('hide', 'dtt', 'dttp'): every set bit of dwMask
    // is one stealth kind (32 kinds), all at level dwLevel.
    struct SLevelMask
    {
        DWORD dwMask;       // +00
        DWORD dwLevel;      // +04
    };
    // The values of 'efr' with first value 2 (apEfr[1]): kind 1 limits the detection to dwRange units.
    struct SRange
    {
        DWORD dwSelector;   // +00 2
        DWORD dwKind;       // +04
        DWORD dwRange;      // +08
    };

    // 0x9609E0: both blocks cleared, the record's strings, the two level lists.
    CSkillData();
    // 0x960240 (scalar deleting dtor 0x960980)
    virtual ~CSkillData();                                                     // 0

    // 0x9602B0: the record columns after the service column, then the parameter pointers
    // (BindSkillParameterPointers). Returns the ID.
    DWORD ParseRecord(CStringProcessW* pLine, STRING_SEPARATORS_W* pSeparators);

    // 0x95F4D0 (inline)
    SSkillRecord* GetRecord() { return &m_record; }
    // 0x95F4E0 (inline)
    BYTE IsEnabled() const { return m_record.bEnabled; }
    // 0x95F4F0 (inline)
    LevelList* GetPreviousLevels() { return &m_listPreviousLevels; }

    // Typed views of the parameter values CICharactor / CISkillObj read (NULL without the code).
    const SRange*     GetRangeParam() const     { return reinterpret_cast<const SRange*>(m_params.apEfr[1]); }
    const SLevelMask* GetDetectLevels() const   { return reinterpret_cast<const SLevelMask*>(m_params.pDtt); }
    const SLevelMask* GetRevealLevels() const   { return reinterpret_cast<const SLevelMask*>(m_params.pDttp); }
    const SLevelMask* GetStealthLevels() const  { return reinterpret_cast<const SLevelMask*>(m_params.pHide); }

    // 0x95FF90: empty both level lists (CGlobalDataManager::RebuildSkillLinks).
    void ClearLevelLinks();
    // 0x96CF90 / 0x96CFD0: append pSkill to the previous / next levels.
    void AddPreviousLevel(CSkillData* pSkill);
    void AddNextLevel(CSkillData* pSkill);
    // 0x95FC40: clear the accumulated effects (+0x3BC block, +0x9E0, +0xA40).
    void ClearEffects();
    // 0x95F510: a skill that hurts its target (not passive, needs a target, an attack / imbue /
    // abnormal-state / damage code).
    BOOL HasActiveEffects() const;
    // 0x95F690: add the effect values of pLevelParams (one level of the chain) into
    // pAccumulated and the effect slots (+0x9E0 / +0xA40).
    void AccumulateEffects(const SSkillParamPointers* pLevelParams, SSkillParamPointers* pAccumulated);
    // 0x960B50: append the effect lines of this skill to *pText.
    void AppendEffectDescription(LWString* pText, BYTE bExtended);
    // 0x96B150: append the abnormal-state / imbue lines of the accumulated effect slots to *pText.
    void AppendAccumulatedEffectDescription(LWString* pText, const SSkillParamPointers* pAccumulated);
    // 0x96D0E0: pInfo->listRows: required mastery level, STR, INT, previous skills, learn SP.
    void BuildMasterySummaryRows(SSkillTooltipInfo* pInfo);
    // 0x96D7E0: pInfo->strRequirements (consumed HP / MP, weapon types), the required items
    // (pInfo->strItemRequirements, vecRequiredItems, bEssentialItem).
    void AppendSkillRequirementText(SSkillTooltipInfo* pInfo);
    // 0x96E480: the tooltip of the skill. nParts 1: the requirements, 2: the effect lines (of the whole
    // chain for a chain skill), 4: the requirement rows. bExtended goes to AppendEffectDescription.
    void BuildSkillTooltip(BYTE nParts, SSkillTooltipInfo* pInfo, BYTE bExtended);

public:
    SSkillParamPointers m_params;                   // +004 parameter pointers (BindSkillParameterPointers)
    SSkillParamPointers m_accumulatedParams;        // +3BC the chain's effect values summed up
                                                    //      (AccumulateEffects; BuildSkillTooltip)
    SSkillRecord        m_record;                   // +774
    int                 m_anEffectValue[24];        // +9E0 (ClearEffects)
    BYTE                m_abyEffectFlag[24];        // +A40 (ClearEffects)
    BYTE                m_abyReservedA58[0x5C];     // +A58 no ported body touches these
    int                 m_nKnockdownLevel;          // +AB4 the 'ko' level of the accumulated effects
                                                    //      (AppendAccumulatedEffectDescription)
    LevelList           m_listPreviousLevels;       // +AB8 the skills of the line one level lower
    LevelList           m_listNextLevels;           // +AC4 the skills of the line one level higher
};

C_ASSERT(FIELD_OFFSET(CSkillData, m_params) == (sizeof(void*) == 8 ? 8 : 0x004));
C_ASSERT(FIELD_OFFSET(CSkillData, m_accumulatedParams) == (sizeof(void*) == 8 ? 1912 : 0x3BC));
C_ASSERT(FIELD_OFFSET(CSkillData, m_nKnockdownLevel) == (sizeof(void*) == 8 ? 4684 : 0xAB4));
C_ASSERT(FIELD_OFFSET(CSkillData, m_record) == (sizeof(void*) == 8 ? 3816 : 0x774));
C_ASSERT(FIELD_OFFSET(CSkillData, m_anEffectValue) == (sizeof(void*) == 8 ? 4472 : 0x9E0));
C_ASSERT(FIELD_OFFSET(CSkillData, m_abyEffectFlag) == (sizeof(void*) == 8 ? 4568 : 0xA40));
C_ASSERT(FIELD_OFFSET(CSkillData, m_listPreviousLevels) == (sizeof(void*) == 8 ? 4688 : 0xAB8));
C_ASSERT(FIELD_OFFSET(CSkillData, m_listNextLevels) == (sizeof(void*) == 8 ? 4704 : 0xAC4));
C_ASSERT(sizeof(CSkillData) == (sizeof(void*) == 8 ? 4720 : 0xAD0));

// 0x9BBCA0 (free, cdecl): point the parameter slots of pSkill (m_params) at the values of the
// parameter codes in its record's anParam (Param2 onwards).
void BindSkillParameterPointers(CSkillData* pSkill);

// 0x9C7830 (free; defined in CICharactor.cpp): raise the 32 slot levels of the set mask bits to
// pMask->dwLevel (bReset: zero them first).
void ApplyMaxToMaskedSlots(int bReset, const CSkillData::SLevelMask* pMask, DWORD adwSlots[32]);
