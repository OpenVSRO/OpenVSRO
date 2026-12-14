#include "PunishmentMail.h"

#include <mbstring.h>
#include <stdio.h>
#include <string.h>

#include "ServerFramework/ServerConfig.h"
#include "PunishmentUtil.h"
#include "SR_UserPunishment.h"

// The token buffer of Load (String1, 1 KB).
enum
{
    UP_MAIL_TOKEN_SIZE  = 1024,
    // The buffer of the mail text in Send.
    UP_MAIL_TEXT_SIZE   = 0xC800,
};

// 0x10006D10
CPunishmentMail::CPunishmentMail()
{
    m_hMailSender = NULL;
    m_pfnSendMail = NULL;
}

// 0x10006D90
CPunishmentMail::~CPunishmentMail()
{
    Release();
}

// 0x10007930
void CPunishmentMail::ClearBlindCopies()
{
    m_listBlindCopy.clear();
}

// 0x10006E30
void CPunishmentMail::Release()
{
    ClearBlindCopies();
    for (UPMailTemplateList::iterator it = m_listTemplate.begin(); it != m_listTemplate.end();
         ++it)
    {
        delete *it;
    }
    m_listTemplate.clear();
    if (m_hMailSender)
    {
        FreeLibrary(m_hMailSender);
        // The module handle is kept.
        m_pfnSendMail = NULL;
    }
}

// 0x10006FB0
void CPunishmentMail::Load(HWND hOwner)
{
    char szPath[MAX_PATH];
    sprintf_s(szPath, MAX_PATH, "%s\\MailSender.dll", g_pSMSetting->szCurrentDir);
    m_hMailSender = LoadLibraryA(szPath);
    if (!m_hMailSender)
    {
        SMLog(SM_LOG_FATAL, "cannot load MailSender.dll : sending email is disabled");
        return;
    }
    m_pfnSendMail = (PFN_SEND_MAIL)GetProcAddress(m_hMailSender, "SendMail");
    if (!m_pfnSendMail)
    {
        SMLog(SM_LOG_FATAL, "cannot find SendMail Procedure : sending email is disabled");
        return;
    }
    m_hOwner = hOwner;

    char szConfig[MAX_PATH];
    sprintf_s(szConfig, MAX_PATH, "%s\\SMC_Punishment.cfg", g_pSMSetting->szCurrentDir);
    char* pszConfig = File_ReadText(szConfig);
    if (!pszConfig)
    {
        SMLog(SM_LOG_FATAL, "cannot open SMC_Punishment.cfg : sending email is disabled");
        return;
    }

    char szToken[UP_MAIL_TOKEN_SIZE];
    const char* pszPos = Cfg_ReadNextToken(pszConfig, szToken);
    if (!pszPos)
    {
        operator delete(pszConfig);
        return;
    }
    for (;;)
    {
        if (!_stricmp(szToken, "Email_Originator"))
        {
            if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)))
                goto ParseError;
            m_strOriginator.assign(szToken, strlen(szToken));
        }
        else if (!_stricmp(szToken, "Email_Recipient_BlindCopy"))
        {
            if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)) || _stricmp(szToken, "{"))
                goto ParseError;
            while ((pszPos = Cfg_ReadNextToken(pszPos, szToken)) != NULL)
            {
                if (!_stricmp(szToken, "}"))
                    break;
                m_listBlindCopy.push_back(std::string(szToken, strlen(szToken)));
            }
        }
        else if (!_stricmp(szToken, "Email_Template"))
        {
            if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)) || _stricmp(szToken, "{"))
                goto ParseError;
            while ((pszPos = Cfg_ReadNextToken(pszPos, szToken)) != NULL)
            {
                if (!_stricmp(szToken, "}"))
                    break;
                // A template whose block is broken is freed (the binary keeps it).
                UP_MAIL_TEMPLATE* pTemplate = new UP_MAIL_TEMPLATE;
                pTemplate->strName.assign(szToken, strlen(szToken));
                if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)) || _stricmp(szToken, "{"))
                {
                    delete pTemplate;
                    goto ParseError;
                }
                if ((pszPos = Cfg_ReadNextToken(pszPos, szToken)) != NULL)
                {
                    while (_stricmp(szToken, "}"))
                    {
                        if (!_stricmp(szToken, "subject"))
                        {
                            if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)))
                            {
                                delete pTemplate;
                                goto ParseError;
                            }
                            pTemplate->strSubject.assign(szToken, strlen(szToken));
                        }
                        else if (!_stricmp(szToken, "text"))
                        {
                            if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)))
                            {
                                delete pTemplate;
                                goto ParseError;
                            }
                            sprintf_s(szPath, MAX_PATH, "%s\\%s", g_pSMSetting->szCurrentDir,
                                      szToken);
                            char* pszText = File_ReadText(szPath);
                            if (!pszText)
                            {
                                SMLog(SM_LOG_FATAL, "cannot read text file : %s", szToken);
                            {
                                delete pTemplate;
                                goto ParseError;
                            }
                            }
                            pTemplate->strText.assign(pszText, strlen(pszText));
                            operator delete(pszText);
                        }
                        if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)))
                            break;
                    }
                }
                m_listTemplate.push_back(pTemplate);
            }
        }
        if (!(pszPos = Cfg_ReadNextToken(pszPos, szToken)))
        {
            operator delete(pszConfig);
            return;
        }
    }

