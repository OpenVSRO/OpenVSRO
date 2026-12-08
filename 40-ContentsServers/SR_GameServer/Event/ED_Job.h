#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <vector>
#include "ClientNet/ED_POS.h"
#include "ClientNet/ED_Action.h"

class CMsg;

// The jobs of the event daemon (part 44): a GM registers a named job (GM command 21, 0x7010)
// whose actions spawn objects (EDA_SpawnGObj) or show texts (EDA_ShowMsg). The stream of a job
// starts with the version 100; each action is preceded by its type BYTE.
// ED_POS (the position of an action; sub_5229A0 reads it, sub_5226B0 writes it), the action types
// and the ED_Action root are shared with the client (20-Framework/ClientNet).

