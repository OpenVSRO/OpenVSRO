#pragma once

#include "BasicQuest.h"
#include "QArchemy.h"

// QNO_RM_ARCHEMY_8.h: the quests QNO_RM_ARCHEMY_4 .. QNO_RM_ARCHEMY_8, CBasicQuests with a vftable
// of their own each. The plan (files.tsv, low confidence) puts the range 0x9108B0 .. 0x9135C0 of
// all five classes into one object file, QNO_RM_ARCHEMY_8.cpp. C140 porter: CQArchemy quests
// (QArchemy.h; vf22 0x910E40 / 0x9116D0 / 0x911F60 / 0x9127F0 / 0x913080, slot 63
// sub_9108B0, vf55 template Q005).

QARCHEMY_CLASS(CQNO_RM_ARCHEMY_4)
QARCHEMY_CLASS(CQNO_RM_ARCHEMY_5)
QARCHEMY_CLASS(CQNO_RM_ARCHEMY_6)
QARCHEMY_CLASS(CQNO_RM_ARCHEMY_7)
QARCHEMY_CLASS(CQNO_RM_ARCHEMY_8)

// The global objects (dynamic initializers sub_910B40, sub_9113D0, sub_911C60, sub_9124F0,
// sub_912D80; the exit functions sub_910AF0 .. sub_912D30 run CBasicQuest::dtor).
extern CQNO_RM_ARCHEMY_4 g_QNO_RM_ARCHEMY_4;     // 0xD63618
extern CQNO_RM_ARCHEMY_5 g_QNO_RM_ARCHEMY_5;     // 0xD63B90
extern CQNO_RM_ARCHEMY_6 g_QNO_RM_ARCHEMY_6;     // 0xD64108
extern CQNO_RM_ARCHEMY_7 g_QNO_RM_ARCHEMY_7;     // 0xD64680
extern CQNO_RM_ARCHEMY_8 g_QNO_RM_ARCHEMY_8;     // 0xD64BF8
