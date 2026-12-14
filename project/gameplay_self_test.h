#include "ServerCommon/RefRecords.h"
#include "SR_GameServer/AsyncJobMgr.h"
#pragma once

#include "SR_GameServer/GCharAutoCommandActor.h"
#include "SR_GameServer/AsyncQuery_LogWriter.h"
#include "ServerCommon/RefSkill.h"
#include "SR_GameServer/skill/SkillGlobal.h"
#include "SR_GameServer/GObjPC.h"
#include "SR_GameServer/GameTime.h"
#include "SR_GameServer/AIHive.h"
#include "SR_GameServer/AISkill.h"
#include "SR_GameServer/SkillData.h"
#include "SR_GameServer/AINest.h"
#include "SR_GameServer/TrainingCamp.h"
#include "SR_GameServer/RgnTerrain.h"
#include "SR_GameServer/GObjMob.h"
#include "ServerFramework/ServerConfig.h"
#include "SR_GameServer/GItemEquip.h"
#include "SR_GameServer/ZoeZoeRnd.h"
#include "SR_GameServer/TJ_SkillKeeper.h"
#include <time.h>

class GameplayDevilItemProbe : public CGItemEquip
{
public:
    BOOL devil;
    explicit GameplayDevilItemProbe(BOOL value = TRUE) : devil(value) {}
    virtual BOOL IsDevilSpirit() { return devil; }
};

class GameplayAvatarProbe : public CGObjPC
{
public:
    CGItem* avatar[5];
    GameplayAvatarProbe() { memset(avatar, 0, sizeof(avatar)); }
    virtual BOOL IsPC() { return TRUE; }
    virtual CGItem* GetAvatarInventoryItem(int slot)
    {
        return slot >= 0 && slot < 5 ? avatar[slot] : NULL;
    }
};

class GameplayTargetProbe : public CGObjPC
{
public:
    CGObjChar* expectedTarget;
    bool checkedTarget;
    GameplayTargetProbe() : expectedTarget(NULL), checkedTarget(false) {}
    virtual BOOL IsPC() { return TRUE; }
    virtual int IsEnemy(INT_PTR target, BYTE)
    {
        return reinterpret_cast<CGObjChar*>(target) == expectedTarget;
    }
    virtual int CheckAttackable(INT_PTR target, int mode, INT_PTR error)
    {
        checkedTarget = reinterpret_cast<CGObjChar*>(target) == expectedTarget && mode == 3;
        *reinterpret_cast<WORD*>(error) = 0x3006;
        return 0;
    }
};

