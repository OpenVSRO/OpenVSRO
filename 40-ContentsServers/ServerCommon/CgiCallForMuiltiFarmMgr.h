#pragma once

#include <winsock2.h>
#include <windows.h>
#include <string>
#include "BSLib/SingletonT.h"

// CgiCallForMuiltiFarmMgr.h (SR_GameServer, 0x69DA90 .. 0x69DFB0 and 0x6A1060 .. 0x6A1BF0):
// CCgiCallForMuiltiFarmMgr (vftable 0xB08FC4, 0x20 bytes, base CSingletonT; the singleton
// g_pCgiCallForMuiltiFarmMgr 0xD6AA04): HTTP calls to the billing web server of a multi-farm
// setup. The shard manager's copy of the class (only HttpGet / CheckBillingServerState) is
// SR_ShardManager\CgiCallForMuiltiFarmMgr.h. The owner sets m_strBaseURL (the directory of the
// .asp pages, with a trailing '/'; MainProcess.cpp, SetBaseURL).
class CCgiCallForMuiltiFarmMgr : public CSingletonT<CCgiCallForMuiltiFarmMgr>
{
public:
    // sub_6A0F30 (the constructor of the static object g_CgiCallForMuiltiFarmMgr 0xD16C2C,
    // its dynamic initializer; chunk 111): a second object asserts; sets
    // g_pCgiCallForMuiltiFarmMgr, the base URL empty.
    CCgiCallForMuiltiFarmMgr();
    // CCgiCallForMuiltiFarmMgr::dtor (0x6A0FE0, scalar deleting 0x6A0FC0; chunk 111): the base
    // URL, then g_pCgiCallForMuiltiFarmMgr NULL (the game server's own copy of the shard
    // manager's 0x48C630).
    virtual ~CCgiCallForMuiltiFarmMgr();                                    // 0

    // sub_6A1060 (__stdcall manager, URL in edx; CMainProcess's shard info 0x3C06, C111): the
    // base URL takes the text. 1 (the caller ignores it).
    BOOL SetBaseURL(const char* pszURL);                                    // 0x6A1060

    // sub_6A1090 (URL in eax; buffer, elapsed pushed): reads the page at pszURL into pBuffer
    // (at most 255 bytes, 0-terminated); pdwElapsed gets the time in ms. FALSE when the page
    // cannot be opened, is empty or does not fit.
    static BOOL HttpGet(const char* pszURL, char* pBuffer, DWORD* pdwElapsed);
    // sub_6A11E0 (__stdcall this; AQ_GDBSelector::Init): GET <base>billing_serverstate.asp;
    // TRUE when the page answers 1 (atol). FALSE (logged) otherwise; an empty base URL logs the
    // silk data text.
    BOOL CheckBillingServerState();
    // sub_6A1330 (string in esi; delimiter, left, right pushed): the text before the first
    // chDelim goes to strLeft, the text after it to strRight (strRight may be strText itself).
    // FALSE, both untouched, without the delimiter.
    static BOOL SplitAt(const std::string& strText, char chDelim, std::string& strLeft,
                        std::string& strRight);
    // sub_6A1450 (string in ecx; values, what pushed): an answer "1:<a>,<b>,<c>..." - the code
    // before ':' must be "1", then the three values (atol) go to anValues; the text is
    // consumed up to the third value ("<c>..." stays). FALSE (logged with pszWhat) for another
    // code or fewer than three values.
    static BOOL ParseResult(std::string& strText, int* anValues, const char* pszWhat);
    // sub_6A1750 (pnSilkGift in ecx, pnSilkPoint in edx; manager, JID, pnSilk pushed;
    // AQ_GDBSelector::Execute): GET <base>billing_silkdatacall.asp?JID=<JID>. A negative answer
    // is an error code (logged); otherwise the three values and an MD5 of them (with the JID
    // and a fixed key) are checked. The three values are zeroed first and set on success.
    // FALSE (logged) otherwise.
    BOOL GetSilkData(DWORD dwJID, int* pnSilk, int* pnSilkGift, int* pnSilkPoint);

public:
    std::string     m_strBaseURL;   // +04
};

C_ASSERT(sizeof(CCgiCallForMuiltiFarmMgr) == 0x20);

// 0xD6AA04 (also declared in SR_GameServer\GameServerExtern.h).
#define g_pCgiCallForMuiltiFarmMgr (CSingletonT<CCgiCallForMuiltiFarmMgr>::ms_pInstance)
