#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LString, LWString
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"

class CSOItem;
struct SGWndRuntimeClass;

// Not in the original: item links in the chat (build option CLIENT_CHAT_ITEM_LINK).
//
// - Alt + left click on an inventory or equipment item (while no storage, pet, exchange or alchemy
//   window takes the item) puts "<name>" into a chat input: the global chat window's while it is
//   open, else the chat window's. The name is the tooltip's ("Blade (+7)"), its spaces no-break spaces, so that
//   the chat board never wraps a link.
// - Sending, every "<name>" of a linked item becomes its code: "{L" + the item's data (record id,
//   plus, stat rolls, durability, magic parameters, sockets, advanced plus) in a compact varint
//   form, base64url + "}". ASCII only, so it goes through the narrow chat text as it is. The server
//   cuts a chat text to 128 bytes (CGObjChar::ReadChatText): a line longer than that with its codes
//   is not sent.
// - Every shown chat line (CNetProcessIn::ShowChatMessage, the own line too) has its codes turned
//   back into "<name>"; the line keeps the decoded items under a tag. The chat window's boards give
//   the tag to the line's rows (SIFTextBoxLine::dw30 -> SIFListItem::dw04, both unread by the
//   original), so a row knows its links.
// - The line is shown as it was typed, a link's name underlined in the line's (the chat type's) colour
//   (CIFChatLinkDecor). The mouse over the name puts a hidden item slot (CIFChatLinkSlot) over it:
//   the slot's own hover shows the inventory tooltip of the decoded item.
//
// A client without the feature shows the code as text. The item data is what the sender's client
// says; neither server checks it.
namespace ChatItemLink
{
    // CIFSlotWithHelp's Alt click: pItem as a link in the chat input.
    void LinkItem(CSOItem* pItem);

    // CIFChatViewer::OnKeyDownSubmitChat / CIFWholeChat::SubmitMessage, before the line is sent: the
    // links of *pText become their codes. false: too long for the server; a system message says so
    // and the caller sends nothing.
    bool EncodeOutgoing(LWString* pText);

    // CNetProcessIn::ShowChatMessage: the codes of *pText become their names; while the object lives,
    // CurrentLineTag gives the tag of the line's links (0 without links).
    class CIncomingLine
    {
    public:
        explicit CIncomingLine(LWString* pText);
        ~CIncomingLine();
    private:
        CIncomingLine(const CIncomingLine&);
        CIncomingLine& operator=(const CIncomingLine&);
    };

    // CIFChatViewer::AppendChatMessage: the tag of the line being printed.
    DWORD CurrentLineTag();

    // CGInterface::UpdateChildrenAndOrder, every frame with a local player: the slot under the mouse.
    void Update();
    // CGInterface::OnDestroy: the windows are gone; the shown links are forgotten.
    void Reset();
}

// The hidden slot over the hovered link: CIFSlotWithHelp's tooltip, nothing drawn, no click action.
class CIFChatLinkSlot : public CIFSlotWithHelp
{
public:
    virtual void* GetClassMetadataAddress();
    virtual int GetClassMetadataValue();
    virtual ~CIFChatLinkSlot();
    virtual char OnDragBegin(int nParam);
    virtual int StubReturnZero29(int nFlags, int x, int y);
    virtual int DispatchEnabledPhases();
    virtual int StubReturnZero33(int arg1, int arg2, int arg3);

    CIFChatLinkSlot();
    static CIFChatLinkSlot* CreateObject();
    static void DestroyObject(CIFChatLinkSlot* pObject);

private:
    CIFChatLinkSlot(const CIFChatLinkSlot&);
    CIFChatLinkSlot& operator=(const CIFChatLinkSlot&);
};

// The underlines of the shown board's links. 1 x 1 at the chat window's corner: it takes no clicks.
class CIFChatLinkDecor : public CIFStatic
{
public:
    virtual void* GetClassMetadataAddress();
    virtual int GetClassMetadataValue();
    virtual ~CIFChatLinkDecor();
    virtual int DispatchEnabledPhases();

    CIFChatLinkDecor();
    static CIFChatLinkDecor* CreateObject();
    static void DestroyObject(CIFChatLinkDecor* pObject);

private:
    CIFChatLinkDecor(const CIFChatLinkDecor&);
    CIFChatLinkDecor& operator=(const CIFChatLinkDecor&);
};

extern SGWndRuntimeClass g_CIFChatLinkSlotRuntimeClass;
extern SGWndRuntimeClass g_CIFChatLinkDecorRuntimeClass;
