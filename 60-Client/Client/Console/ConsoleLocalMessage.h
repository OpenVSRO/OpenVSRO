#pragma once

class CMsgStreamBuffer;

// IFConsole.cpp: the client-side delivery of messages the console builds itself (the ghost-user cheat,
// SpawnGhostUsers 0x8AD030). A group-spawn stream (message 0x3019) is applied here with the console's own
// copy of CNetProcessIn::ProcessObjectList; any other message goes to the current process.

// 0x53BBA0: message 0x3019 -> ProcessConsoleObjectList, else the current process's message handler
// (CObjChild slot 6).
void DispatchConsoleMessage(CMsgStreamBuffer* pMsg);

// 0x53BB00: a group-spawn stream (kind byte; 1: WORD count + spawn records, 2: WORD count + despawn
// records; 0 asserts "byListSub").
void ProcessConsoleObjectList(CMsgStreamBuffer* pList);

// 0x53BAA0: one despawn record: the object of the DWORD id leaves (CIGIDObject::Despawn(0)).
void DespawnConsoleObject(CMsgStreamBuffer* pList);
