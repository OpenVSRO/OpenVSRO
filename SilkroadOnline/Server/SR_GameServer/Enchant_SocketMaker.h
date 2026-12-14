#pragma once

#include "SR_GameServer/Enchant_EnchantAvatarItem.h"

// EnchantSocket.cpp: the socket enchantments of a player (RTTI CEnchant_SocketMaker,
// CEnchant_SocketStoneEraser, CEnchant_SocketStoneInserter; 0x48 bytes each, the socket index
// at +44). The maker and the eraser keep their items in the five entries of the object itself
// (+08: entry 0 the target, entry 1 the stone the request handler finds in the inventory); the
// inserter uses the make-stuff entries of the player like the other enchantments. Every change
// of a socket goes to the database through an AQ_BindOptionWithItem.

// The results of the socket operations.
enum
{
    SOCKET_ERR_INVALID_SLOT     = 0x6C06,   // an inventory slot or a socket out of range
    SOCKET_ERR_NO_TARGET        = 0x6C07,
    SOCKET_ERR_NO_STONE         = 0x6C08,
    SOCKET_ERR_SOCKETS_FULL     = 0x6C09,   // as many sockets as the reference allows
    SOCKET_ERR_NO_SOCKETS       = 0x6C0A,   // the reference allows no socket
    SOCKET_ERR_SOCKET_EXISTS    = 0x6C0B,
    SOCKET_ERR_SAME_STONE       = 0x6C0C,   // a stone of this reference object is inserted
    SOCKET_ERR_NO_SOCKET        = 0x6C0D,
    SOCKET_ERR_STONE_KIND       = 0x6C0E,   // the stone does not fit the item kind
    SOCKET_ERR_SOCKET_USED      = 0x6C0F,
    SOCKET_ERR_DEGREE           = 0x6C10,   // the item's degree is below the stone's
    SOCKET_ERR_SOCKET_EMPTY     = 0x6C11,
    SOCKET_ERR_ENTRY_USED       = 0x6C12,
    SOCKET_ERR_WRONG_ITEM       = 0x6C13,
};

// ---------------------------------------------------------------------------------------------
// CEnchant_SocketMaker (vftable 0xAF693C; ctor sub_5044D0): a new empty socket.

class CEnchant_SocketMaker : public CEnchant
{
public:
    // sub_5044D0 (object in eax; player, socket pushed).
    CEnchant_SocketMaker(CGObjPC* pPC, BYTE bySocket);

    // sub_504520 (identical code folded with the eraser): an equipment into entry 0 of the
    // object.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_SocketMaker::vf01 (0x5045C0): the socket count of the target is below the
    // reference's Params[15] and the socket is new; then slot 9.
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // sub_504810 (identical code folded with the eraser): CEnchant::ConsumeItems on the entries
    // of the object.
    virtual void ConsumeItems(BOOL bWithTarget);                            // 2
    // CEnchant_SocketMaker::vf04 (0x504580): the target, the stone, a socket allowed.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    // 0x504D00 (identical code folded): 100.
    virtual int GetSuccessRatio();                                          // 6
    virtual int SumSuccessRatio();                                          // 7 0x504D00
    // CEnchant_SocketMaker::vf09 (0x504650): a new binding option (type 1) for the socket.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9

    // sub_5048E0 (__stdcall): the first socket maker 3-3-11-10 of the inventory goes to entry 1.
    WORD FindStone();

public:
    BYTE        m_bySocket;         // +44
};

C_ASSERT(sizeof(CEnchant_SocketMaker) == (sizeof(void*) == 8 ? 144 : 0x48));

// ---------------------------------------------------------------------------------------------
// CEnchant_SocketStoneEraser (vftable 0xAF6974; ctor sub_504990): empties a socket.

class CEnchant_SocketStoneEraser : public CEnchant
{
public:
    // sub_504990 (object in eax; player, socket pushed).
    CEnchant_SocketStoneEraser(CGObjPC* pPC, BYTE bySocket);

    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0 sub_504520
    // CEnchant_SocketStoneEraser::vf01 (0x504A00): the socket holds a stone; then slot 9.
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    virtual void ConsumeItems(BOOL bWithTarget);                            // 2 sub_504810
    // CEnchant_SocketStoneEraser::vf04 (0x5049E0): the target and the stone.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    virtual int GetSuccessRatio();                                          // 6 0x504D00
    virtual int SumSuccessRatio();                                          // 7 0x504D00
    // CEnchant_SocketStoneEraser::vf09 (0x504A50): the option of the socket back to 0.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9

    // sub_504C00 (__stdcall): the first socket eraser 3-3-11-9 of the inventory goes to entry 1.
    WORD FindStone();

public:
    BYTE        m_bySocket;         // +44
};

C_ASSERT(sizeof(CEnchant_SocketStoneEraser) == (sizeof(void*) == 8 ? 144 : 0x48));

// ---------------------------------------------------------------------------------------------
// CEnchant_SocketStoneInserter (vftable 0xAF69AC; ctor sub_504CB0): a stone into a socket.

class CEnchant_SocketStoneInserter : public CEnchant
{
public:
    // sub_504CB0 (object in eax; player, socket pushed).
    CEnchant_SocketStoneInserter(CGObjPC* pPC, BYTE bySocket);

    // CEnchant_SocketStoneInserter::vf00 (0x504D10): an equipment to entry 0, a 3-3-11-8 stone
    // to entry 1 of the player.
    virtual WORD SetItem(DWORD dwSlot, CGItem* pItem);                      // 0
    // CEnchant_SocketStoneInserter::vf01 (0x504DC0): slot 4, then slot 9.
    virtual WORD Execute(DWORD* pdwFlags);                                  // 1
    // CEnchant::vf04_wrap (0x504DB0): CEnchant::CheckItems.
    virtual WORD CheckItems();                                              // 4
    virtual WORD Slot05();                                                  // 5 0x506380
    virtual int GetSuccessRatio();                                          // 6 0x504D00
    virtual int SumSuccessRatio();                                          // 7 0x504D00
    // CEnchant_SocketStoneInserter::vf09 (0x504E00): the option of the socket from the magic
    // option group of the stone.
    virtual WORD BlessItem(DWORD* pdwFlags);                                // 9

public:
    BYTE        m_bySocket;         // +44
};

C_ASSERT(sizeof(CEnchant_SocketStoneInserter) == (sizeof(void*) == 8 ? 144 : 0x48));
