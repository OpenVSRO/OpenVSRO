#include "CertificationServer.h"

#include <map>
#include <string>

#include "BSLib/BSDebug.h"
#include "BSLib/DB/Database.h"
#include "BillingServer.h"
#include "CertDB.h"
#include "CertificationMainProcess.h"
#include "ServerFramework/ServerConfig.h"
#include "ServerFramework/ServerDataExtern.h"
#include "ServerFramework/ServerProcess.h"

using namespace ServerFramework;

CCertificationServer g_CertificationServer;

CDBSessionMgr* g_pCertificationDBSession = NULL;
CDBSessionMgr* g_pAccountDBSession = NULL;

const char* CCertificationServer::FindConfigValue(const char* pszKey)
{
    std::string strKey(pszKey);
    std::map<std::string, std::string>::iterator it = g_ServerGlobals.mapExtra.find(strKey);
    if (it == g_ServerGlobals.mapExtra.end())
        return NULL;
    return it->second.c_str();
}

CCertificationServer::CCertificationServer()
{
}

CCertificationServer::~CCertificationServer()
{
}

void CCertificationServer::SetDefaultEngineConfig()
{
    m_EngineParam.aSocket[0].nSendQueueLimit = -1;
    m_EngineParam.aSocket[1].nSendQueueLimit = -1;
    m_EngineParam.dwFlags = 0x33;
    m_EngineParam.nAcceptCount = 100;
    m_EngineParam.dwMaxConnectTime = 60;
    MEMORYSTATUS status;
    GlobalMemoryStatus(&status);
    m_EngineParam.dwFileCacheLimit = (DWORD)(status.dwTotalPhys >> 2);
    m_EngineParam.dw8C = 0x112;
    m_EngineParam.dw90 = 0x201;
    m_EngineParam.aSocket[1].dwSendMode = 1;
    m_EngineParam.aSocket[0].dwSendMode = 0;
    m_EngineParam.nSendFileType = 2;
    m_EngineParam.nRecvFileType = 1;
    m_EngineParam.bSecurityMode = 3;
}

bool CCertificationServer::RegisterMainProcessTask()
{
    BSInstallSETranslator();
    return g_pBSNet->RegisterProactor(SERVER_TASK_MAIN, NULL,
                                      &CCertificationMainProcess::classCCertificationMainProcess,
                                      NULL)
        && g_pBSNet->StartProactorWorkers(SERVER_TASK_MAIN, 1, 0, 0, 0, NULL) != FALSE;
}

// Connections per database.
static const int CERTIFICATION_DB_SESSION_COUNT = 30;

// The certification server is the root: there is nobody to certify against. Load the
// architecture from SRO_CERTIFICATION instead (the framework then treats this module
// exactly like every other one: listener, architecture view, status broadcasts), switch
// to state 5 (in service) and start the billing pages.
bool CCertificationServer::RequestServerCertification()
{
    const char* pszCertDB = FindConfigValue("CertificationDBConfig");
    if (!pszCertDB)
    {
        LogPrintf(0x2000000, "CertificationDBConfig required !!!");
        return false;
    }
    if (!CDatabase::InitEnvironment(pszCertDB))
    {
        LogPrintf(0x2000000, "cannot initialize DB environment");
        return false;
    }
    g_pCertificationDBSession = CDatabase::CreateSession(CERTIFICATION_DB_SESSION_COUNT, NULL);
    if (!g_pCertificationDBSession)
    {
        LogPrintf(0x2000000, "cannot connect DB");
        return false;
    }
    LogPrintf(0, "DB Connected.");

    const char* pszAccountDB = FindConfigValue("AccountDBConfig");
    if (pszAccountDB)
    {
        g_pAccountDBSession = CDatabase::CreateSession(CERTIFICATION_DB_SESSION_COUNT, pszAccountDB);
        if (!g_pAccountDBSession)
            LogPrintf(0x2000000, "cannot connect to account DB : billing_silkdatacall answers -1");
        else
            LogPrintf(0, "Account DB Connected Successfully");
    }

    if (!CertDB_LoadArchitecture(g_pCertificationDBSession))
    {
        return false;
    }
    LogPrintf(0, "certification architecture loaded: %d modules, %d bodies, %d cords",
              (int)g_pCertModuleList->size(), (int)g_pServerBodyList->size(),
              (int)g_pServerCordList->size());

    if (!CreateListener())
    {
        return false;
    }

    SetServerState(5);
    BillingServer_Start();
    return true;
}

bool CCertificationServer::OnShutdown()
{
    BillingServer_Stop();
    return true;
}