// Run the production skill parser, handler lookup and SQL formatter without server services.
inline bool RunGameServerGameplaySelfTest()
{
    {
        RefSkill scroll = {};
        scroll.Basic_Code = "TEST_EXP_SP_SCROLL";
        scroll.Param[0] = 3;
        scroll.Param[1] = 'cbuf';
        scroll.Param[2] = 'dura';
        scroll.Param[3] = 3600000;
        scroll.Param[4] = 'zz01';
        scroll.Param[5] = 'zz02';
        scroll.Param[6] = 'getv';
        scroll.Param[7] = 'ZZZZ';
        scroll.Param[8] = 'expu';
        scroll.Param[9] = 100;
        scroll.Param[10] = 100;
        scroll.Param[49] = 'efr';  // No room for the payload in Param1..Param50.
        scroll.ParseParams();
        const DWORD* duration = scroll.ParamValueAt(SKILLPTR_dura);
        const DWORD* bonus = scroll.ParamValueAt(SKILLPTR_expu);
        if (!scroll.ParamValueAt(SKILLPTR_cbuf) || !duration || *duration != 3600000
            || !bonus || bonus[0] != 100 || bonus[1] != 100
            || scroll.ParamValueAt(SKILLPTR_efr1))
            return false;
    }
    {
        CReferenceData refs;
        GameplayAvatarProbe player;
        GameplayDevilItemProbe devil;
        GameplayDevilItemProbe otherSpirit;
        GameplayDevilItemProbe ordinary(FALSE);
        RefObjItem reference;
        reference.TypeID = (WORD)((3 << 2) | (1 << 5) | (14 << 7) | (1 << 11));
        CInstanceItem record;
        record.m_pRefObj = &reference;
        record.RefItemID = 45001;
        record.OptLevel = 5;
        record.Data = (int)time(NULL) + 3600;
        devil.m_pRecord = &record;
        CInstanceItem otherRecord;
        otherRecord.m_pRefObj = &reference;
        otherRecord.RefItemID = 45002;
        otherRecord.OptLevel = 5;
        otherRecord.Data = record.Data;
        otherSpirit.m_pRecord = &otherRecord;
        RefSkill requirement = {};
        requirement.ID = 61234;
        requirement.Basic_Code = "TEST_DEVIL_REQUIREMENT";
        requirement.ReqCast_Weapon1 = requirement.ReqCast_Weapon2 = 255;
        requirement.Param[0] = 3;
        requirement.Param[1] = 'reqi';
        requirement.Param[2] = 14;
        requirement.Param[3] = 1;
        requirement.Param[4] = 'dura';
        requirement.Param[5] = 600000;
        requirement.ParseParams();
        RefSkillByItemOptLevel* grant = new RefSkillByItemOptLevel;
        grant->SkillID = requirement.ID;
        refs.m_mapItemOptLevel128[(static_cast<unsigned __int64>(record.RefItemID) << 32) | 3].push_back(grant);
        refs.m_mapItemOptLevel128[(static_cast<unsigned __int64>(record.RefItemID) << 32) | 6];
        if (!CTJ_SkillKeeper::IsDevilSpiritBuff(&requirement))
            return false;
        requirement.Target_Required = 1;
        if (CTJ_SkillKeeper::IsDevilSpiritBuff(&requirement))
            return false;
        requirement.Target_Required = 0;
        RefSkill custom = {};
        custom.ID = 61235;
        custom.Basic_Code = "TEST_CUSTOM_SPIRIT_BUFF";
        custom.TargetGroup_Self = 1;
        custom.Param[0] = 3;
        custom.Param[1] = 'dura';
        custom.Param[2] = 60000;
        custom.ParseParams();
        if (!CTJ_SkillKeeper::IsDevilSpiritBuff(&custom))
            return false;
        RefSkillByItemOptLevel* customGrant = new RefSkillByItemOptLevel;
        customGrant->SkillID = custom.ID;
        refs.m_mapItemOptLevel128[(static_cast<unsigned __int64>(otherRecord.RefItemID) << 32) | 2].push_back(customGrant);
        RefMagicOptByItemOptLevel* magic = new RefMagicOptByItemOptLevel;
        magic->MagicOptID = 81;
        refs.m_mapItemOptLevel134[(static_cast<unsigned __int64>(record.RefItemID) << 32) | 3].push_back(magic);
        CReferenceData::RefItemOptLevelVector magicRows;
        if (!refs.FindItemOptLevelRows134(5, record.RefItemID, magicRows) || magicRows.size() != 1
            || !refs.FindItemOptLevelRows134(5, otherRecord.RefItemID, magicRows) || !magicRows.empty())
            return false;
        Skill::sSkillActorData buffData = {};
        buffData.pSkill = &requirement;
        buffData.byHolder = Skill::SKILL_HOLDER_CASTER;
        Skill::sSkillActor buff;
        buff.pData = &buffData;
        if (player.FindEquippedDevilSpirit()) return false;
        if (Skill_CheckWeapon(&player, &requirement) != 0x300D) return false;
        player.avatar[4] = &ordinary;
        if (player.FindEquippedDevilSpirit()) return false;
        player.avatar[4] = NULL;
        player.avatar[0] = &otherSpirit;
        if (Skill_CheckWeapon(&player, &requirement) != 0x300D) return false;
        if (player.FindEquippedDevilSpirit(custom.ID) != &otherSpirit) return false;
        player.avatar[1] = &devil;
        if (player.FindEquippedDevilSpirit(requirement.ID) != &devil) return false;
        record.OptLevel = 6;
        if (player.FindEquippedDevilSpirit(requirement.ID)) return false;
        record.OptLevel = 5;
        player.avatar[0] = player.avatar[1] = NULL;
        for (int slot = 0; slot < 5; ++slot)
        {
            player.avatar[slot] = &devil;
            if (player.FindEquippedDevilSpirit() != &devil) return false;
            if (Skill_CheckWeapon(&player, &requirement) != 0) return false;
            buff.dwActive = 1;
            buff.ApplyCharParams(&player, TRUE);
            if (!buff.dwActive) return false;
            player.avatar[slot] = NULL;
        }
        player.avatar[0] = &devil;
        record.Data = 1;
        if (Skill_CheckWeapon(&player, &requirement) != 0x300D) return false;
        buff.dwActive = 1;
        buff.ApplyCharParams(&player, TRUE);
        if (buff.dwActive) return false;
        player.avatar[0] = NULL;
    }
    {
        RefObjChar reference;
        reference.Speed2 = 42;
        CInstanceCOS record;
        record.m_pRefObj = &reference;
        CGObjMob monster;
        monster.m_pRecord = &record;
        const WORD runSpeed = monster.GetRefRunSpeed();
        monster.m_pRecord = NULL;
        if (runSpeed != 42) return false;

        RefSkill skills[3] = {};
        RefAISkill conditions[3] = {};
        AI::CAISkill_Basic ai;
        for (int index = 0; index < 3; ++index)
            ai.AddSkill(&skills[index], &conditions[index]);
        if (ai.m_vecCond.size() != 3) return false;
        for (int index = 0; index < 3; ++index)
            if (ai.m_vecCond[index].m_pSkill != &skills[index]
                || ai.m_vecCond[index].m_pAISkill != &conditions[index]) return false;
    }
    {
        RefHiveRow reference = RefHiveRow();
        reference.SpawnSpeed = 5;
        reference.MaxIncrease = 100;
        AI::CAIHive hive;
        hive.m_pRef = &reference;
        AI::AI_HIVE_SLOT slot;
        hive.m_dwMaxCount = 0;
        hive.UpdateSpawnRate(100, &slot);
        hive.UpdateSpawnRate(100, &slot);
        if (slot.fSpawnRate != 0.0f) return false;
#ifdef _WIN64
        hive.m_dwMaxCount = static_cast<SIZE_T>(0xFFFFFFFFu) + 100;
        if (hive.m_dwMaxCount <= 0xFFFFFFFFu) return false;
        slot.dwSpawned = static_cast<SIZE_T>(0xFFFFFFFFu) + 2;
        hive.OnNestLeave(&slot);
        if (slot.dwSpawned != static_cast<SIZE_T>(0xFFFFFFFFu) + 1) return false;
        AI::CNest firstNest, secondNest;
        RefNestRow firstRef = RefNestRow(), secondRef = RefNestRow();
        firstRef.MaxTotalCount = 0xFFFFFFFFu;
        secondRef.MaxTotalCount = 100;
        firstNest.m_pRef = &firstRef;
        secondNest.m_pRef = &secondRef;
        hive.m_mapNest[1] = &firstNest;
        hive.m_mapNest[2] = &secondNest;
        const SIZE_T total = hive.GetNestMaxTotalCount();
        hive.m_mapNest.clear();
        if (total != static_cast<SIZE_T>(0xFFFFFFFFu) + 100) return false;
        hive.UpdateSpawnRate(100, &slot);
        if (slot.fSpawnRate != 0.0f) return false;
#endif
    }
    {
        GameplayTargetProbe inviter, applicant;
        inviter.m_pLifeState[0] = 1;
        applicant.m_pLifeState[0] = 1;
        inviter.m_pLifeState[4] = applicant.m_pLifeState[4] = 0;
        inviter.m_pLifeState[6] = applicant.m_pLifeState[6] = 0;
        CTrainingCamp firstCamp, secondCamp;
        CInstanceTrainingCamp firstRecord, secondRecord;
        firstRecord.ID = 101;
        secondRecord.ID = 202;
        firstCamp.m_pCamp = &firstRecord;
        secondCamp.m_pCamp = &secondRecord;
        inviter.m_pTrainingCamp = &firstCamp;
        applicant.m_pTrainingCamp = &firstCamp;
        const WORD same = applicant.CheckCampJoin(&inviter);
        applicant.m_pTrainingCamp = &secondCamp;
        const WORD different = applicant.CheckCampJoin(&inviter);
        inviter.m_pTrainingCamp = NULL;
        applicant.m_pTrainingCamp = NULL;
        firstCamp.m_pCamp = secondCamp.m_pCamp = NULL;
        if (same != 0x680F || different != 0x6812) return false;
    }
    {
        CRgnTerrain terrain(1);
        terrain.SetOnline(FALSE);
        if (terrain.GetBodyID() != 1 || terrain.m_dw0C) return false;
        terrain.SetOnline(TRUE);
        if (terrain.GetBodyID() != 1 || terrain.m_dw0C != TRUE) return false;
        RefRegionRow safeRegion;
        safeRegion.wRegionID = 23347;
        safeRegion.IsBattleField = 0;
        terrain.Initialize(&safeRegion, 1);
        CGObjMob mob;
        mob.m_pLifeState[0] = 1;
        mob.SetRegion(&terrain);
        if (mob.GetLifeState() != 1 || mob.m_pRegion != &terrain) return false;
        mob.m_pRegion = NULL;
    }
    {
        CInstanceTrainingCampMember record;
        record.HonorPoint = 65535;
        TrainingCampMember member;
        member.m_pRecord = &record;
        const int points = member.AddHonorPoint(500);
        member.m_pRecord = NULL;
        if (points != 66035 || record.HonorPoint != 66035) return false;
    }
    RefRegionRow region;
    region.wRegionID = 25000;
    RefTeleportRow point;
    point.pGenRegion = &region;
    point.GenPos_X = -35; point.GenPos_Y = 12; point.GenPos_Z = 200;
    point.GenWorldID = 7;
    WORD regionId = 0, worldId = 0;
    Vector3 position;
    reinterpret_cast<const AJ_POINT_RECORD*>(&point)->Get48(&position,&regionId,&worldId);
    if (regionId != 25000 || worldId != 7 || position.x != -35 || position.y != 12 || position.z != 200) return false;
    RefOptionalTeleport optional;
    optional.dwRegion = reinterpret_cast<DWORD_PTR>(&region);
    optional.Pos_X = static_cast<WORD>(static_cast<short>(-40));
    optional.Pos_Y = 15; optional.Pos_Z = 220; optional.WorldID = 8;
    optional.LevelMin = 20; optional.LevelMax = 0;
    if (optional.IsLevelInRange(19) || !optional.IsLevelInRange(20)) return false;
    optional.LevelMin = 0; optional.LevelMax = 80;
    if (!optional.IsLevelInRange(80) || optional.IsLevelInRange(81)) return false;
    optional.LevelMin = 20;
    if (optional.IsLevelInRange(19) || !optional.IsLevelInRange(50) || optional.IsLevelInRange(81)) return false;
    reinterpret_cast<const AJ_POINT_RECORD*>(&optional)->Get2C(&position,&regionId,&worldId);
    if (regionId != 25000 || worldId != 8 || position.x != -40 || position.y != 15 || position.z != 220) return false;
    const std::map<std::string, std::string> originalConfig = g_ServerGlobals.mapExtra;
    g_ServerGlobals.mapExtra.clear();
    g_ServerGlobals.mapExtra["ExpRatio"] = "400";
    g_ServerGlobals.mapExtra["ExpRatioParty"] = "450";
    g_ServerGlobals.mapExtra["DropItemRatio"] = "600";
    g_ServerGlobals.mapExtra["DropGoldAmountCoef"] = "700";
    GameConfig_LoadRates();
    const bool ratesMatch = g_fExpRatio == 4.0f && g_fExpRatio2 == 4.5f &&
                            g_fDropItemRatio == 6.0f && g_fDropGoldAmountCoef == 7.0f;
    g_ServerGlobals.mapExtra = originalConfig;
    if (!ratesMatch) return false;

    GameplayTargetProbe owner;
    GameplayTargetProbe target;
    owner.expectedTarget = &target;
    owner.m_SkillBlock.m_pOwner = &owner;
    if (owner.m_SkillBlock.IsAttackableTarget(&target) != 0 || !owner.checkedTarget)
        return false;

    RefSkill skill = {};
    skill.Basic_Code = "TEST_NATIVE_SKILL";
    skill.UI_SkillStudy_Desc = "preserved skill row";
    skill.Param[1] = 'reqi';
    skill.Param[2] = 6;
    skill.Param[3] = 1;
    skill.Param[4] = 'reqi';
    skill.Param[5] = 7;
    skill.Param[6] = 2;
    skill.Param[7] = 'setv';
    skill.Param[8] = 42;
    skill.Param[9] = 100;
    skill.Param[10] = 3;
    skill.Param[11] = 'ssou';
    skill.ParseParams();
    if (skill.ParamSlotsAt(SKILLPTR_reqi)[0] != reinterpret_cast<const DWORD*>(&skill.Param[2]) ||
        skill.ParamSlotsAt(SKILLPTR_reqi)[1] != reinterpret_cast<const DWORD*>(&skill.Param[5]) ||
        skill.ParamSlotsAt(SKILLPTR_setv)[0] != reinterpret_cast<const DWORD*>(&skill.Param[8]) ||
        skill.ParamSlotsAt(SKILLPTR_reqi)[2] != NULL ||
        skill.Basic_Code != "TEST_NATIVE_SKILL" || skill.UI_SkillStudy_Desc != "preserved skill row")
        return false;

    CGCharAutoCommandActor actor;
    if (actor.HandlerAt(AUTO_CMD_ATTACK) != &CGCharAutoCommandActor::HandleAttack ||
        actor.HandlerAt(AUTO_CMD_PICKUP) != &CGCharAutoCommandActor::HandlePickup ||
        actor.HandlerAt(AUTO_CMD_TRACE) != &CGCharAutoCommandActor::HandleTrace ||
        actor.HandlerAt(AUTO_CMD_SKILL) != &CGCharAutoCommandActor::HandleSkill ||
        actor.HandlerAt(AUTO_CMD_CANCEL_BUFF) != &CGCharAutoCommandActor::HandleCancelBuff ||
        actor.HandlerAt(6) != NULL)
        return false;

    _LogItem log;
    log.m_dwCharID = 17;
    log.m_dwRefItemID = 25;
    log.m_dwSerialLow = 0x89ABCDEF;
    log.m_dwSerialHigh = 0x01234567;
    log.m_dwGoldLow = 0x23456789;
    log.m_dwGoldHigh = 1;
    log.m_dwData = 9;
    for (int i = 0; i < 4; ++i)
        log.m_abyStorageOpFromTo[i] = static_cast<BYTE>(i + 1);
    log.m_strPos = "test position";
    log.m_strDesc = "test item";
    std::string query;
    log.MakeQuery(&query);
    return query == "{CALL _ADDLOGITEM (17,25,81985529216486895,9, 1,2,3,4, "
                    "'test position','test item', 4886718345)}";
}
