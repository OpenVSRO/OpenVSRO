#pragma once

#include "CIFStatic.h"
#include "BSLib/PoolStl.h"    // LWString

class CPSTitle;
class CIFOListCtrl;
struct SGWndRuntimeClass;
struct SShardInfo;

// Not in the original: the server list of the title screen with four columns, as
//
//     Ping | Server | Located In | Status
//
// - Ping: a dot in the colour of the ping server's latency (green, yellow, orange, red; grey
//   while unknown) in place of the "N ms" text.
// - Located In: a flag drawn in code (no Media.pk2 files). The country is a tag at the end of the
//   shard's name: "Zelos#EU" shows as "Zelos" with the EU flag ("Zelos#EU#$T" with the test tag too).
//   A code without a drawn flag shows as its two letters.
// - The header row and the column lines are drawn over the list, which moves down one row (12
//   rows shown instead of 13). The window is 60 pixels wider (300) for room between the columns.
//
// Only CPSTitle's server list changes; the shard list packet and the login are the original ones
// (the login still names the shard by its id).
namespace ServerListExtra
{
    // CPSTitle::OnCreate, in place of the list's AddColumn calls: the window 60 pixels wider (its
    // picture in three slices), the list down by the header, the columns and the overlay.
    void Attach(CPSTitle* pTitle, CIFOListCtrl* pList, CIFWnd* pWindow, CIFWnd* pSlider);
    // CPSTitle::LayoutLoginControls, after the window is placed: centred again (60 pixels wider).
    void OnLayout(CIFWnd* pWindow);
    // CPSTitle::SServerEntry::AssignShard (the end): the location tag cut off the display name.
    void OnShard(const SShardInfo& shard, LWString* pDisplayName);
    // The ping column shows a dot (PopulateServerList leaves its text empty).
    bool DrawsPing();
}

// The overlay over the server list: the header, the column lines, the dots and the flags. 1 x 1 at
// the window's corner, so it takes no clicks; it draws at the list's position.
class CIFServerListDecor : public CIFStatic
{
public:
    virtual void* GetClassMetadataAddress();
    virtual int GetClassMetadataValue();
    virtual ~CIFServerListDecor();
    virtual void* GetSharedDispatchMetadata();
    virtual int DispatchEnabledPhases();

    CIFServerListDecor();
    static CIFServerListDecor* CreateObject();
    static void DestroyObject(CIFServerListDecor* pObject);

private:
    CIFServerListDecor(const CIFServerListDecor&);
    CIFServerListDecor& operator=(const CIFServerListDecor&);
};

extern SGWndRuntimeClass g_CIFServerListDecorRuntimeClass;
