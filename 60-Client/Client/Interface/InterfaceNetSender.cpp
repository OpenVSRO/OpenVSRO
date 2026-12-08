#include "NavMesh_New/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other CIGIDObject users)
#include "CInterfaceNetSender.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "Client/Net/MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "Client/CGame.h"                              // BeginNetRequest / SendNetMessage
#include "CGInterface.h"                        // g_pCGInterface: the selection, the windows, the system messages
#include "Client/CTextStringManager.h"                 // g_TextStringManager
#include "Client/Object/CIGIDObject.h"                        // CIGIDObject::GetGidObject
#include "Client/Object/Character/CICharactor.h"                        // g_CICharactorRuntimeClass, GetRiderObject
#include "Client/Object/Character/CICUser.h"                            // g_CICUserRuntimeClass
#include "Client/Object/Character/CICPlayer.h"                          // g_pLocalPlayer
#include "Client/CGlobalDataManager.h"                 // g_GlobalDataManager.GetCharacterData
#include "Client/Data/CCharacterData.h"                // SCharacterRecord
#include "Client/Object/TypeID.h"                             // STypeID
#include "Client/Guild/CNIFGuildWnd.h"                       // the community window's hostile-guild tab
#include "Client/Skill/CIFDelayGaugeBoard.h"
#include "Client/Guild/CNIFHostileGuild.h"
#include "Client/Community/CNIFFriendWnd.h"                      // the friend request state
#include "Client/WorldMap/CNIFWorldMap.h"                       // the world map destination (reverse return)
#include "Client/Item/CIFStorageRoom.h"                     // the guild storage window
#include "Client/Party/SPartyMatchRegistration.h"
#include "Client/Community/SMentorRegPacket.h"
#include "Client/Alchemy/SAlchemyProcessSlot.h"
#include "Client/Util/StringConvert.h"                      // WideToLString
#include "Client/Util/TextUtil.h"                           // SanitizeQuotesAndSemicolon
#include "StringChecker/StringCheck.h"             // CStringCheck::IsAllowedName
#include "CNInterfaceResource.h"                // g_NInterfaceResource: the enchant window
#include "CNIFWnd.h"
#include "Client/Data/CCharacterDependentData.h"            // g_charDependentData: the party settings
#include "Client/Party/SPartyInfo.h"
#include "Client/Process/CPSMission.h"                         // g_pGameProcess (the teleport sets its state)
#include "CIFMainPopup.h"
#include "Client/Item/CIFInventory.h"
#include "Client/Item/CSOItem.h"                            // GetRefObjData
#include "SUIEventInfo.h"
#include "Client/Item/SItemOperation.h"                     // the item mall purchase (request 0x7034)
#include "Client/Guild/SGuildMember.h"
#include "Client/Data/CItemData.h"                     // SItemRecord
#include "Client/Data/CRefShopGroupData.h"
#include "Client/Object/Character/CICCos.h"                            // g_CICCosRuntimeClass, IsOwnerPartyMember
#include "Client/Object/Character/CICMonsterNPC.h"                      // g_CICMonsterNPCRuntimeClass
#include "Client/Skill/CIFSkill.h"                          // the learned skills (m_skillLists)
#include "Client/Skill/SkillCoolTimeManager.h"
#include "Client/Data/CSkillData.h"
#include "Client/Camera/CControler.h"                         // g_pControler: the mouse position
#include "Client/World/Navigation/CNavigationDeadreckon.h"
#include "Client/World/Navigation/NavPlaceMath.h"                       // MoveTowardPositionStepwise
#include "Landscape/MapEngine/SWorld.h"         // g_World (accessor 0x9EDD60 inlined)
#include <d3dx9math.h>                          // D3DXVec3Normalize
#include "Client/Object/CCObjAnimation.h"              // ScreenToWorldRay (0xA5ADE0)

// 0x00EECBF4: the sender (constructed by the static initializer 0xD74300).
CInterfaceNetSender g_InterfaceNetSender;

// 0x00EEB198 (CIF_NPCTalk.cpp): the fortress of the last fortress option (request type 32).
extern DWORD g_dwNpcTalkFortressId;


namespace
{
    // The requests of this file.
    enum
    {
        OPCODE_RESTART                  = 0x7005,
        OPCODE_RESTART_CANCEL           = 0x7006,
        OPCODE_REQUEST_7031             = 0x7031,
        OPCODE_REQUEST_704F             = 0x704F,
        OPCODE_TELEPORT                 = 0x705A,
        OPCODE_TELEPORT_CANCEL          = 0x705B,
        OPCODE_PARTY_CREATE             = 0x7060,
        OPCODE_PARTY_LEAVE              = 0x7061,
        OPCODE_PARTY_INVITE             = 0x7062,
        OPCODE_PARTY_BAN                = 0x7063,
        OPCODE_PARTY_MATCH_DELETE       = 0x706B,
        OPCODE_PARTY_MATCH_LIST         = 0x706C,
        OPCODE_PARTY_MATCH_JOIN         = 0x706D,
        OPCODE_ITEM_ACTION              = 0x7074,
        OPCODE_EXCHANGE_REQUEST         = 0x7081,
        OPCODE_EXCHANGE_LOCK            = 0x7082,
        OPCODE_EXCHANGE_AGREE           = 0x7083,
        OPCODE_EXCHANGE_CANCEL          = 0x7084,
        OPCODE_SKILL_LEARN              = 0x70A1,
        OPCODE_MASTERY_LEVEL_UP         = 0x70A2,
        OPCODE_HWAN_RELEASE             = 0x70A7,
        OPCODE_STALL_OPEN               = 0x70B1,
        OPCODE_STALL_CLOSE              = 0x70B2,
        OPCODE_STALL_VISIT              = 0x70B3,
        OPCODE_STALL_LEAVE              = 0x70B5,
        OPCODE_COS_CLEAN                = 0x70C6,
        OPCODE_NPC_70C7                 = 0x70C7,
        OPCODE_REQUEST_70CB             = 0x70CB,
        OPCODE_REQUEST_70D8             = 0x70D8,
        OPCODE_REQUEST_70D9             = 0x70D9,
        OPCODE_REQUEST_70DB             = 0x70DB,
        OPCODE_JOB_JOIN                 = 0x70E1,
        OPCODE_JOB_WITHDRAW             = 0x70E2,
        OPCODE_JOB_RANK                 = 0x70E4,
        OPCODE_JOB_OUTCOME              = 0x70E5,
        OPCODE_JOB_INFO_OLD             = 0x70E6,
        OPCODE_GUILD_CREATE             = 0x70F0,
        OPCODE_GUILD_DISBAND            = 0x70F1,
        OPCODE_GUILD_LEAVE              = 0x70F2,
        OPCODE_GUILD_INVITE             = 0x70F3,
        OPCODE_REQUEST_70FA             = 0x70FA,
        OPCODE_REQUEST_70FF             = 0x70FF,
        OPCODE_GUILD_MASTER_RELEASE     = 0x7103,
        OPCODE_GUILD_MASTER_LEAVE       = 0x7105,
        OPCODE_REQUEST_7116             = 0x7116,
        OPCODE_GUILD_NICKNAME           = 0x7256,
        OPCODE_REQUEST_7258             = 0x7258,
        OPCODE_REQUEST_725A             = 0x725A,
        OPCODE_REQUEST_7420             = 0x7420,
        OPCODE_MENTOR_MATCH_DELETE      = 0x747C,
        OPCODE_MENTOR_MATCH_LIST        = 0x747D,
        OPCODE_MENTOR_MATCH_JOIN        = 0x747E,
        OPCODE_PARTY_MATCH_JOIN_ANSWER  = 0x306E,
        OPCODE_PARTY_MATCH_JOIN_REPLY   = 0x347F,
        OPCODE_ANSWER_3080              = 0x3080,   // the answer of a request box {1, answer}
        OPCODE_FRIEND_REQUEST_REPLY     = 0x3303,
        OPCODE_GRANT_MAGIC_ATTRIBUTE    = 0x34A9,
        OPCODE_PARTY_MATCH_REGISTER     = 0x7069,
        OPCODE_PARTY_MATCH_UPDATE       = 0x706A,
        OPCODE_FORTRESS_RETURN          = 0x705D,
        OPCODE_JOB_ALIAS                = 0x70E3,
        OPCODE_GUILD_NOTICE             = 0x70F9,
        OPCODE_ALLIANCE_INVITE          = 0x70FB,
        OPCODE_ALLIANCE_LEAVE           = 0x70FC,
        OPCODE_ALLIANCE_EXPEL           = 0x70FD,
        OPCODE_GUILD_MASTER_RELEASE_VOTE = 0x7106,
        OPCODE_REQUEST_7107             = 0x7107,
        OPCODE_GUILD_WAR_REQUEST        = 0x7110,
        OPCODE_END_GUILD_WAR            = 0x7112,
        OPCODE_GUILD_WAR_COMP_ACCEPT    = 0x7113,
        OPCODE_GUILD_WAR_COMPENSATION   = 0x7114,
        OPCODE_ITEM_MALL_STOCK          = 0x7121,
        OPCODE_REINFORCE                = 0x7150,   // elixir
        OPCODE_REINFORCE_STONE          = 0x7151,   // attribute / magic stone
        OPCODE_ALCHEMY_PROCESS          = 0x7155,   // decomposition / manufacturing
        OPCODE_DISMANTLE                = 0x7157,
        OPCODE_REVERSE_RETURN           = 0x715F,
        OPCODE_ITEM_STATE               = 0x7160,
        OPCODE_SOCKET                   = 0x716A,
        OPCODE_SKILL_WITHDRAW           = 0x7202,
        OPCODE_MASTERY_WITHDRAW         = 0x7203,
        OPCODE_GUILD_STORAGE_OPEN       = 0x7250,
        OPCODE_GUILD_STORAGE_CLOSE      = 0x7251,
        OPCODE_GUILD_STORAGE_CONTENTS   = 0x7252,
        OPCODE_FRIEND_REQUEST           = 0x7302,
        OPCODE_DELETE_FRIEND            = 0x7304,
        OPCODE_LETTER_READ              = 0x7308,
        OPCODE_LETTER_DELETE            = 0x730A,
        OPCODE_LETTER_LIST              = 0x730B,
        OPCODE_CHAT_BLOCK               = 0x730D,
        OPCODE_STALL_NETWORK_SEARCH     = 0x7461,
        OPCODE_STALL_NETWORK_CANCEL     = 0x7462,
        OPCODE_STALL_NETWORK_BUY        = 0x7463,
        OPCODE_TC_OPEN                  = 0x7470,
        OPCODE_TC_DISSOLVE              = 0x7471,
        OPCODE_TC_PROPOSAL              = 0x7472,
        OPCODE_TC_BAN                   = 0x7473,
        OPCODE_TC_LEAVE                 = 0x7474,
        OPCODE_TC_GRADUATE              = 0x7475,
        OPCODE_TC_FORCE_GRADUATION      = 0x7476,
        OPCODE_TC_NOTICE                = 0x7477,
        OPCODE_TC_RANKING               = 0x7478,
        OPCODE_MENTOR_MATCH_REGISTER    = 0x747A,
        OPCODE_MENTOR_MATCH_UPDATE      = 0x747B,
        OPCODE_REQUEST_74D4             = 0x74D4,
        OPCODE_REPUTATION_74DF          = 0x74DF,
        OPCODE_SHRINE_STATE             = 0x74E0,
        OPCODE_GUILD_GP_HISTORY         = 0x7501,
        OPCODE_OPEN_MARKET_CLOSE        = 0x7507,
        OPCODE_OPEN_MARKET_BUY          = 0x750A,
        OPCODE_OPEN_MARKET_SEARCH       = 0x750C,
        OPCODE_QUEST_REWARD_SELECTION   = 0x7515,
        OPCODE_FREE_PVP_CAPE            = 0x7516,
        OPCODE_PARTY_SUMMON_BY_NPC      = 0x7519,
        OPCODE_PARTY_SUMMON             = 0x751A,
        OPCODE_PARTY_SUMMON_REPLY       = 0x751C,
        OPCODE_DUNGEON_EXIT             = 0x751D,
    };

