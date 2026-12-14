#pragma once
#include <commctrl.h>
#include "Tools/ServiceManager/Framework/ISMPlugin.h"

// A disconnected, in-process host for the real ModulePatch DLL. No SQL or uploads.
struct PatchTestNet : ISMNet {
    BYTE Start(HWND){return 0;} int Shutdown(){return 0;} CMsg* AllocMsg(WORD){return NULL;}
    LONG ReleaseMsg(CMsg*){return 0;} bool SendMsg(CMsg*){return false;}
    bool SendMsgToShardManager(WORD,CMsg*){return false;}
    BYTE SetConnected(BYTE){return 0;} BYTE IsConnected(){return 0;}
    DWORD UpdateLastSendTick(){return 0;} DWORD GetLastSendTick(){return 0;}
    DWORD GetSessionID(){return 0;} IBSNet* GetNetEngine(){return NULL;}
    DWORD GetDivisionManagerSessionID(){return 0;}
};
struct PatchTestArchitecture : ISMServerArchitecture {
    CertModuleList modules;ServerBodyList bodies;CERT_MODULE client;
    PatchTestArchitecture(){memset(&client,0,sizeof(client));client.byID=1;strcpy_s(client.szName,"SR_Client");modules.push_back(&client);}
    CERT_MODULE* FindModuleByName(const char*){return NULL;} CERT_MODULE* FindModuleByID(BYTE id){return id==1?&client:NULL;}
    CERT_MACHINE* FindMachine(DWORD){return NULL;} SERVER_BODY* FindServerBody(WORD){return NULL;}
    SM_SERVER_FACULTY* GetServerFaculty(WORD){return NULL;} SERVER_CORD* FindServerCord(DWORD){return NULL;}
    SM_DIVISION_STATUS* GetDivisionStatus(BYTE){return NULL;} SM_SHARD_STATUS* GetShardStatus(WORD){return NULL;}
    SM_MACHINE_STATUS* GetMachineStatus(DWORD){return NULL;} CERT_SHARD* FindShard(WORD){return NULL;}
    CERT_CONTENT* FindContent(BYTE){return NULL;} CertModuleList* GetModuleList(){return &modules;}
    CertContentList* GetContentList(){return NULL;} CertDivisionList* GetDivisionList(){return NULL;}
    CertFarmList* GetFarmList(){return NULL;} CertFarmContentList* GetFarmContentList(){return NULL;}
    CertShardList* GetShardList(){return NULL;} CertMachineList* GetMachineList(){return NULL;}
    ServerBodyList* GetServerBodyList(){return &bodies;} ServerCordList* GetServerCordList(){return NULL;}
    CertDataSettingList* GetSecurityDescList(){return NULL;} CertDataGroupList* GetSecurityGroupList(){return NULL;}
    CertDataGroupIPList* GetSecurityGroupAssignList(){return NULL;}
    void UpdateRunningState(){} void UpdateDivisionRunningState(){} void UpdateShardRunningState(){}
    void CountServerCords(const WORD*,DWORD* all,DWORD* up,DWORD* down){*all=*up=*down=0;}
    bool IsSecurityGroupAllowed(BYTE,DWORD){return false;} bool HasPermission(const char*){return false;}
    CERT_DATA_GROUP* FindSecurityGroup(BYTE){return NULL;} CERT_DIVISION* GetCurrentDivision(){return NULL;}
    CertContentList* GetCurrentContentList(){return NULL;} BYTE GetShardServiceType(WORD){return 0;}
    void SetShardServiceType(WORD,BYTE){} void CollectServerCords(WORD,ServerCordList*){}
};
inline void __cdecl PatchTestLog(DWORD,const char* text){printf("ModulePatch: %s\n",text);}
inline bool TestModulePatchWindow(HMODULE module,PFN_CREATE_PLUGIN create) {
    INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_TREEVIEW_CLASSES|ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&controls);
    HWND parent=CreateWindowExA(0,"STATIC","ModulePatch regression host",WS_OVERLAPPEDWINDOW,0,0,1100,700,NULL,NULL,GetModuleHandleA(NULL),NULL);
    if(!parent)return false;
    PatchTestNet net;PatchTestArchitecture architecture;sSMCSetting settings;
    char name[MAX_PATH]="ModulePatch";sPluginCreateInfo info={0};
    info.hParent=parent;info.hConsole=GetModuleHandleA(NULL);info.hPlugin=module;
    info.pNet=&net;info.pArch=&architecture;info.pSetting=&settings;info.pszName=name;info.pfnLog=PatchTestLog;
    bool valid=create(&info) && info.pPlugin && IsWindow(info.pPlugin->GetHWnd());
    if(valid) {
        HWND page=info.pPlugin->GetHWnd();
        valid=GetDlgItem(page,100) && GetDlgItem(page,4102) && GetDlgItem(page,4105);
        SendMessageA(page,WM_SIZE,0,MAKELPARAM(1080,640));
        SendMessageA(page,WM_COMMAND,4102,0); // Disconnected reads must return safely.
        DestroyWindow(parent);info.pPlugin->Destroy();
    } else DestroyWindow(parent);
    return valid;
}
