#pragma once

#include <list>
#include <string>

#include "AsyncQuery_LogWriter.h"

class CGObjPC;

class CInstanceBindingOptionWithItem;

// The kinds of an AQ_BindOptionWithItem (the first argument of _Bind_Option_Manager).
enum
{
    BIND_OPTION_KIND_0      = 0,    // one option; the slot the procedure returns is taken over
    BIND_OPTION_KIND_1      = 1,    // one option
    BIND_OPTION_KIND_2      = 2,    // one option
    BIND_OPTION_KIND_ALL    = 3,    // every statement with its option (DoWork_All)
};

// AQ_BindOptionWithItem (vftable 0xAE38B8, 0x4C bytes; AsyncQuery_BindOptionWithItem.cpp): the
// binding options (sockets) of an item written by _Bind_Option_Manager for the socket
// enchantments of a player.
class AQ_BindOptionWithItem : public AQ_Base
{
    AQ_JOB_PARTS(AQ_BindOptionWithItem)
public:
    typedef std::list<std::string>                      StringList;
    typedef std::list<CInstanceBindingOptionWithItem*>  OptionList;

    // AQ_BindOptionWithItem::ctor (0x44c9b0): the lists only (m_nType stays -1 until Init).
    AQ_BindOptionWithItem() {}
    // sub_44CA30 (deleting vf00 0x44c950): the members only (no ReleaseId).
    virtual ~AQ_BindOptionWithItem() {}                                     // 0

    // AQ_BindOptionWithItem::vf02 (0x44b7d0): the IDs and both lists (the options are not
    // owned).
    virtual void ReleaseId();                                               // 2
    // AQ_BindOptionWithItem::vf06 (0x44b800): kinds 0 .. 2 DoWork_THIS, kind 3 DoWork_All;
    // false (asserted) for the other kinds.
    virtual bool Execute();                                                 // 6
    // AQ_BindOptionWithItem::vf07 (0x44be10) / vf08 (0x44be40): the object m_dwOwnerID gets the
    // answer (slot 373). Always true.
    virtual bool OnComplete();                                              // 7
    virtual bool OnFail();                                                  // 8
    // sub_44F420 (shared with AQ_CharDataSaver, AQ_MutatedItem): the player of the JID
    // (asserted) is busy (slot 342 with 1).
    virtual void OnPost();                                                  // 9
    // sub_44BE70 (shared with AQ_CharDataSaver): the player of the JID, when it is still the
    // same player, is free again (slot 342 with 0).
    virtual void OnUnpost();                                                // 10

    // sub_44B600 (job in ecx, player in edx; kind, option on the stack; the socket
    // enchantments CEnchant_SocketMaker / SocketStoneEraser / SocketStoneInserter /
    // UpperReinforce): the owner task, the type, the player's IDs, the option appended to
    // m_listOption and the _Bind_Option_Manager statement of it to m_listQuery. FALSE
    // (asserted) when the statement does not fit.
    BOOL Init(CGObjPC* pPC, int nKind, CInstanceBindingOptionWithItem* pOption);

private:
    // sub_44B840 (__stdcall): the only statement with the only option.
    bool DoWorkThis();
    // sub_44BAA0 (__stdcall): every statement with the option of the same position; false
    // when a statement fails or the lists differ in length.
    bool DoWorkAll();

public:
    DWORD       m_dwOwnerID;    // +28 the object ID of the player
    DWORD       m_dwJID;        // +2C slot 2 of the player
    int         m_nKind;        // +30 BIND_OPTION_KIND_*
    StringList  m_listQuery;    // +34
    OptionList  m_listOption;   // +40
};

C_ASSERT(FIELD_OFFSET(AQ_BindOptionWithItem, m_dwOwnerID) == 0x28);

C_ASSERT(FIELD_OFFSET(AQ_BindOptionWithItem, m_dwJID) == 0x2C);

C_ASSERT(FIELD_OFFSET(AQ_BindOptionWithItem, m_nKind) == 0x30);

C_ASSERT(FIELD_OFFSET(AQ_BindOptionWithItem, m_listQuery) == 0x34);

C_ASSERT(FIELD_OFFSET(AQ_BindOptionWithItem, m_listOption) == 0x40);

C_ASSERT(sizeof(AQ_BindOptionWithItem) == 0x4C);

AQ_JOB_POOL_DECL(AQ_BindOptionWithItem);