    const BYTE INVENTORY_SLOT_OFFSET    = 13;       // the inventory slots go out + 13 (after the equipment)
    const BYTE ANSWER_KIND_REQUEST      = 1;        // OPCODE_ANSWER_3080
    const BYTE ALCHEMY_START            = 2;        // the process requests: 2 start, 1 cancel
    const BYTE ALCHEMY_CANCEL           = 1;
    const BYTE PROCESS_DECOMPOSITION    = 1;
    const BYTE PROCESS_MANUFACTURING    = 2;
    const int  DECOMPOSITION_SLOTS      = 9;        // CIFAlchemyProcess's slot entries
    const int  MANUFACTURING_SLOTS      = 5;
    const BYTE STONE_KIND_ATTRIBUTE     = 1;        // sent as 4
    const BYTE STONE_KIND_MAGIC         = 2;        // sent as 5
    const BYTE STONE_REQUEST_ATTRIBUTE  = 4;
    const BYTE STONE_REQUEST_MAGIC      = 5;
    const BYTE REVERSE_RETURN_WORLD_MAP = 7;        // also sends the world map destination
    const BYTE SOCKET_CANCEL            = 1;
    const BYTE SOCKET_INSERT            = 2;
    const BYTE SOCKET_CREATE            = 3;
    const BYTE SOCKET_REMOVE            = 4;
    const BYTE SOCKET_STEP_CREATE       = 8;
    const BYTE SOCKET_STEP_INSERT       = 9;
    const BYTE SOCKET_STEP_REMOVE       = 10;
    const int  WND_GUILD_STORAGE        = 145;      // CGInterface window id (CIFStorageRoom)
    const int  ASSERT_LINE_TC_PROPOSAL  = 2614;
    const int  ASSERT_LINE_PARTY_INVITE = 755;
    const BYTE ANSWER_ACCEPT            = 1;        // OPCODE_ANSWER_3080 {kind 1, 1}
    const BYTE ANSWER_REFUSE            = 2;        // {2, the refusal text}
    const WORD TEXT_PARTY_INVITE_REFUSED  = 0x2C0C;
    const WORD TEXT_PARTY_INVITE2_REFUSED = 0x2C17;
    const int  TEXT_EXCHANGE_WHILE_ENCHANT  = 21529;
    const int  TEXT_EXCHANGE_WHILE_COOLDOWN = 6196;
    const int  TEXT_STALL_WHILE_ENCHANT     = 21526;
    const int  TEXT_GUILD_NAME_INVALID      = 19481;
    const DWORD SYSTEM_TEXT_COLOR       = 0xFFDBC99B;
    const BYTE ITEM_ACTION_KIND         = 1;        // OPCODE_ITEM_ACTION {1, 5, ...}
    const BYTE ITEM_ACTION_SILKMALL_CANCEL = 5;
    const BYTE TELEPORT_MODE_TARGET     = 2;        // also sends the target id
    const BYTE TELEPORT_MODE_REVERSE_PORTAL = 5;    // also sends the target as a byte
    const DWORD NIF_ENCHANT             = 168;      // CNInterfaceResource id (inlined 0x799580)
    const int  CONTROL_DELAY_GAUGE_BOARD = 40;      // CGInterface window id (inlined 0x7994D0)
    const char kszSourceFile[]          = "D:\\vss-od\\Silkroad\\Client\\client\\InterfaceNetSender.cpp";

    // The message of a request: built in write mode, switched to read mode for the send (the mode switches
    // are inlined around every sender of the original).
    void Send(CMsgStreamBuffer& msg)
    {
        msg.BeginRead();
        SendNetMessage(&msg);
    }

