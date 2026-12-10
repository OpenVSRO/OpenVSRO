#pragma once

#include <winsock2.h>
#include <windows.h>

#include "ServerFramework/ServerApp.h"

class CDBSessionMgr;

// CertificationServer: the root of the certification tree (module "Certification" of
// SRO_CERTIFICATION). Unlike the other modules it does not certify itself against a
// certification server: RequestServerCertification is replaced by loading the whole
// architecture from SRO_CERTIFICATION (only bodies and cords with Service = 1), so the
// framework listener, session security, 0x2001/0x2005/0x6005 handling and the window
// (architecture view and log list) work exactly as in the other modules, and 0x6003 is
// answered by the framework's CertArch_OnCertificationRequest. 0x6310 shard updates
// relayed to this body are written back to SRO_CERTIFICATION by the main process.
//
// Server.cfg: the "common" block names this server like in every module
// (certification "<ip>", <port>); the "Certification" block carries the extra keys
// CertificationDBConfig and AccountDBConfig (ODBC connection strings), BillingIP,
// BillingPort, BillingWhitelistIPs, BillingWhitelistHosts and SilkDataHashKey.

// The application object.
class CCertificationServer : public ServerFramework::CServerApp
{
public:
    CCertificationServer();
    virtual ~CCertificationServer();                                            // 0

    // Engine flags 0x33, 100 pending accepts, security mode 3 (as in DownloadServer).
    virtual void SetDefaultEngineConfig();                                      // 3
    // Registers the certification main process as SERVER_TASK_MAIN.
    virtual bool RegisterMainProcessTask();                                     // 7
    // Loads the architecture from the certification database (Service = 1 bodies and
    // cords only), creates the listener on this body's port, sets state 5 and starts
    // the billing pages. There is no certification request of our own.
    virtual bool RequestServerCertification();                                  // 8
    // Stops the billing pages.
    virtual bool OnShutdown();                                                  // 12

public:
    // Value of a key of the module's Server.cfg block, NULL without one.
    static const char* FindConfigValue(const char* pszKey);
};

C_ASSERT(sizeof(CCertificationServer) == 0x494);

// 0x53B784-ish, g_pServerApp.
extern CCertificationServer g_CertificationServer;

// DB pools of this module (created in RequestServerCertification).
extern CDBSessionMgr* g_pCertificationDBSession;
extern CDBSessionMgr* g_pAccountDBSession;
