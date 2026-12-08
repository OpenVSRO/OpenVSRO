#pragma once

#include <winsock2.h>
#include <windows.h>

#include "QTutorial2Step3.h"

class IGObj;

// QTUTORIAL2_EU_3.h: the quest QTUTORIAL2_EU_3 (vftable 0xB2D054, 103 slots; the object
// 0xD2CA78, dynamic initializer sub_885490, template Q001). The European tutorial step 3: the
// code of QTUTORIAL2_CH_3 (the template CQTutorial2Step3, C130) with ITEM_EU_NECKLACE_01_A,
// NPC_EU_ACCESSORY / NPC_EU_ADVICE3, the QTUTORIAL2_EU_* texts, country 1 and the European
// helmets. Its own addresses: 22 vf22 0x885C40, 52 0x885B60, 55 0x885500, 58 0x885AE0, 67
// 0x8857C0, 85 0x8862D0; TalkDialogMission sub_886810; the slots 61 / 62 / 66 / 70 point at
// CQTUTORIAL2_CH_3's code, 63 at sub_885A90 (this .obj).
class CQTUTORIAL2_EU_3 : public CQTutorial2Step3<CQTUTORIAL2_EU_3>
{
public:
    explicit CQTUTORIAL2_EU_3(const char* pszCodeName)
        : CQTutorial2Step3<CQTUTORIAL2_EU_3>(pszCodeName)
    {
    }

    // sub_8859D0 (result in edi, player in esi; template Q035): the helmet of the player's
    // gender (147) and armour type (146: 9 clothes, 10 light, else heavy) given
    // (ITEM_EU_M / W_CLOTHES / LIGHT / HEAVY_01_HA_A); a gender other than 0 / 1 gives nothing.
    // TRUE when the WORD result is 1.
    static BOOL GiveHelmet(DWORD* pdwResult, IGObj* pPlayer);

    // The texts of the quest (QTUTORIAL2_EU_3.cpp).
    static const sQTutorial2Step3Text s_Text;
};

// The global object (0xD2CA78; dynamic initializer sub_885490, template Q001).
extern CQTUTORIAL2_EU_3 g_QTUTORIAL2_EU_3;