    // A request with no body.
    void SendEmpty(WORD wOpcode)
    {
        if ( !BeginNetRequest(wOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(wOpcode);
        msg.BeginWrite();
        Send(msg);
    }

    // A request with one value.
    template <class T>
    void SendValue(WORD wOpcode, const T& value)
    {
        if ( !BeginNetRequest(wOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(wOpcode);
        msg.BeginWrite();
        msg << value;
        Send(msg);
    }

    // A request {DWORD, DWORD, BYTE}.
    void SendTwoDwordsAndByte(WORD wOpcode, DWORD dwArg1, DWORD dwArg2, BYTE byArg3)
    {
        if ( !BeginNetRequest(wOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(wOpcode);
        msg.BeginWrite();
        msg << dwArg1 << dwArg2 << byArg3;
        Send(msg);
    }

    // The invitation box answers: accept {1, 1} / refuse {2, the refusal text id}.
    void SendAnswerAccept()
    {
        if ( !BeginNetRequest(OPCODE_ANSWER_3080, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_ANSWER_3080);
        msg.BeginWrite();
        msg << ANSWER_KIND_REQUEST << ANSWER_ACCEPT;
        Send(msg);
    }
    void SendAnswerRefuse(WORD wTextId)
    {
        if ( !BeginNetRequest(OPCODE_ANSWER_3080, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_ANSWER_3080);
        msg.BeginWrite();
        msg << ANSWER_REFUSE << wTextId;
        Send(msg);
    }

    // The invitation target: a character itself, a pet (a COS record) its rider. false when a pet has
    // no rider or the target is neither; nAssertLine (0: none) asserts a missing character record.
    bool ResolvePetOwner(CIGIDObject* pTarget, DWORD* pdwTargetId, int nAssertLine)
    {
        if ( pTarget->IsKindOf(&g_CICUserRuntimeClass) )
            return true;
        const DWORD dwRefObjId = pTarget->m_dwRefObjId;
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwRefObjId);
        if ( nAssertLine && !pRecord && !BSAssertDialog(nAssertLine, kszSourceFile, "Char Ref:%d", dwRefObjId) )
            __debugbreak();
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_1_2_3() )
            return false;
        CICharactor* pCharactor = static_cast<CICharactor*>(pTarget);
        if ( !pCharactor->GetRiderObject() )
            return false;
        *pdwTargetId = pCharactor->GetRiderObject()->m_dwGID;
        return true;
    }

    // The "<name> ..." pending line of an invitation (channel 4).
    void ShowProposalPending(DWORD dwTargetId, const wchar_t* pszTextKey)
    {
        CIGIDObject* pInvited = CIGIDObject::GetGidObject(dwTargetId);
        g_pCGInterface->ShowSystemMessageFormat(4, g_TextStringManager.GetText(pszTextKey)->c_str(),
                                                pInvited->m_strName.c_str());
    }

    // The slots of *pSlots + 13, each one byte (the count is written by the caller).
    void WriteInventorySlots(CMsgStreamBuffer& msg, const LVector<BYTE>::Type& slots)
    {
        for ( LVector<BYTE>::Type::const_iterator it = slots.begin(); it != slots.end(); ++it )
        {
            const BYTE bySlot = (BYTE)(*it + INVENTORY_SLOT_OFFSET);
            msg << bySlot;
        }
    }

    // The hostile-guild tab of the community window (the guild war requests set its +0x78C flag).
    CNIFHostileGuild* HostileGuildTab()
    {
        return static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd())->GetHostileGuildWnd();
    }

    // A narrow text with a 16-bit length (CMsgStreamBuffer::operator<< of an LString copy; the
    // original copies the converted text into a second LString first).
    void WriteNarrow(CMsgStreamBuffer& msg, const LWString& strText)
    {
        LString strNarrow = WideToLString(strText);
        LString strCopy(strNarrow.c_str());
        msg << strCopy;
    }
}

// 0x81B710
CInterfaceNetSender::CInterfaceNetSender()
{
}

// 0x81B730
CInterfaceNetSender::~CInterfaceNetSender()
{
}

// 0x81C5B0
void CInterfaceNetSender::SendSilkMallItemCancel(DWORD dwSlot, DWORD dwArg)
{
    if ( !BeginNetRequest(OPCODE_ITEM_ACTION, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ITEM_ACTION);
    msg.BeginWrite();
    const BYTE byEnd = 0;
    msg << ITEM_ACTION_KIND << ITEM_ACTION_SILKMALL_CANCEL << dwSlot;
    if ( dwArg )
        msg << dwArg;
    msg << byEnd;
    Send(msg);
}

// 0x81C6D0
void CInterfaceNetSender::SendPartyCreateRequest(DWORD dwTargetId)
{
    if ( !dwTargetId )
        dwTargetId = g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget->IsKindOf(&g_CICharactorRuntimeClass) || pTarget == g_pLocalPlayer )
        return;
    if ( !ResolvePetOwner(pTarget, &dwTargetId, 0) )
        return;
    g_pCGInterface->m_by509 = 1;   // inline setter 0x777BD0
    ShowProposalPending(dwTargetId, L"UIIT_STT_PARTY_PROPOSAL_PENDING");

    // The party settings of the new party (SPartyInfo dw00 / dw04 / dw08 as bits 0 / 1 / 2).
    SPartyInfo* pParty = g_charDependentData.GetParty();
    BYTE bySettings = pParty->dw00 != 0;
    if ( pParty->dw04 )
        bySettings |= 2;
    if ( pParty->dw08 )
        bySettings |= 4;
    if ( !BeginNetRequest(OPCODE_PARTY_CREATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_CREATE);
    msg.BeginWrite();
    msg << dwTargetId << bySettings;
    Send(msg);
}

// 0x81C8F0
void CInterfaceNetSender::SendPartyInviteRequest(DWORD dwTargetId)
{
    if ( !dwTargetId )
        dwTargetId = g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( pTarget == g_pLocalPlayer || !pTarget->IsKindOf(&g_CICharactorRuntimeClass) )
        return;
    if ( !ResolvePetOwner(pTarget, &dwTargetId, ASSERT_LINE_PARTY_INVITE) )
        return;
    g_pCGInterface->m_by509 = 1;
    ShowProposalPending(dwTargetId, L"UIIT_STT_PARTY_PROPOSAL_PENDING");
    SendValue(OPCODE_PARTY_INVITE, dwTargetId);
}

// 0x81CAD0
void CInterfaceNetSender::SendPartyLeaveRequest()
{
    SendEmpty(OPCODE_PARTY_LEAVE);
}

// 0x81CB70
void CInterfaceNetSender::SendPartyBanRequest(DWORD dwPlayerId)
{
    SendValue(OPCODE_PARTY_BAN, dwPlayerId);
}

// 0x81CC30
void CInterfaceNetSender::SendPartyInviteAccept()
{
    SendAnswerAccept();
}

// 0x81CD20
void CInterfaceNetSender::SendPartyInviteRefuse()
{
    SendAnswerRefuse(TEXT_PARTY_INVITE_REFUSED);
}

// 0x81CE00
void CInterfaceNetSender::SendPartyInvite2Accept()
{
    SendAnswerAccept();
}

// 0x81CEF0
void CInterfaceNetSender::SendPartyInvite2Refuse()
{
    SendAnswerRefuse(TEXT_PARTY_INVITE2_REFUSED);
}

// 0x81CFD0
void CInterfaceNetSender::SendPartyMatchDelete(DWORD dwRegId)
{
    SendValue(OPCODE_PARTY_MATCH_DELETE, dwRegId);
}

// 0x81D090
void CInterfaceNetSender::SendPartyMatchListRequest(BYTE byPage)
{
    SendValue(OPCODE_PARTY_MATCH_LIST, byPage);
}

// 0x81D150
void CInterfaceNetSender::SendPartyMatchJoinRequest(DWORD dwRegId)
{
    SendValue(OPCODE_PARTY_MATCH_JOIN, dwRegId);
}

// 0x81D210
void CInterfaceNetSender::SendPartyMatchJoinAnswer(DWORD dwRequestA, DWORD dwRequestB, BYTE byAnswer)
{
    SendTwoDwordsAndByte(OPCODE_PARTY_MATCH_JOIN_ANSWER, dwRequestA, dwRequestB, byAnswer);
}

// 0x81D2F0
void CInterfaceNetSender::SendMentorMatchDelete(DWORD dwRegId)
{
    SendValue(OPCODE_MENTOR_MATCH_DELETE, dwRegId);
}

// 0x81D3B0
void CInterfaceNetSender::SendMentorMatchListRequest(BYTE byPage)
{
    SendValue(OPCODE_MENTOR_MATCH_LIST, byPage);
}

// 0x81D470
void CInterfaceNetSender::SendMentorMatchJoinRequest(DWORD dwRegId)
{
    SendValue(OPCODE_MENTOR_MATCH_JOIN, dwRegId);
}

// 0x81D530
void CInterfaceNetSender::SendPartyMatchJoinReply(DWORD dwRequestA, DWORD dwRequestB, BYTE bAccept)
{
    SendTwoDwordsAndByte(OPCODE_PARTY_MATCH_JOIN_REPLY, dwRequestA, dwRequestB, bAccept);
}

// 0x81D610
void CInterfaceNetSender::SendRequest7031(DWORD dwArg1, DWORD dwArg2, BYTE byArg3)
{
    SendTwoDwordsAndByte(OPCODE_REQUEST_7031, dwArg1, dwArg2, byArg3);
}

// 0x81D6F0
void CInterfaceNetSender::SendRequest725A()
{
    SendEmpty(OPCODE_REQUEST_725A);
}

// 0x81D790
void CInterfaceNetSender::SendExchangeRequest(DWORD dwArg)
{
    CNIFWnd* pEnchant = g_NInterfaceResource.GetInterface(NIF_ENCHANT);   // inlined 0x799580
    if ( pEnchant && pEnchant->IsVisible() )
    {
        g_pCGInterface->ShowSystemMessage(18, TEXT_EXCHANGE_WHILE_ENCHANT, SYSTEM_TEXT_COLOR, 0, 1);
        return;
    }
    if ( g_pLocalPlayer->GetEquipCooldownSeconds() )
    {
        g_pCGInterface->ShowSystemMessage(1, TEXT_EXCHANGE_WHILE_COOLDOWN, SYSTEM_TEXT_COLOR, 0, 1);
        return;
    }
    const DWORD dwTargetId = dwArg ? dwArg : g_pCGInterface->GetSelectedObjectId();
    if ( g_pCGInterface->m_by508 || g_pCGInterface->m_by7B4 )   // inline 0x777D70 / 0x7992E0
        return;
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( pTarget == g_pLocalPlayer || !pTarget->IsKindOf(&g_CICUserRuntimeClass) )
        return;
    g_pCGInterface->m_by509 = 1;
    g_pCGInterface->ShowSystemMessageFormat(5, g_TextStringManager.GetText(L"UIIT_MSG_DEAL_ASKING")->c_str(),
                                            pTarget->m_strName.c_str());
    SendValue(OPCODE_EXCHANGE_REQUEST, dwTargetId);
}

// 0x81D9A0
void CInterfaceNetSender::SendExchangeLock()
{
    SendEmpty(OPCODE_EXCHANGE_LOCK);
}

// 0x81DA40
void CInterfaceNetSender::SendExchangeAgree()
{
    SendEmpty(OPCODE_EXCHANGE_AGREE);
}

// 0x81DAE0
void CInterfaceNetSender::SendExchangeCancel()
{
    SendEmpty(OPCODE_EXCHANGE_CANCEL);
}

// 0x81DB80
void CInterfaceNetSender::SendExchangeAnswer(BYTE byAnswer)
{
    if ( !BeginNetRequest(OPCODE_ANSWER_3080, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ANSWER_3080);
    msg.BeginWrite();
    msg << ANSWER_KIND_REQUEST << byAnswer;
    Send(msg);
}

// 0x81DC60
void CInterfaceNetSender::SendSkillLearn(DWORD dwSkillId)
{
    SendValue(OPCODE_SKILL_LEARN, dwSkillId);
}

// 0x81DD20
void CInterfaceNetSender::SendMasteryLevelUp(DWORD dwMasteryId, BYTE byLevels)
{
    if ( !BeginNetRequest(OPCODE_MASTERY_LEVEL_UP, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MASTERY_LEVEL_UP);
    msg.BeginWrite();
    msg << dwMasteryId << byLevels;
    Send(msg);
}

// 0x81DDF0
void CInterfaceNetSender::SendTeleportRequest(DWORD dwNpcId, DWORD dwTarget, int nMode)
{
    BYTE byMode = (BYTE)nMode;
    BSDebugOutput("TELEPORTGATE -> Type(%d), Target(%d)", byMode, (BYTE)dwTarget);
    g_pGameProcess->SetState(CPSMission::STATE_IN_WORLD);   // inline setter 0x84AB10
    if ( !BeginNetRequest(OPCODE_TELEPORT, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TELEPORT);
    msg.BeginWrite();
    msg << dwNpcId << byMode;
    if ( byMode == TELEPORT_MODE_TARGET )
        msg << dwTarget;
    else if ( byMode == TELEPORT_MODE_REVERSE_PORTAL )
        msg << (BYTE)dwTarget;
    Send(msg);
}

// 0x81DF20
void CInterfaceNetSender::SendStallOpen(const LWString* pTitle)
{
    CNIFWnd* pEnchant = g_NInterfaceResource.GetInterface(NIF_ENCHANT);   // inlined 0x799580
    if ( pEnchant && pEnchant->IsVisible() )
    {
        g_pCGInterface->ShowSystemMessage(18, TEXT_STALL_WHILE_ENCHANT, SYSTEM_TEXT_COLOR, 0, 1);
        return;
    }
    if ( !BeginNetRequest(OPCODE_STALL_OPEN, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_STALL_OPEN);
    msg.BeginWrite();
    LString strTitle;
    WideToMulti(pTitle->c_str(), &strTitle);
    msg.WriteString(strTitle.c_str());
    Send(msg);
}

// 0x81E0D0
void CInterfaceNetSender::SendStallClose()
{
    SendEmpty(OPCODE_STALL_CLOSE);
}

// 0x81E170
void CInterfaceNetSender::SendOp70B3(DWORD dwTargetId)
{
    SendValue(OPCODE_STALL_VISIT, dwTargetId ? dwTargetId : g_pCGInterface->GetSelectedObjectId());
}

// 0x81E250
void CInterfaceNetSender::SendStallLeave()
{
    SendEmpty(OPCODE_STALL_LEAVE);
}

// 0x81E690
void CInterfaceNetSender::SendHwanRelease(BYTE byArg)
{
    SendValue(OPCODE_HWAN_RELEASE, byArg);
}

// 0x81E750
void CInterfaceNetSender::SendRequest704F(BYTE byArg)
{
    SendValue(OPCODE_REQUEST_704F, byArg);
}

// 0x81E810
void CInterfaceNetSender::SendCosClean(DWORD dwCosId)
{
    SendValue(OPCODE_COS_CLEAN, dwCosId);
}

// 0x81E8D0
void CInterfaceNetSender::SendRequest7116(DWORD dwArg)
{
    SendValue(OPCODE_REQUEST_7116, dwArg);
}

// 0x81E990
void CInterfaceNetSender::SendNpcRequest70C7()
{
    if ( !BeginNetRequest(OPCODE_NPC_70C7, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_NPC_70C7);
    msg.BeginWrite();
    const BYTE byKind = 3;
    msg << g_pCGInterface->m_dwTalkNpcId << byKind;   // inline 0x778B80
    Send(msg);
}

// 0x81EA70
void CInterfaceNetSender::SendRequest7420(DWORD dwArg1, BYTE byArg2, DWORD dwArg3)
{
    if ( !BeginNetRequest(OPCODE_REQUEST_7420, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REQUEST_7420);
    msg.BeginWrite();
    msg << dwArg1 << byArg2 << dwArg3;
    Send(msg);
}

// 0x81EB50
void CInterfaceNetSender::SendRequest70CB(DWORD dwArg, BYTE byKind)
{
    if ( !BeginNetRequest(OPCODE_REQUEST_70CB, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REQUEST_70CB);
    msg.BeginWrite();
    msg << byKind << dwArg;
    Send(msg);
}

// 0x81EC20
void CInterfaceNetSender::SendRequest70D8(DWORD dwArg)
{
    SendValue(OPCODE_REQUEST_70D8, dwArg);
}

// 0x81ECE0
void CInterfaceNetSender::SendRequest70D9(DWORD dwArg)
{
    SendValue(OPCODE_REQUEST_70D9, dwArg);
}

// 0x81EE60
void CInterfaceNetSender::SendCastingCancel(BYTE byKind, DWORD dwArg)
{
    switch ( byKind )
    {
    case 0:
        BSDebugOutput("Teleport Casting Cancel");
        SendEmpty(OPCODE_TELEPORT_CANCEL);
        break;
    case 1:
        SendValue(OPCODE_REQUEST_70DB, dwArg);
        break;
    case 2:
        SendEmpty(OPCODE_TELEPORT_CANCEL);
        break;
    case 4:
        SendSilkMallItemCancel(static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true))->GetDelayState(), 0);
        break;
    }
}

// 0x81F030
void CInterfaceNetSender::SendRestartRequest(BYTE byType)
{
    BSDebugOutput("Restart Request : Type(%d)", byType);
    SendValue(OPCODE_RESTART, byType);
}

// 0x81F100
void CInterfaceNetSender::SendRestartCancel()
{
    SendEmpty(OPCODE_RESTART_CANCEL);
}

// 0x81F1A0
void CInterfaceNetSender::SendJobJoin(DWORD dwNpcId, BYTE byJobType)
{
    if ( !BeginNetRequest(OPCODE_JOB_JOIN, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_JOB_JOIN);
    msg.BeginWrite();
    msg << dwNpcId << byJobType;
    Send(msg);
}

// 0x81F270
void CInterfaceNetSender::SendJobWithdraw(DWORD dwNpcId)
{
    SendValue(OPCODE_JOB_WITHDRAW, dwNpcId);
}

// 0x81F330
void CInterfaceNetSender::SendJobRankRequest(DWORD dwNpcId, BYTE byJobType, int bContribution)
{
    if ( !BeginNetRequest(OPCODE_JOB_RANK, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_JOB_RANK);
    msg.BeginWrite();
    msg << dwNpcId << byJobType << (BYTE)bContribution;
    Send(msg);
}

// 0x81F410
void CInterfaceNetSender::SendJobOutcomeRequest(DWORD dwNpcId, int nKind)
{
    if ( !BeginNetRequest(OPCODE_JOB_OUTCOME, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_JOB_OUTCOME);
    msg.BeginWrite();
    msg << dwNpcId << (BYTE)nKind;
    Send(msg);
}

// 0x81F4E0
void CInterfaceNetSender::SendJobInfoOldRequest(DWORD dwNpcId)
{
    SendValue(OPCODE_JOB_INFO_OLD, dwNpcId);
}

// 0x81F5A0
void CInterfaceNetSender::SendGuildCreate(LWString* pName)
{
    if ( !g_Game.m_pStringCheck->IsAllowedName(*pName) )   // 0x4F9C90 (inline)
    {
        g_pCGInterface->ShowSystemMessage(16, TEXT_GUILD_NAME_INVALID, SYSTEM_TEXT_COLOR, 0, 1);
        return;
    }
    if ( !BeginNetRequest(OPCODE_GUILD_CREATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_CREATE);
    msg.BeginWrite();
    msg << g_pCGInterface->GetSelectedObjectId();
    msg.WriteString(WideToLString(*pName).c_str());
    Send(msg);
}

// 0x81F710
void CInterfaceNetSender::SendGuildDisband()
{
    SendValue(OPCODE_GUILD_DISBAND, g_pCGInterface->GetSelectedObjectId());
}

// 0x81F7D0
void CInterfaceNetSender::SendGuildLeave()
{
    SendValue(OPCODE_GUILD_LEAVE, g_pCGInterface->GetSelectedObjectId());
}

// 0x81F890
void CInterfaceNetSender::SendGuildNicknameGrant(DWORD dwMemberId, LWString* pName)
{
    if ( !BeginNetRequest(OPCODE_GUILD_NICKNAME, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_NICKNAME);
    msg.BeginWrite();
    const LString strName = WideToLString(*pName);
    msg << dwMemberId;
    msg.WriteString(strName.c_str());
    Send(msg);
}

// 0x81F9E0
void CInterfaceNetSender::SendRequest70FF(DWORD dwArg1, BYTE byArg2)
{
    if ( !BeginNetRequest(OPCODE_REQUEST_70FF, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REQUEST_70FF);
    msg.BeginWrite();
    msg << dwArg1 << byArg2;
    Send(msg);
}

// 0x81FAB0
void CInterfaceNetSender::SendRequest7258(DWORD dwArg)
{
    SendValue(OPCODE_REQUEST_7258, dwArg);
}

// 0x81FB70
void CInterfaceNetSender::SendGuildInvite(DWORD dwTargetId)
{
    if ( !dwTargetId )
        dwTargetId = g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget || pTarget == g_pLocalPlayer )
        return;
    if ( !pTarget->IsKindOf(&g_CICUserRuntimeClass) )
    {
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pTarget->m_dwRefObjId);
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_1_2_3() )
            return;
        CICharactor* pCharactor = static_cast<CICharactor*>(pTarget);
        if ( !pCharactor->GetRiderObject() )
            return;
        dwTargetId = pCharactor->GetRiderObject()->m_dwGID;
    }
    g_pCGInterface->m_by509 = 1;
    SendValue(OPCODE_GUILD_INVITE, dwTargetId);
}

// 0x81FDC0
void CInterfaceNetSender::SendRequest70FA()
{
    SendValue(OPCODE_REQUEST_70FA, g_pCGInterface->GetSelectedObjectId());
}

// 0x81FE80
void CInterfaceNetSender::SendGuildMasterRelease(DWORD dwNpcId, DWORD dwMasterId)
{
    if ( !BeginNetRequest(OPCODE_GUILD_MASTER_RELEASE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_MASTER_RELEASE);
    msg.BeginWrite();
    msg << dwNpcId << dwMasterId;
    Send(msg);
}

// 0x81FF50
void CInterfaceNetSender::SendGuildMasterLeave(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_MASTER_LEAVE, dwNpcId);
}

// 0x820010
void CInterfaceNetSender::SendGuildMasterReleaseVote(DWORD dwVoteId)
{
    SendValue(OPCODE_GUILD_MASTER_RELEASE_VOTE, dwVoteId);
}

// 0x8200D0
void CInterfaceNetSender::SendRequest7107(DWORD dwArg1, DWORD dwArg2, BYTE byArg3)
{
    if ( !BeginNetRequest(OPCODE_REQUEST_7107, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REQUEST_7107);
    msg.BeginWrite();
    msg << dwArg1 << dwArg2 << byArg3;
    Send(msg);
}

// 0x8201B0
void CInterfaceNetSender::SendAllianceInvite()
{
    DWORD dwTargetId = g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget || pTarget == g_pLocalPlayer )
        return;
    if ( !pTarget->IsKindOf(&g_CICUserRuntimeClass) )
    {
        // A pet: its owner (a COS record with a rider).
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pTarget->m_dwRefObjId);
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_1_2_3() )
            return;
        CICharactor* pCharactor = static_cast<CICharactor*>(pTarget);
        if ( !pCharactor->GetRiderObject() )
            return;
        dwTargetId = pCharactor->GetRiderObject()->m_dwGID;
    }
    SendValue(OPCODE_ALLIANCE_INVITE, dwTargetId);
}

// 0x8202F0
void CInterfaceNetSender::SendAllianceLeave()
{
    SendEmpty(OPCODE_ALLIANCE_LEAVE);
}

// 0x820390
void CInterfaceNetSender::SendAllianceExpel(DWORD dwGuildId)
{
    SendValue(OPCODE_ALLIANCE_EXPEL, dwGuildId);
}

// 0x820450
void CInterfaceNetSender::SendGuildWarResponse(DWORD /*dwOverlappedJobId*/, DWORD /*dwSenderJid*/, BYTE bAccept)
{
    if ( BeginNetRequest(OPCODE_ANSWER_3080, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_ANSWER_3080);
        msg.BeginWrite();
        msg << ANSWER_KIND_REQUEST << bAccept;
        Send(msg);
    }
    HostileGuildTab()->m_by78C = 1;   // setter 0x5BBF60
}

// 0x820540
void CInterfaceNetSender::SendEndGuildWar(DWORD dwWarId)
{
    SendValue(OPCODE_END_GUILD_WAR, dwWarId);
}

// 0x820600
void CInterfaceNetSender::SendGuildWarCompensation(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_WAR_COMPENSATION, dwNpcId);
}

// 0x8206C0
void CInterfaceNetSender::SendGuildGPHistoryRequest(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_GP_HISTORY, dwNpcId);
}

// 0x820780
void CInterfaceNetSender::SendGuildWarCompensationAccept(DWORD dwNpcId)
{
    SendValue(OPCODE_GUILD_WAR_COMP_ACCEPT, dwNpcId);
}

// 0x820840
void CInterfaceNetSender::SendOp7250Or7251(DWORD dwValue, int nOpen)
{
    SendValue((WORD)((BYTE)nOpen ? OPCODE_GUILD_STORAGE_OPEN : OPCODE_GUILD_STORAGE_CLOSE), dwValue);
}

// 0x820980
void CInterfaceNetSender::SendOp7252()
{
    CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(
        g_pCGInterface->m_windows.FindValueByKey(WND_GUILD_STORAGE, true));   // inlined 0x799640
    if ( !BeginNetRequest(OPCODE_GUILD_STORAGE_CONTENTS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_STORAGE_CONTENTS);
    msg.BeginWrite();
    msg << pStorage->m_dwStorageNpcId;
    Send(msg);
}

// 0x820A60
void CInterfaceNetSender::SendDeleteFriend(DWORD dwFriendId)
{
    SendValue(OPCODE_DELETE_FRIEND, dwFriendId);
}

// 0x820B20
void CInterfaceNetSender::SendFriendRequestReply(DWORD dwRequestA, DWORD dwRequestB, BYTE bAccept)
{
    if ( BeginNetRequest(OPCODE_FRIEND_REQUEST_REPLY, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_FRIEND_REQUEST_REPLY);
        msg.BeginWrite();
        msg << dwRequestA << dwRequestB << bAccept;
        Send(msg);
    }
    static_cast<CNIFFriendWnd*>(g_pCGInterface->FindWnd177Child646())->m_byRequestState = 0;   // 0x5A6300
}

// 0x820C10
void CInterfaceNetSender::SendLetterListRequest()
{
    SendEmpty(OPCODE_LETTER_LIST);
}

// 0x820CB0
void CInterfaceNetSender::SendLetterRead(BYTE byIndex)
{
    SendValue(OPCODE_LETTER_READ, byIndex);
}

// 0x820D70
void CInterfaceNetSender::SendLetterDelete(BYTE byIndex)
{
    SendValue(OPCODE_LETTER_DELETE, byIndex);
}

// 0x820E30
void CInterfaceNetSender::SendSkillWithdraw(DWORD dwScrollItemId, DWORD dwSkillId, BYTE byNewLevel)
{
    if ( !BeginNetRequest(OPCODE_SKILL_WITHDRAW, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SKILL_WITHDRAW);
    msg.BeginWrite();
    msg << dwScrollItemId << dwSkillId << byNewLevel;
    Send(msg);
}

// 0x820F10
void CInterfaceNetSender::SendMasteryWithdraw(DWORD dwScrollItemId, DWORD dwMasteryId, BYTE byNewLevel)
{
    if ( !BeginNetRequest(OPCODE_MASTERY_WITHDRAW, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MASTERY_WITHDRAW);
    msg.BeginWrite();
    msg << dwScrollItemId << dwMasteryId << byNewLevel;
    Send(msg);
}

// 0x820FF0
void CInterfaceNetSender::SendAlchemySlotPair(BYTE byCount, BYTE bySlotA, BYTE bySlotB)
{
    if ( !BeginNetRequest(OPCODE_DISMANTLE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_DISMANTLE);
    msg.BeginWrite();
    msg << byCount << (BYTE)(bySlotA + INVENTORY_SLOT_OFFSET) << (BYTE)(bySlotB + INVENTORY_SLOT_OFFSET);
    Send(msg);
}

// 0x8210F0
void CInterfaceNetSender::SendAlchemyCancel(BYTE byKind)
{
    const BYTE byCancel = 1;
    if ( byKind == 0 )
        SendValue(OPCODE_REINFORCE, byCancel);
    else if ( byKind == STONE_KIND_MAGIC || byKind == STONE_KIND_ATTRIBUTE )
        SendValue(OPCODE_REINFORCE_STONE, byCancel);
}

// 0x821250
void CInterfaceNetSender::SendAccessoryDecomposition(BYTE byMode, DWORD dwCount, BYTE byItemCount,
                                                     const SAlchemyProcessSlot* pSlots)
{
    if ( !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( byMode == ALCHEMY_START )
    {
        msg << PROCESS_DECOMPOSITION << dwCount << byItemCount;
        for ( int i = 0; i < DECOMPOSITION_SLOTS; ++i )
        {
            if ( pSlots[i].dwSlot != SAlchemyProcessSlot::NO_SLOT )
                msg << (BYTE)(pSlots[i].dwSlot + INVENTORY_SLOT_OFFSET);
        }
    }
    // (A debug print of the mode follows in the original; it prints nothing.)
    Send(msg);
}

// 0x8213B0
void CInterfaceNetSender::SendAlchemyManufacture(BYTE byMode, DWORD dwCount, BYTE byItemCount,
                                                 const SAlchemyProcessSlot* pSlots)
{
    if ( !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( byMode == ALCHEMY_START )
    {
        msg << PROCESS_MANUFACTURING << dwCount << byItemCount;
        for ( int i = 0; i < MANUFACTURING_SLOTS; ++i )
            msg << (BYTE)(pSlots[i].dwSlot + INVENTORY_SLOT_OFFSET);
    }
    Send(msg);
}

// 0x8214F0
void CInterfaceNetSender::SendReinforcementSlots(BYTE byCount, const BYTE* pbySlots)
{
    if ( !BeginNetRequest(OPCODE_REINFORCE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE);
    msg.BeginWrite();
    msg << byCount;
    for ( int i = 0; i < byCount; ++i )
        msg << (BYTE)(pbySlots[i] + INVENTORY_SLOT_OFFSET);
    Send(msg);
}

// 0x8215F0
void CInterfaceNetSender::SendAdvancedReinforcementSlots(BYTE byCount, const BYTE* pbySlots, BYTE byKind)
{
    if ( !BeginNetRequest(OPCODE_REINFORCE_STONE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE_STONE);
    msg.BeginWrite();
    if ( byKind == STONE_KIND_MAGIC )
        msg << STONE_REQUEST_MAGIC;
    else if ( byKind == STONE_KIND_ATTRIBUTE )
        msg << STONE_REQUEST_ATTRIBUTE;
    msg << byCount;
    for ( int i = 0; i < byCount; ++i )
        msg << (BYTE)(pbySlots[i] + INVENTORY_SLOT_OFFSET);
    Send(msg);
}

// 0x821720
void CInterfaceNetSender::SendReverseReturn(DWORD dwSlot, DWORD dwArg, BYTE byMode)
{
    if ( !BeginNetRequest(OPCODE_REVERSE_RETURN, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REVERSE_RETURN);
    msg.BeginWrite();
    msg << dwSlot << dwArg;
    if ( byMode )
    {
        msg << byMode;
        if ( byMode == REVERSE_RETURN_WORLD_MAP )
        {
            CNIFWorldMap* pWorldMap = static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd());
            if ( pWorldMap->GetDestinationSelection() )
                msg << pWorldMap->GetDestinationSelection();
        }
    }
    Send(msg);
}

// 0x821850
void CInterfaceNetSender::SendItemStateRequest(DWORD dwKind, DWORD dwRefItemId)
{
    if ( !BeginNetRequest(OPCODE_ITEM_STATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ITEM_STATE);
    msg.BeginWrite();
    msg << dwKind << dwRefItemId;
    Send(msg);
}

// 0x821AE0
void CInterfaceNetSender::SendStallNetworkSearch(BYTE byMode, BYTE byPage, DWORD dwGroupId, BYTE byClass)
{
    if ( !BeginNetRequest(OPCODE_STALL_NETWORK_SEARCH, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_STALL_NETWORK_SEARCH);
    msg.BeginWrite();
    msg << byMode << byPage << dwGroupId << byClass;
    Send(msg);
}

// 0x821BD0
void CInterfaceNetSender::SendOp7462()
{
    SendEmpty(OPCODE_STALL_NETWORK_CANCEL);
}

// 0x821C70
void CInterfaceNetSender::SendStallNetworkBuy(DWORD dwStallId, BYTE byStallSlot, __int64 n64Price, WORD wQuantity,
                                              BYTE byExtraValue, __int64 n64ItemSerial)
{
    if ( !BeginNetRequest(OPCODE_STALL_NETWORK_BUY, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_STALL_NETWORK_BUY);
    msg.BeginWrite();
    msg << dwStallId << byStallSlot << n64Price << wQuantity << byExtraValue << n64ItemSerial;
    Send(msg);
}

// 0x821D80
void CInterfaceNetSender::SendItemMallStockRequest(WORD wShopGroupId)
{
    SendValue(OPCODE_ITEM_MALL_STOCK, wShopGroupId);
}

// 0x821E40
void CInterfaceNetSender::SendTrainingCampOpen(DWORD dwNpcId)
{
    SendValue(OPCODE_TC_OPEN, dwNpcId);
}

// 0x821F00
void CInterfaceNetSender::SendTrainingCampProposal(DWORD dwArg)
{
    DWORD dwTargetId = dwArg ? dwArg : g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pTarget || pTarget == g_pLocalPlayer || !pTarget->IsKindOf(&g_CICharactorRuntimeClass) )
        return;
    if ( !pTarget->IsKindOf(&g_CICUserRuntimeClass) )
    {
        // A pet: its owner (a COS record with a rider).
        const DWORD dwRefObjId = pTarget->m_dwRefObjId;
        SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwRefObjId);
        if ( !pRecord && !BSAssertDialog(ASSERT_LINE_TC_PROPOSAL, kszSourceFile, "Char Ref:%d", dwRefObjId) )
            __debugbreak();
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_1_2_3() )
            return;
        CICharactor* pCharactor = static_cast<CICharactor*>(pTarget);
        if ( !pCharactor->GetRiderObject() )
            return;
        dwTargetId = pCharactor->GetRiderObject()->m_dwGID;
    }

    CIGIDObject* pInvited = CIGIDObject::GetGidObject(dwTargetId);
    g_pCGInterface->m_by509 = 1;   // inline setter 0x777BD0
    g_pCGInterface->ShowSystemMessageFormat(0, g_TextStringManager.GetText(L"UIIT_STT_TC_PROPOSAL_PENDING")->c_str(),
                                            pInvited->m_strName.c_str());
    SendValue(OPCODE_TC_PROPOSAL, dwTargetId);
}

// 0x8220E0
void CInterfaceNetSender::SendTrainingCampDissolve()
{
    SendEmpty(OPCODE_TC_DISSOLVE);
}

// 0x822180
void CInterfaceNetSender::SendTrainingCampGraduate(BYTE byArg)
{
    SendValue(OPCODE_TC_GRADUATE, byArg);
}

// 0x822240
void CInterfaceNetSender::SendTrainingCampLeave()
{
    SendEmpty(OPCODE_TC_LEAVE);
}

// 0x8222E0
void CInterfaceNetSender::SendTrainingCampRanking(DWORD dwNpcId)
{
    SendValue(OPCODE_TC_RANKING, dwNpcId);
}

// 0x822970
void CInterfaceNetSender::SendOp705D(DWORD dwFortressId)
{
    SendValue(OPCODE_FORTRESS_RETURN, dwFortressId);
}

// 0x822A30
void CInterfaceNetSender::SendGrantMagicAttribute(BYTE bySlot, const LWString* pText)
{
    if ( !BeginNetRequest(OPCODE_GRANT_MAGIC_ATTRIBUTE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GRANT_MAGIC_ATTRIBUTE);
    msg.BeginWrite();
    msg << (BYTE)(bySlot + INVENTORY_SLOT_OFFSET);
    msg << WideToLString(*pText);
    Send(msg);
}

// 0x822B70
void CInterfaceNetSender::SendRequest74D4(DWORD dwArg)
{
    SendValue(OPCODE_REQUEST_74D4, dwArg);
}

// 0x822C30
void CInterfaceNetSender::SendOp74DF(BYTE byMode, DWORD dwNpcId)
{
    if ( !BeginNetRequest(OPCODE_REPUTATION_74DF, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REPUTATION_74DF);
    msg.BeginWrite();
    msg << byMode;
    if ( !byMode )
        msg << dwNpcId;
    Send(msg);
}

// 0x822D10
void CInterfaceNetSender::SendShrineStateRequest()
{
    SendEmpty(OPCODE_SHRINE_STATE);
}

// 0x822DB0
void CInterfaceNetSender::SendSocketCreate(BYTE bySocket, BYTE byItemSlot, int /*nUnused*/)
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_CREATE << SOCKET_STEP_CREATE << (BYTE)(byItemSlot + INVENTORY_SLOT_OFFSET) << bySocket;
    Send(msg);
}

// 0x822EC0
void CInterfaceNetSender::SendSocketRemove(BYTE bySocket, BYTE byItemSlot, int /*nUnused*/)
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_REMOVE << SOCKET_STEP_REMOVE << (BYTE)(byItemSlot + INVENTORY_SLOT_OFFSET) << bySocket;
    Send(msg);
}

// 0x822FD0
void CInterfaceNetSender::SendSocketInsert(BYTE bySocket, BYTE byItemSlot, BYTE byStoneSlot, int /*nUnused*/)
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_INSERT << SOCKET_STEP_INSERT << (BYTE)(byItemSlot + INVENTORY_SLOT_OFFSET)
        << (BYTE)(byStoneSlot + INVENTORY_SLOT_OFFSET) << bySocket;
    Send(msg);
}

// 0x8230F0
void CInterfaceNetSender::SendSocketCancel()
{
    if ( !BeginNetRequest(OPCODE_SOCKET, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_SOCKET);
    msg.BeginWrite();
    msg << SOCKET_CANCEL << SOCKET_STEP_INSERT;
    Send(msg);
}

// 0x8231D0
void CInterfaceNetSender::SendFreePvpCape(BYTE byCape)
{
    SendValue(OPCODE_FREE_PVP_CAPE, byCape);
}

// 0x823290
void CInterfaceNetSender::SendPartySummonByNpc(DWORD dwNpcId)
{
    SendValue(OPCODE_PARTY_SUMMON_BY_NPC, dwNpcId);
}

// 0x823350
void CInterfaceNetSender::SendPartySummonRequest(DWORD dwPlayerId)
{
    SendValue(OPCODE_PARTY_SUMMON, dwPlayerId);
}

// 0x823410
void CInterfaceNetSender::SendPartySummonReply(DWORD dwRequestId, DWORD dwPartyId, BYTE bAccept)
{
    if ( !BeginNetRequest(OPCODE_PARTY_SUMMON_REPLY, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_SUMMON_REPLY);
    msg.BeginWrite();
    msg << dwRequestId << dwPartyId << bAccept;
    Send(msg);
}

// 0x8234F0
void CInterfaceNetSender::SendDungeonExit(DWORD dwNpcId)
{
    SendValue(OPCODE_DUNGEON_EXIT, dwNpcId);
}

// 0x8235B0
void CInterfaceNetSender::SendOpenMarketBuy(LString strSeller, DWORD dwId, DWORD dwRefItemId)
{
    if ( !BeginNetRequest(OPCODE_OPEN_MARKET_BUY, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_OPEN_MARKET_BUY);
    msg.BeginWrite();
    msg.WriteString(strSeller.c_str());
    msg << dwId << dwRefItemId;
    Send(msg);
}

// 0x8237A0
void CInterfaceNetSender::SendOpenMarketSearch(BYTE byMode, BYTE byPage, DWORD dwGroupId, BYTE byClass, LString strName)
{
    if ( !BeginNetRequest(OPCODE_OPEN_MARKET_SEARCH, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_OPEN_MARKET_SEARCH);
    msg.BeginWrite();
    msg << byMode << byPage << dwGroupId << byClass;
    msg.WriteString(strName.c_str());
    Send(msg);
}

// 0x823900
void CInterfaceNetSender::SendOpenMarketClose()
{
    SendEmpty(OPCODE_OPEN_MARKET_CLOSE);
}

// 0x823C20
void SPartyMatchRegistration::Write(CMsgStreamBuffer& msg) const
{
    msg << dwRegId << dwReserved04 << byPartyMode << byPurpose << byMinLevel << byMaxLevel;
    msg.WriteString(strTitle.c_str());
}

// 0x823CC0
void SMentorRegPacket::Write(CMsgStreamBuffer& msg) const
{
    msg << dwRegId << dwCampId << byRecruitKind;
    msg.WriteString(strMessage.c_str());
}

// 0x823D30
void CInterfaceNetSender::SendPartyMatchRegister(const SPartyMatchRegistration* pReg)
{
    if ( !BeginNetRequest(OPCODE_PARTY_MATCH_REGISTER, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_MATCH_REGISTER);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x823DF0
void CInterfaceNetSender::SendPartyMatchUpdate(const SPartyMatchRegistration* pReg)
{
    if ( !BeginNetRequest(OPCODE_PARTY_MATCH_UPDATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_PARTY_MATCH_UPDATE);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x823EB0
void CInterfaceNetSender::SendMentorMatchRegister(const SMentorRegPacket* pReg)
{
    if ( !BeginNetRequest(OPCODE_MENTOR_MATCH_REGISTER, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MENTOR_MATCH_REGISTER);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x823F70
void CInterfaceNetSender::SendMentorMatchUpdate(const SMentorRegPacket* pReg)
{
    if ( !BeginNetRequest(OPCODE_MENTOR_MATCH_UPDATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MENTOR_MATCH_UPDATE);
    msg.BeginWrite();
    pReg->Write(msg);
    Send(msg);
}

// 0x824030
void CInterfaceNetSender::SendJobAlias(DWORD dwNpcId, BYTE byArg, LWString strAlias)
{
    if ( !BeginNetRequest(OPCODE_JOB_ALIAS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_JOB_ALIAS);
    msg.BeginWrite();
    LString strNarrow = WideToLString(strAlias);
    msg << dwNpcId << byArg << strNarrow;
    Send(msg);
}

// 0x824360
void CInterfaceNetSender::SendGuildNotice(const LWString* pTitle, const LWString* pText)
{
    const LString strTitle = WideToLString(SanitizeQuotesAndSemicolon(*pTitle));
    const LString strText = WideToLString(SanitizeQuotesAndSemicolon(*pText));
    if ( !BeginNetRequest(OPCODE_GUILD_NOTICE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_NOTICE);
    msg.BeginWrite();
    msg << strTitle << strText;
    Send(msg);
}

// 0x824560
void CInterfaceNetSender::SendTrainingCampNotice(const LWString* pTitle, const LWString* pText)
{
    const LString strTitle = WideToLString(SanitizeQuotesAndSemicolon(*pTitle));
    const LString strText = WideToLString(SanitizeQuotesAndSemicolon(*pText));
    if ( !BeginNetRequest(OPCODE_TC_NOTICE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TC_NOTICE);
    msg.BeginWrite();
    msg << strTitle << strText;
    Send(msg);
}

// 0x824A30
void CInterfaceNetSender::SendGuildWarRequest(const LWString* pGuildName, BYTE byVictoryPointId, DWORD dwWarPeriod,
                                              __int64 n64Gold)
{
    const BYTE  byReserved = 0;
    const DWORD dwGold = (DWORD)n64Gold;   // only the low DWORD goes out
    if ( BeginNetRequest(OPCODE_GUILD_WAR_REQUEST, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_GUILD_WAR_REQUEST);
        msg.BeginWrite();
        WriteNarrow(msg, *pGuildName);
        msg << byReserved << dwWarPeriod << byVictoryPointId << dwGold;
        Send(msg);
    }
    HostileGuildTab()->m_by78C = 1;   // setter 0x5BBF60
}

// 0x824C30
void CInterfaceNetSender::SendFriendRequest(const LWString* pName)
{
    if ( BeginNetRequest(OPCODE_FRIEND_REQUEST, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_FRIEND_REQUEST);
        msg.BeginWrite();
        WriteNarrow(msg, *pName);
        Send(msg);
    }
    static_cast<CNIFFriendWnd*>(g_pCGInterface->FindWnd177Child646())->m_byRequestState = 1;   // 0x5A6300
}

// 0x824DD0
void CInterfaceNetSender::SendChatBlockRequest(BYTE byOp, LWString strName)
{
    if ( !BeginNetRequest(OPCODE_CHAT_BLOCK, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_CHAT_BLOCK);
    msg.BeginWrite();
    LString strNarrow = WideToLString(strName);
    LString strCopy(strNarrow.c_str());
    msg << byOp << strCopy;
    Send(msg);
}

// 0x824F80
void CInterfaceNetSender::SendTrainingCampBan(const LWString* pName)
{
    if ( !BeginNetRequest(OPCODE_TC_BAN, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TC_BAN);
    msg.BeginWrite();
    WriteNarrow(msg, *pName);
    Send(msg);
}

// 0x825100
void CInterfaceNetSender::SendTrainingCampForceGraduation(const LWString* pName)
{
    if ( !BeginNetRequest(OPCODE_TC_FORCE_GRADUATION, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_TC_FORCE_GRADUATION);
    msg.BeginWrite();
    WriteNarrow(msg, *pName);
    Send(msg);
}

// 0x8252D0
void CInterfaceNetSender::SendQuestRewardSelection(LVector<DWORD>::Type* pItemIds, DWORD dwRewardId)
{
    if ( !BeginNetRequest(OPCODE_QUEST_REWARD_SELECTION, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_QUEST_REWARD_SELECTION);
    msg.BeginWrite();
    const BYTE byCount = pItemIds ? (BYTE)pItemIds->size() : 0;
    msg << dwRewardId << byCount;
    if ( pItemIds )
    {
        for ( size_t i = 0; i < pItemIds->size(); ++i )
            msg << (*pItemIds)[i];
    }
    Send(msg);
}

// 0x825830
void CInterfaceNetSender::SendAccessoryDecomposition(BYTE byMode, LVector<BYTE>::Type* pSlots)
{
    if ( !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( pSlots && byMode == ALCHEMY_START )
    {
        msg << PROCESS_DECOMPOSITION << (BYTE)pSlots->size();
        WriteInventorySlots(msg, *pSlots);
    }
    Send(msg);
}

// 0x8259A0
void CInterfaceNetSender::SendEquipmentDecomposition(LVector<BYTE>::Type* pSlots)
{
    if ( !BeginNetRequest(OPCODE_DISMANTLE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_DISMANTLE);
    msg.BeginWrite();
    msg << (BYTE)pSlots->size();
    WriteInventorySlots(msg, *pSlots);
    Send(msg);
}

// 0x825AE0
void CInterfaceNetSender::SendManufacturing(BYTE byMode, LVector<BYTE>::Type* pSlots)
{
    if ( !pSlots || !BeginNetRequest(OPCODE_ALCHEMY_PROCESS, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_ALCHEMY_PROCESS);
    msg.BeginWrite();
    msg << byMode;
    if ( byMode == ALCHEMY_START )
    {
        msg << PROCESS_MANUFACTURING << (BYTE)pSlots->size();
        WriteInventorySlots(msg, *pSlots);
    }
    Send(msg);
}

// 0x825C50
void CInterfaceNetSender::SendReinforcement(LVector<BYTE>::Type* pSlots, BYTE byKind)
{
    if ( !pSlots || !BeginNetRequest(OPCODE_REINFORCE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE);
    msg.BeginWrite();
    msg << ALCHEMY_START << byKind << (BYTE)pSlots->size();
    WriteInventorySlots(msg, *pSlots);
    Send(msg);
}

// 0x825DC0
void CInterfaceNetSender::SendStoneReinforcement(LVector<BYTE>::Type* pSlots, BYTE byKind)
{
    if ( !pSlots || !BeginNetRequest(OPCODE_REINFORCE_STONE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_REINFORCE_STONE);
    msg.BeginWrite();
    msg << ALCHEMY_START;
    if ( byKind == STONE_KIND_MAGIC )
        msg << STONE_REQUEST_MAGIC;
    else if ( byKind == STONE_KIND_ATTRIBUTE )
        msg << STONE_REQUEST_ATTRIBUTE;
    msg << (BYTE)pSlots->size();
    WriteInventorySlots(msg, *pSlots);
    Send(msg);
}

// --- the remaining senders of 0x821920 .. 0x826460 ---

namespace
{
    enum
    {
        OPCODE_ITEM_OPERATION           = 0x7034,
        OPCODE_UI_EVENT                 = 0x705E,
        OPCODE_WINTER_EVENT_EXCHANGE    = 0x70ED,
        OPCODE_GUILD_EXPEL              = 0x70F4,
        OPCODE_LETTER_SEND              = 0x7309,
        OPCODE_MULTI_LETTER_SEND        = 0x730C,
    };

    // SUIEventInfo::byType values with a request layout of their own.
    const BYTE UI_EVENT_TYPE_10         = 10;       // {byType, dwSenderId, dwFieldB8}
    const BYTE UI_EVENT_TYPE_22         = 22;       // 22 / 23: {dwTargetId, byType, dwSenderId}
    const BYTE UI_EVENT_TYPE_23         = 23;
    const BYTE MULTI_LETTER_GUILD       = 1;        // SendMultiLetter's byKind (only 1 / 2 are written)
    const BYTE MULTI_LETTER_UNION       = 2;
    const BYTE ITEM_OPERATION_ITEM_MALL = 24;       // SItemOperation::byOperation of an item mall purchase
    const int  PAYMENT_DEVICE_SILK_POINT = 4;       // the silk point price of SPackagePaymentData
    const int  TEXT_GUILD_EXPEL_INVALID = 19487;
    const wchar_t kszWinterEventItem[]  = L"ITEM_ETC_E041225_RED_SOCKS";
}

// 0x821920
void CInterfaceNetSender::RequestWinterEventExchange()
{
    // The inventory is searched for the event's red socks, but the slot found is never used (the
    // request has no body; the server does the check).
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    for ( int nSlot = 0; nSlot < pInventory->GetItemListSize(); ++nSlot )
    {
        CSOItem* pItem = pInventory->GetItemAt(nSlot);
        if ( pItem && pItem->GetRefObjData() && pItem->GetRefObjData()->strCodeName == kszWinterEventItem )
            break;
    }
    SendEmpty(OPCODE_WINTER_EVENT_EXCHANGE);
}

// 0x8223A0
void CInterfaceNetSender::SendUIEvent(SUIEventInfo* pEvent)
{
    if ( !BeginNetRequest(OPCODE_UI_EVENT, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_UI_EVENT);
    msg.BeginWrite();
    if ( pEvent->byType == UI_EVENT_TYPE_10 )
    {
        msg << pEvent->byType << pEvent->dwSenderId << pEvent->dwFieldB8;
        Send(msg);
        return;
    }
    if ( pEvent->byType == UI_EVENT_TYPE_22 || pEvent->byType == UI_EVENT_TYPE_23 )
    {
        msg << pEvent->dwTargetId << pEvent->byType << pEvent->dwSenderId;
        Send(msg);
        return;
    }

    msg << pEvent->dwField00 << pEvent->byType;
    switch ( pEvent->byType )
    {
    case 0: case 3: case 5: case 13: case 17: case 24: case 25: case 27: case 29: case 30: case 31:
        msg << pEvent->dwSenderId;
        break;
    case 1:
        msg << pEvent->dwSenderId << pEvent->wField0E;
        break;
    case 2:
        msg << pEvent->dwSenderId << pEvent->nValue10;
        break;
    case 4:
        msg << pEvent->dwSenderId << pEvent->byField20;
        break;
    case 7: case 8:
        msg << pEvent->dwSenderId << pEvent->byField28;
        break;
    case 11:
        msg << pEvent->dwSenderId << pEvent->dwFieldB8 << pEvent->byField98;
        break;
    case 12:
        msg << pEvent->dwSenderId << pEvent->dwFieldB8;
        break;
    case 14: case 18:
        msg << pEvent->dwSenderId << pEvent->dwFieldA4 << pEvent->wFieldA8;
        break;
    case 15: case 19:
        msg << pEvent->dwSenderId << pEvent->dwFieldA4;
        break;
    case 16: case 20:
    {
        // The count is capped at the stack size of the item (+0x1C0 of its record).
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(pEvent->dwFieldA4);
        msg << pEvent->dwSenderId << pEvent->dwFieldA4;
        if ( (int)pEvent->wFieldA8 <= (int)pItem->dwExt1C0 )
            msg << pEvent->wFieldA8;
        else
            msg << (WORD)pItem->dwExt1C0;
        break;
    }
    case 21:
        msg << pEvent->dwSenderId << pEvent->wFieldC2;
        break;
    case 26:
        msg << pEvent->dwSenderId << WideToLString(pEvent->strText);
        break;
    case 28:
        msg << pEvent->dwSenderId << pEvent->dwFieldE4;
        break;
    case 32:
        msg << g_dwNpcTalkFortressId;
        break;
    default:
        break;
    }
    Send(msg);
}

// 0x824190
void CInterfaceNetSender::SendGuildExpel(DWORD dwMemberId)
{
    SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    if ( !pMember )
        return;
    // Neither the guild master nor the player himself can be expelled.
    const bool bInvalid = g_charDependentData.IsGuildMaster(pMember->strName)
                       || pMember->strName == g_pLocalPlayer->GetCharName();
    if ( bInvalid )
    {
        g_pCGInterface->ShowSystemMessage(16, TEXT_GUILD_EXPEL_INVALID, SYSTEM_TEXT_COLOR, 0, 1);
        return;
    }
    const LString strName = WideToLString(pMember->strName);
    if ( !BeginNetRequest(OPCODE_GUILD_EXPEL, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_GUILD_EXPEL);
    msg.BeginWrite();
    msg.WriteString(strName.c_str());
    Send(msg);
}

// 0x824760
void CInterfaceNetSender::SendLetter(LWString* pAddressee, LWString* pText)
{
    const LWString strName = SanitizeQuotesAndSemicolon(*pAddressee);
    const LWString strText = SanitizeQuotesAndSemicolon(*pText);
    // A '*' name is a job suit's (the letter is refused).
    // BUG(CL-2043): the test asks whether the TEXT is empty instead of the addressee.
    if ( !strText.empty() && pAddressee->substr(0, 1) == L"*" )
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_MEMO_NOTUSE_JOB")->c_str());
        return;
    }
    const LString strNameNarrow = WideToLString(strName);
    if ( !BeginNetRequest(OPCODE_LETTER_SEND, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_LETTER_SEND);
    msg.BeginWrite();
    msg << strNameNarrow << WideToLString(strText);
    Send(msg);
}

// 0x825490
void CInterfaceNetSender::SendMultiLetter(LVector<LWString>::Type* pNames, LWString strText, BYTE byKind)
{
    const BYTE byCount = (BYTE)pNames->size();
    const LWString strSafeText = SanitizeQuotesAndSemicolon(strText);
    if ( !BeginNetRequest(OPCODE_MULTI_LETTER_SEND, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_MULTI_LETTER_SEND);
    msg.BeginWrite();
    if ( byKind == MULTI_LETTER_GUILD || byKind == MULTI_LETTER_UNION )
        msg << byKind;
    msg << byCount;
    for ( LVector<LWString>::Type::const_iterator it = pNames->begin(); it != pNames->end(); ++it )
        msg.WriteString(WideToLString(SanitizeQuotesAndSemicolon(*it)).c_str());
    msg.WriteString(WideToLString(strSafeText).c_str());
    Send(msg);
}

// 0x826460
void CInterfaceNetSender::SendItemMallPurchase(DWORD dwPackageId, DWORD dwShopId, BYTE byTab, BYTE bySlot,
                                               WORD wQuantity, int nUnused, __int64 llPointPrice,
                                               LString strItemCode)
{
    SItemOperation op;
    const BYTE byShopIndex = g_GlobalDataManager.FindShopIndexInGroup(dwShopId);
    const WORD wMallGroupId = g_GlobalDataManager.FindItemMallShopGroup()->GetData()->wGroupID;
    op.byOperation = ITEM_OPERATION_ITEM_MALL;
    op.by002 = byTab;
    op.bySlotFrom = bySlot;
    op.w012 = wMallGroupId;
    op.by014 = byShopIndex;
    op.strName = strItemCode;
    op.wQuantity = wQuantity;
    op.dwObjectId = dwPackageId;
    op.payment.SetPrice(PAYMENT_DEVICE_SILK_POINT, llPointPrice);   // (inlined)
    if ( BeginNetRequest(OPCODE_ITEM_OPERATION, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_ITEM_OPERATION);
        msg.BeginWrite();
        op.Serialize(&msg, 0);
        Send(msg);
    }
    BSDebugOutput("SendNetMsgItemMall : ShopID(%d), Tab(%d), Index(%d)", dwShopId, byTab, bySlot);
}

namespace
{
    enum
    {
        OPCODE_STALL_UPDATE             = 0x70BA,
    };

    // SendStallUpdate's byType.
    enum EStallUpdate
    {
        STALL_UPDATE_ROW        = 1,    // the price and quantity of a row
        STALL_UPDATE_ADD_ITEM   = 2,    // a new item from the inventory
        STALL_UPDATE_REMOVE_ROW = 3,
        STALL_UPDATE_BYTE_4     = 4,
        STALL_UPDATE_OPEN       = 5,    // open / close the stall
        STALL_UPDATE_MESSAGE    = 6,    // the owner message
        STALL_UPDATE_TITLE      = 7,
    };
    const int TEXT_STALL_ITEM_NOT_SELLABLE = 15426;
}

// 0x81E3B0
void CInterfaceNetSender::SendStallUpdate(BYTE byType, BYTE bySlot, BYTE byInventorySlot, WORD wQuantity,
                                          __int64 n64Price, BYTE bOpen, BYTE byArg8, const wchar_t* pszMessage,
                                          const wchar_t* pszTitle, WORD wFlags)
{
    const BYTE byItemSlot = (BYTE)(byInventorySlot + INVENTORY_SLOT_OFFSET);
    DWORD dwTypeGroup = 0;
    if ( byType == STALL_UPDATE_ADD_ITEM )
    {
        CSOItem* pItem = g_pCGInterface->GetMainPopup()->GetInventory()->GetItemAt(byInventorySlot);
        SFmnTidGroupMapRecord* pGroup = g_GlobalDataManager.FindFmnTidGroup(pItem->GetRefObjData()->wTypeBits);
        if ( !pGroup )
        {
            g_pCGInterface->ShowSystemMessage(10, TEXT_STALL_ITEM_NOT_SELLABLE, SYSTEM_TEXT_COLOR, 0, 1);
            return;
        }
        // BUG(CL-2035): the address of the type group record is sent, not its id.
        dwTypeGroup = reinterpret_cast<DWORD>(pGroup);
    }
    if ( !BeginNetRequest(OPCODE_STALL_UPDATE, FALSE) )
        return;
    CMsgStreamBuffer msg(OPCODE_STALL_UPDATE);
    msg.BeginWrite();
    msg << byType;
    switch ( byType )
    {
    case STALL_UPDATE_ROW:
        msg << bySlot << wQuantity << n64Price << wFlags;
        break;
    case STALL_UPDATE_ADD_ITEM:
        msg << bySlot << byItemSlot << wQuantity << n64Price << dwTypeGroup << wFlags;
        break;
    case STALL_UPDATE_REMOVE_ROW:
        msg << bySlot << wFlags;
        break;
    case STALL_UPDATE_BYTE_4:
        msg << byArg8;
        break;
    case STALL_UPDATE_OPEN:
        msg << bOpen << wFlags;
        break;
    case STALL_UPDATE_MESSAGE:
    case STALL_UPDATE_TITLE:
    {
        LString strText;
        WideToMulti(byType == STALL_UPDATE_MESSAGE ? pszMessage : pszTitle, &strText);
        msg.WriteString(strText.c_str());
        break;
    }
    default:
        break;
    }
    Send(msg);
}

// --- using a skill (RequestActionOnTarget) ---

namespace
{
    const BYTE  ITEM_ACTION_SKILL           = 4;        // OPCODE_ITEM_ACTION {1, 4, skill, bHasTarget[, target]}
    const BYTE  VISIBILITY_HIDDEN_ACTION    = 2;        // CICharactor::m_byVisibilityMode: no skill use
    const BYTE  ACTIVITY_LOCKED_WHEN_BUSY   = 2;        // SSkillRecord::byBasicActivity
    const int   SKILL_MESSAGE_CHANNEL       = 4;
    const int   TEXT_SKILL_HIDDEN           = 0x3020;
    const int   TEXT_SKILL_COOLING_DOWN     = 0x3005;
    const int   TEXT_SKILL_WHILE_FROZEN     = 0x3021;
    const int   TEXT_SKILL_ON_PARTY_MEMBER  = 0x3022;
    const int   TEXT_SKILL_INVALID_TARGET   = 0x3006;
    const int   TEXT_SKILL_ON_PARTY_COS     = 0x3023;
    const int   TEXT_SKILL_NEEDS_TARGET     = 0x3011;
    const float TELEPORT_FALLBACK_DISTANCE  = 500.0f;   // a missed pick walks 500 along the ray
    const float TELEPORT_STEP               = 5.0f;

    // The highest relation bit of GetCombatRelationFlags (the inlined bit loop of 0x81BA10).
    BYTE HighestRelationBit(BYTE byFlags)
    {
        BYTE byHighest = 0;
        for ( int nBit = 0; nBit < 8; ++nBit )
        {
            if ( byFlags & (1 << nBit) )
                byHighest = (BYTE)(1 << nBit);
        }
        return byHighest;
    }

    void ShowSkillMessage(int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(SKILL_MESSAGE_CHANNEL, nTextId, SYSTEM_TEXT_COLOR, 0, 1);
    }

    // Request 0x7074 {1, 4, dwSkillId, 0} / {1, 4, dwSkillId, 1, dwTargetId}.
    void SendSkillAction(DWORD dwSkillId, bool bWithTarget, DWORD dwTargetId)
    {
        if ( !BeginNetRequest(OPCODE_ITEM_ACTION, FALSE) )
            return;
        CMsgStreamBuffer msg(OPCODE_ITEM_ACTION);
        msg.BeginWrite();
        const BYTE bHasTarget = bWithTarget ? 1 : 0;
        msg << ITEM_ACTION_KIND << ITEM_ACTION_SKILL << dwSkillId << bHasTarget;
        if ( bWithTarget )
            msg << dwTargetId;
        Send(msg);
    }

    // The target checks of a skill on the selected object; false when the use is refused.
    bool CheckSkillTarget(CIGIDObject* pTarget, CSkillData* pSkill, const SSkillRecord* pRecord)
    {
        if ( pTarget->IsKindOf(&g_CICUserRuntimeClass) )
        {
            CICUser* pUser = static_cast<CICUser*>(pTarget);
            if ( pSkill->HasActiveEffects() )
            {
                if ( !pUser->CanAttack(GetKeyState(VK_MENU) & 0x8000) )
                    return false;
                if ( g_charDependentData.HasPartyMemberNamed(pUser->m_strName) )
                {
                    ShowSkillMessage(TEXT_SKILL_ON_PARTY_MEMBER);
                    return false;
                }
                return true;
            }
            // A helping skill on another player: both must stand on the same side.
            const BYTE byOwnRelation = HighestRelationBit(g_pLocalPlayer->GetCombatRelationFlags());
            const BYTE byTargetRelation = HighestRelationBit(pUser->GetCombatRelationFlags());
            if ( pRecord->byTargetRequired && !pRecord->byTargetTypeLand && !g_pLocalPlayer->GetAccountFlag0()
                 && !g_charDependentData.HasPartyMemberNamed(pUser->m_strName) )
            {
                if ( byOwnRelation != byTargetRelation
                     || (pUser->m_dwGID != g_pLocalPlayer->m_dwGID && pUser->CanAttack(0)) )
                {
                    ShowSkillMessage(TEXT_SKILL_INVALID_TARGET);
                    return false;
                }
            }
            return true;
        }
        if ( pTarget->IsKindOf(&g_CICCosRuntimeClass) )
        {
            if ( !pSkill->HasActiveEffects() )
                return true;
            if ( GetKeyState(VK_MENU) < 0 )
            {
                if ( static_cast<CICCos*>(pTarget)->IsOwnerPartyMember() )
                {
                    ShowSkillMessage(TEXT_SKILL_ON_PARTY_COS);
                    return false;
                }
                return true;
            }
            return static_cast<CICharactor*>(pTarget)->CanAttack(0);
        }
        if ( pTarget->IsKindOf(&g_CICMonsterNPCRuntimeClass) && pSkill->HasActiveEffects() )
            return static_cast<CICMonsterNPC*>(pTarget)->IsSelectableForLocalJob();
        return true;
    }
}

// 0x81BA10
void CInterfaceNetSender::RequestActionOnTarget(DWORD dwSkillId, int bFromQuickBar)
{
    if ( g_pCGInterface->IsUiBlockingInput(0) )
        return;
    if ( g_pLocalPlayer->m_byVisibilityMode == VISIBILITY_HIDDEN_ACTION )
    {
        ShowSkillMessage(TEXT_SKILL_HIDDEN);
        return;
    }
    NavPlace target;
    target.dw00 = 0;
    target.dw04 = 0;
    target.wRegionID = 0;
    target.x = target.y = target.z = 0.0f;

    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    if ( g_pCGInterface->m_pSkillCoolTime->GetSkillRemainingTime(dwSkillId) )
    {
        ShowSkillMessage(TEXT_SKILL_COOLING_DOWN);
        return;
    }
    // A quick-bar slot: the skill (or a higher one of its line) must be learned, or come from an item.
    if ( bFromQuickBar
         && !g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.IsSkillOrHigherKnown(dwSkillId)
         && !g_GlobalDataManager.IsItemOptSkill(dwSkillId) )
        return;
    if ( g_pLocalPlayer->m_bMovementFrozen == 1 )
    {
        ShowSkillMessage(TEXT_SKILL_WHILE_FROZEN);
        return;
    }
    const DWORD dwActionSkillId = dwSkillId;   // (inlined 0x9D4A80 returns its argument)
    if ( !dwActionSkillId )
        return;
    const SSkillRecord* pRecord = pSkill->GetRecord();
    if ( !pRecord->byBasicActivity )
        return;

    // The world point under the mouse (a teleport skill goes there).
    D3DXVECTOR3 vNear;
    D3DXVECTOR3 vFar;
    ScreenToWorldRay(g_pControler->m_nMouseX, g_pControler->m_nMouseY, &vNear.x, &vFar.x);
    const NavPlace playerPlace = g_pLocalPlayer->GetCurrentPlace();
    D3DXVECTOR3 vHit;
    const bool bPicked = g_World.IntersectWorldSegment(&playerPlace, vNear, vFar - vNear, &target.wRegionID, &vHit) != FALSE;
    if ( bPicked )
    {
        target.x = vHit.x;
        target.y = vHit.y;
        target.z = vHit.z;
    }

    DWORD dwTargetId = g_pCGInterface->GetSelectedObjectId();
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
    if ( pTarget && !CheckSkillTarget(pTarget, pSkill, pRecord) )
        return;

    if ( dwTargetId == 0 && pRecord->byTargetRequired && pRecord->byTargetTypeAnimal && !pRecord->byTargetTypeLand
         && !pRecord->byTargetTypeBuilding )
    {
        ShowSkillMessage(TEXT_SKILL_NEEDS_TARGET);
        return;
    }
    // A skill with no target group goes to the player himself.
    if ( !pRecord->byTargetGroupSelf && !pRecord->byTargetGroupDontCare && !pRecord->byTargetGroupEnemyM
         && !pRecord->byTargetGroupEnemyP && !pRecord->byTargetGroupNeutral && !pRecord->byTargetEtcSelectDeadBody
         && !pRecord->byTargetGroupAlly && !pRecord->byTargetGroupParty )
        dwTargetId = g_dwLocalPlayerGID;

    if ( g_pCGInterface->IsActionLocked() && pSkill->GetRecord()->byBasicActivity == ACTIVITY_LOCKED_WHEN_BUSY )
        return;
    g_pCGInterface->SetActionFlag(1);

    CNavigationDeadreckon* pMovement = g_pCGInterface->GetMovementController();
    if ( pSkill->m_params.pTele || pSkill->m_params.pTel2 )
    {
        // A teleport skill: walk the movement controller to the picked point (or 500 along the
        // ray on the ground plane when nothing was hit) and use the skill there.
        g_pCGInterface->SetActionFlag(0);
        if ( !bPicked )
        {
            D3DXVECTOR3 vDirection = vFar - vNear;
            vDirection.y = 0.0f;
            D3DXVec3Normalize(&vDirection, &vDirection);   // Vector3::Normalize 0x410CD0
            target = g_pLocalPlayer->GetCurrentPlace();
            target.x += vDirection.x * TELEPORT_FALLBACK_DISTANCE;
            target.y += vDirection.y * TELEPORT_FALLBACK_DISTANCE;
            target.z += vDirection.z * TELEPORT_FALLBACK_DISTANCE;
            g_pRegionManager->NormalizePlace(&target);
        }
        NavPlace step = g_pLocalPlayer->GetCurrentPlace();
        MoveTowardPositionStepwise(&step, &target, TELEPORT_STEP);
        target = step;
        pMovement->MoveToPositionWithAction(&target.wRegionID, &target.pos, dwActionSkillId);
        pMovement->SetSendDelay();
        return;
    }

    if ( !pSkill->GetRecord()->byTargetRequired )
        SendSkillAction(dwActionSkillId, false, 0);
    else if ( pSkill->GetRecord()->dwChainRootID )
        SendSkillAction(dwActionSkillId, true, dwTargetId);
    else if ( !pSkill->m_params.apEfr[0] )
        SendSkillAction(dwActionSkillId, pSkill->GetRecord()->byTargetRequired != 0, dwTargetId);
    else
    {
        // The 'efr' kind: 5 needs no target, 1 .. 4 and 6 do; another kind sends nothing.
        switch ( *pSkill->m_params.apEfr[0] )
        {
        case 1: case 2: case 3: case 4: case 6:
            SendSkillAction(dwActionSkillId, true, dwTargetId);
            break;
        case 5:
            SendSkillAction(dwActionSkillId, false, 0);
            break;
        default:
            return;
        }
    }
    pMovement->SetSendDelay();
}

namespace
{
    enum
    {
        OPCODE_STALL_BUY                = 0x70B4,
        OPCODE_GUIDE_SHOWN_MASK         = 0x70EA,
    };

    // SendItemMoveByKinds: the container kinds of a gold move and the SItemOperation codes.
    enum EGoldArea
    {
        GOLD_AREA_GROUND        = 0,
        GOLD_AREA_STORAGE       = 19,
        GOLD_AREA_EXCHANGE      = 26,
        GOLD_AREA_INVENTORY     = 70,
        GOLD_AREA_GUILD_STORAGE = 145,
    };
    const BYTE ITEM_OPERATION_GOLD_DROP              = 10;   // inventory -> ground
    const BYTE ITEM_OPERATION_GOLD_FROM_STORAGE      = 11;   // storage -> inventory
    const BYTE ITEM_OPERATION_GOLD_TO_STORAGE        = 12;   // inventory -> storage
    const BYTE ITEM_OPERATION_GOLD_TO_EXCHANGE       = 13;   // inventory -> exchange
    const BYTE ITEM_OPERATION_GOLD_TO_GUILD_STORAGE  = 32;   // inventory -> guild storage
    const BYTE ITEM_OPERATION_GOLD_FROM_GUILD_STORAGE = 33;  // guild storage -> inventory
    const int  PAYMENT_DEVICE_GOLD                   = 0;    // the gold price of SPackagePaymentData
}

// 0x81EDA0
void CInterfaceNetSender::SendGuideShownMask(unsigned __int64 qwMask)
{
    SendValue(OPCODE_GUIDE_SHOWN_MASK, qwMask);
}

// 0x81E2F0
void CInterfaceNetSender::SendStallBuy(BYTE byRow)
{
    SendValue(OPCODE_STALL_BUY, byRow);
}

// 0x825F50
void CInterfaceNetSender::SendItemMoveByKinds(int nSrcArea, int nDstArea, __int64 n64Gold)
{
    if ( !n64Gold )
        return;

    BYTE byOperation;
    if ( nSrcArea == GOLD_AREA_STORAGE && nDstArea == GOLD_AREA_INVENTORY )
        byOperation = ITEM_OPERATION_GOLD_FROM_STORAGE;
    else if ( nSrcArea == GOLD_AREA_GUILD_STORAGE && nDstArea == GOLD_AREA_INVENTORY )
        byOperation = ITEM_OPERATION_GOLD_FROM_GUILD_STORAGE;
    else if ( nSrcArea == GOLD_AREA_INVENTORY && nDstArea == GOLD_AREA_GROUND )
        byOperation = ITEM_OPERATION_GOLD_DROP;
    else if ( nSrcArea == GOLD_AREA_INVENTORY && nDstArea == GOLD_AREA_STORAGE )
        byOperation = ITEM_OPERATION_GOLD_TO_STORAGE;
    else if ( nSrcArea == GOLD_AREA_INVENTORY && nDstArea == GOLD_AREA_EXCHANGE )
        byOperation = ITEM_OPERATION_GOLD_TO_EXCHANGE;
    else if ( nSrcArea == GOLD_AREA_INVENTORY && nDstArea == GOLD_AREA_GUILD_STORAGE )
        byOperation = ITEM_OPERATION_GOLD_TO_GUILD_STORAGE;
    else
        return;   // the original constructs and destroys the operation without sending

    SItemOperation op;
    op.byOperation = byOperation;
    op.payment.SetPrice(PAYMENT_DEVICE_GOLD, n64Gold);   // (inlined in the two "from" cases)
    g_pCGInterface->SetItemMovePending(1);
    if ( BeginNetRequest(OPCODE_ITEM_OPERATION, FALSE) )
    {
        CMsgStreamBuffer msg(OPCODE_ITEM_OPERATION);
        msg.BeginWrite();
        op.Serialize(&msg, 0);
        Send(msg);
    }
}
