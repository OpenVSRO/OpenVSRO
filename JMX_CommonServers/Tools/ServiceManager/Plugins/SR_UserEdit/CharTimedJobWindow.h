#pragma once

#include "ServerFramework/Win32Dialog.h"
#include <map>
#include <string>

namespace ServerFramework { class CMassiveMsg; }

struct CharTimedJobData
{
    DWORD jobID;
    LONG timeToKeep;
    LONG data[8];
};

class CCharTimedJobWindow : public ServerFramework::CWin32Dialog
{
public:
    CCharTimedJobWindow();
    virtual ~CCharTimedJobWindow();

    bool Create(HINSTANCE instance, HWND parent);
    void Destroy();
    void ResetControls();
    void OnQueryReply(ServerFramework::CMassiveMsg& message);

private:
    struct Row
    {
        BYTE category;
        CharTimedJobData value;
    };

    typedef std::map<DWORD, Row> JobRows;

    LRESULT OnSize(WPARAM, LPARAM);
    LRESULT OnQuery(WPARAM, LPARAM);
    LRESULT OnNotify(WPARAM, LPARAM);
    void OnContextMenu(int control);
    void EnableQuery(bool enabled);
    void Clear();
    static std::string DescribeJob(Row& row);

    HWND m_shards;
    HWND m_jobs;
    WORD m_shard;
    std::string m_character;
    JobRows m_rows;
};
