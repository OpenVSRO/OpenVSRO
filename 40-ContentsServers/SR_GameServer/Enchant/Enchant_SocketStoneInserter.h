#pragma once

#include <winsock2.h>
#include <windows.h>

// GObjPC_MakeStuff.cpp: the enchant requests of a player and the make-stuff steps of the
// player's tick (CGObjPC::vf415). A request checks the items with a temporary enchant object
// and stores them in the make-stuff block (CGObjPC +0x2210: +01 the kind, +02 active, +06,
// +0A the steps, +0E the steps done, +00 the socket); the tick then creates the enchant again
// and runs it.

class CGItem;
class CGObjPC;
class CMsg;

// The make-stuff kinds (PC_MAKESTUFF_STATE::by01, the kind byte of the requests).
enum
{
    MAKESTUFF_KIND_REINFORCE        = 3,    // CEnchant_Reinforce
    MAKESTUFF_KIND_MAGIC_STONE      = 4,    // CEnchant_EnchantMagicStone
    MAKESTUFF_KIND_ATTR_STONE       = 5,    // CEnchant_EnchantAttrStone
    MAKESTUFF_KIND_AVATAR           = 7,    // CEnchant_EnchantAvatarItem
    MAKESTUFF_KIND_UPPER_REINFORCE  = 8,    // CEnchant_UpperReinforce
    MAKESTUFF_KIND_SOCKET_INSERT    = 9,    // CEnchant_SocketStoneInserter
    // The socket request uses 8 for the socket maker and 10 for the socket stone eraser.
    MAKESTUFF_KIND_SOCKET_MAKE      = 8,
    MAKESTUFF_KIND_SOCKET_ERASE     = 10,
};

