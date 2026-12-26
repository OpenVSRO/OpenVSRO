#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/NetEngine.h"
#include "Tools/ServiceManager/Framework/ISMNet.h"

class CTask;

enum
{
    // The console's task (CSMProcess), like the servers' SERVER_TASK_MAIN (dword_4AA884).
    SMC_TASK_MAIN               = 0x01000000,
    // Interval of the console's timer (0x2007): user counts and keep-alive.
    SMC_TIMER_PERIOD            = 1666,
    // A keep-alive (0x2002) goes out when nothing was sent for this long.
    SMC_KEEPALIVE_INTERVAL      = 5000,
};

// The console's connection to the division manager (the global g_SMNet at 0x4ED6F0, 0x3E8
// bytes, vftable 0x4951D4): the network engine and the session.
class CSMNet : public ISMNet
{
public:
    // sub_421860 (the dynamic initializer of the global)
    CSMNet() {}

    virtual BYTE Start(HWND hWnd);                                          // 0
    virtual int Shutdown();                                                 // 1
    virtual CMsg* AllocMsg(WORD wOpcode);                                   // 2
    virtual LONG ReleaseMsg(CMsg* pMsg);                                    // 3
    virtual bool SendMsg(CMsg* pMsg);                                       // 4
    virtual bool SendMsgToShardManager(WORD wShardID, CMsg* pMsg);          // 5
    virtual BYTE SetConnected(BYTE bConnected);                             // 6
    virtual BYTE IsConnected();                                             // 7
    virtual DWORD UpdateLastSendTick();                                     // 8
    virtual DWORD GetLastSendTick();                                        // 9
    virtual DWORD GetSessionID();                                           // 10
    virtual IBSNet* GetNetEngine();                                         // 11
    virtual DWORD GetDivisionManagerSessionID();                            // 12

public:
    CNetEngine  m_NetEngine;            // +4
    CTask*      m_pTask;                // +4E4  the CSMProcess task
    DWORD       m_dwSessionID;          // +4E8  the division manager
    BYTE        m_bConnected;           // +4EC
    DWORD       m_dwLastSendTick;       // +4F0
};

// 0x4ED6F0 and the pointer the plugins get (dword_4ED000, set by Start).
extern CSMNet g_SMNet;
extern ISMNet* g_pSMNet;
