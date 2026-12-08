#pragma once

// EventActionScript.h: the event action script loader of the GM console's "EventOn" command
// (sro_client 0x4F3310, a free function; the name is ours).

// 0x4F3310 (cdecl): reads the UTF-16 event action script pszFile ([Name], [Schedule] and [Command]
// sections, tab-separated) into a local ED_Job (its schedule and one ShowMessage or one or more
// SpawnObject actions) and checks it. Nothing is kept or sent: 1 when the file parsed and named a job,
// else 0 (a missing / empty file, an unclosed comment, an unknown or misplaced word).
int LoadEventActionScript(const char* pszFile);
