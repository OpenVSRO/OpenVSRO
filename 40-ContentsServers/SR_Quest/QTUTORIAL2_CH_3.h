#pragma once

#include <winsock2.h>
#include <windows.h>

#include "QTutorial2Step3.h"

class IGObj;

// QTUTORIAL2_CH_3.h: the quest QTUTORIAL2_CH_3 (vftable 0xB2C694, 103 slots), a CBasicQuest with
// the overrides 22, 52, 55, 58, 61, 62, 63, 66, 67, 70 and 85 (no members of its own; the
// object is 0xD2A9A8, dynamic initializer sub_87ECC0, chunk 98). The Chinese tutorial step 3:
// the necklace ITEM_CH_NECKLACE_01_A is given with the quest; picking up the necklace near
// NPC_CH_SOLDIER_SO1 (event 12) completes the dialog mission; the reward is the reward block's
// item slots, a helmet by gender and armour type, exp, gold and the inventory expansion. The
// dialog missions lead to QTUTORIAL2_CH_4 (potions, its start).
//
// C130: the slots are the template CQTutorial2Step3 (QTutorial2Step3.h), shared with
// QTUTORIAL2_EU_3 (the same code with other texts). The addresses of this class: 22 vf22
// 0x87F930, 52 0x87F4F0, 55 0x87ED30 (ported from the EU_3 code: only the texts and the
// country differ), 58 0x87F430, 61 sub_87F4B0, 62 sub_87F3F0, 63 sub_885A90, 66 sub_87F2C0, 67
// 0x87EFF0, 70 sub_87F5D0, 85 0x87FFC0; TalkDialogMission sub_880500.
class CQTUTORIAL2_CH_3 : public CQTutorial2Step3<CQTUTORIAL2_CH_3>
{
public:
    explicit CQTUTORIAL2_CH_3(const char* pszCodeName)
        : CQTutorial2Step3<CQTUTORIAL2_CH_3>(pszCodeName)
    {
    }

    // sub_87F200 (player in esi, result in edi): the helmet of the player's gender (147) and
    // armour type (146: 1 clothes, 2 light, else heavy) given (ITEM_CH_M_*_01_HA_A /
    // ITEM_CH_W_CLOTHES_02_HA_A, ITEM_CH_W_LIGHT / HEAVY_01_HA_A); a gender other than 0 / 1
    // gives nothing. TRUE when the WORD result is 1.
    static BOOL GiveHelmet(DWORD* pdwResult, IGObj* pPlayer);

    // The texts of the quest (QTUTORIAL2_CH_3.cpp).
    static const sQTutorial2Step3Text s_Text;
};

// 0xD2A9A8 (dynamic initializer sub_87ECC0, chunk 98).
extern CQTUTORIAL2_CH_3 g_QTUTORIAL2_CH_3;