ParseError:
    SMLog(SM_LOG_FATAL, "email template parsing error");
    operator delete(pszConfig);
    Release();
}

// 0x100075C0
void CPunishmentMail::ReplaceAll(char* pszText, const char* pszFind, const char* pszReplace)
{
    size_t nFind = strlen(pszFind);
    size_t nReplace = strlen(pszReplace);
    // The end is taken again after each replacement (the original keeps that of the original
    // text: after a shortening replacement the scan went on into the old tail of the buffer).
    const char* pszEnd = pszText + strlen(pszText);
    for (char* psz = pszText; psz < pszEnd; psz += lstrlenA(psz) + 1)
    {
        for (unsigned char* pFound = _mbsstr((unsigned char*)psz, (const unsigned char*)pszFind);
             pFound; pFound = _mbsstr(pFound + nReplace, (const unsigned char*)pszFind))
        {
            psz = (char*)pFound + nReplace;
            // The original moves the tail with memcpy (VC++ 2005's copes with the overlap).
            memmove(pFound + nReplace, pFound + nFind, strlen((char*)pFound) - nFind + 1);
            memcpy(pFound, pszReplace, nReplace);
            pszEnd = pszText + strlen(pszText);
        }
    }
}

// 0x10007690
void CPunishmentMail::Send(UP_MAIL_TEMPLATE* pTemplate, const char* pszUserID,
                           const char* pszBlockStart, const char* pszRecipient,
                           const char* pszBlockEnd)
{
    std::string strBlindCopy;
    for (UPStringList::iterator it = m_listBlindCopy.begin(); it != m_listBlindCopy.end(); ++it)
    {
        if (strBlindCopy.size() > 0)
            strBlindCopy.append(";", 1);
        strBlindCopy.append(it->c_str(), strlen(it->c_str()));
    }
    char* pszText = (char*)operator new(UP_MAIL_TEXT_SIZE);
    strcpy_s(pszText, UP_MAIL_TEXT_SIZE, pTemplate->strText.c_str());
    ReplaceAll(pszText, "<!USERID>", pszUserID);
    ReplaceAll(pszText, "<!BLOCK_START_TIME>", pszBlockStart);
    ReplaceAll(pszText, "<!BLOCK_END_TIME>", pszBlockEnd);
    m_pfnSendMail(m_strOriginator.c_str(), pszRecipient, strBlindCopy.c_str(),
                  pTemplate->strSubject.c_str(), pszText);
    operator delete(pszText);
}
