#include "CInterfaceResource.h"
#include "CIFWnd.h"
#include "Client/Interface/Controls/CIFStatic.h"                 // g_CIFStaticRuntimeClass
#include "Client/Interface/Controls/CIFTileWnd.h"                // g_CIFTileWndRuntimeClass
#include "Client/Interface/Controls/CIFStretchWnd.h"             // g_CIFStretchWndRuntimeClass, LoadFrameTextures
#include "Client/Interface/Controls/CIFSlotWithHelp.h"           // g_CIFSlotWithHelpRuntimeClass, SetHelpTarget
#include "Client/CGFXMainFrame.h"             // g_pMainFrame: the interface fonts
#include "SGWndRuntimeClass.h"
#include "Client/CRuntimeClassRegistry.h"     // the class-name lookup (0xB9B6A0)
#include "Client/Resource/IRMAnimation.h"
#include "BSLib/BSDebug.h"             // BSAssertDialog
#include <d3d9.h>                      // IDirect3DTexture9 / D3DSURFACE_DESC

// SIRMResource::m_pAnimation and the window's animation settings are the same 0x1C-byte record.
C_ASSERT(sizeof(SIRMAnimation) == sizeof(SIFAnimSettings));

namespace
{
    const char* const s_szInterfaceResourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\InterfaceResource.cpp";

    const DWORD STYLE_HIDDEN    = 0x40;         // the control starts hidden
    const DWORD STYLE_ANIMATION = 0x200;        // the control plays its frame animation (starts hidden)
    const DWORD TEXT_COLOR_SLOT3 = 0xFFB4B4B4;  // font colour slot 3 of every control: light grey
}

// 0x8B5BA0
CInterfaceResource::CInterfaceResource()
{
    // m_interfacemap and m_strName self-construct (the original's head-node allocation and empty-string
    // stores are those inlined constructors).
    m_nIdBase = 0;
    m_pGroup = NULL;
}

// 0x8B5AE0
CInterfaceResource::~CInterfaceResource()
{
    // The map's subtree erase + head free and the string's pooled buffer free are the inlined member
    // destructors; the original clears the map first, then frees the string, then the head node.
    m_interfacemap.clear();
}

// 0x8B50A0
void CInterfaceResource::SetResourceNameAndHash(const char* pszFile)
{
    m_pGroup = g_IRMManager.LoadOrFindInterfaceFile(pszFile);
    m_strName.assign(pszFile);
}

// 0x8B51F0
CIFWnd* CInterfaceResource::FindValueByKey(int nId, bool bAddIdBase)
{
    if ( bAddIdBase )
        nId += m_nIdBase;
    LMap<int, CIFWnd*>::Type::iterator it = m_interfacemap.find(nId);
    if ( it == m_interfacemap.end() )
        return NULL;
    return it->second;
}

// 0x8B5250
CIFWnd* CInterfaceResource::ReplaceInterface(int nId, CIFWnd* pNew)
{
    LMap<int, CIFWnd*>::Type::iterator it = m_interfacemap.find(nId);
    if ( it == m_interfacemap.end() && !BSAssertDialog(58, s_szInterfaceResourceFile, "it != m_interfacemap.end()") )
        __debugbreak();
    if ( it->second == pNew && !BSAssertDialog(59, s_szInterfaceResourceFile, "(*it).second != pNew") )
        __debugbreak();
    CGWnd::DestroyWnd(it->second);
    it->second = pNew;
    return pNew;
}

// 0x8B5580
char CInterfaceResource::CreateControlsFromLayout(LString strSection, CGWnd* pParent)
{
    CIRMResourceList* pControls = m_pGroup->find(strSection)->second;
    m_nIdBase = pParent->m_dwCreateParam;

    for ( CIRMResourceList::iterator itControl = pControls->begin(); itControl != pControls->end(); ++itControl )
    {
        SIRMResource* pRes = *itControl;
        int nId = m_nIdBase + pRes->m_dwID;

        CIFWnd* pWnd = static_cast<CIFWnd*>(CGWnd::CreateWnd(pParent,
            g_RuntimeClassRegistry.FindClass(pRes->m_strClassName), &pRes->m_rcRect, nId, pRes->m_dwAddID));
        m_interfacemap.insert(LMap<int, CIFWnd*>::Type::value_type(nId, pWnd));

        // Margins, font, alignment, style and text colour.
        pWnd->SetClientMargins(&pRes->m_rcClientRect);
        CTextBoard* pTextBoard = pWnd;
        pTextBoard->SetFontHandle(g_pMainFrame->GetFontHandle(pRes->m_dwFontIndex));
        pTextBoard->SetLayoutValue1((short)pRes->m_wHAlign);
        pTextBoard->SetLayoutValue2((short)pRes->m_wVAlign);
        pWnd->AddStyle(pRes->m_dwStyle);
        pWnd->m_fontTexture.SetAllColorSlots(pRes->m_dwFontColor);

        // A label always takes its text (even an empty one); other windows only a non-empty text.
        if ( pWnd->IsKindOf(&g_CIFStaticRuntimeClass) || !pRes->m_wstrText.empty() )
            pWnd->SetText(pRes->m_wstrText.c_str());

        if ( pWnd->HasStyle(STYLE_HIDDEN) )
            pWnd->SetVisible(0);
        if ( pWnd->HasStyle(STYLE_ANIMATION) )
        {
            pWnd->SetAnimationFrames(reinterpret_cast<const SIFAnimSettings*>(pRes->m_pAnimation),
                                     pRes->m_rcRect.right, pRes->m_rcRect.bottom);
            pWnd->SetVisible(0);
        }
        pWnd->m_fontTexture.SetColorSlot(3, TEXT_COLOR_SLOT3);

        // Texture: frame tiles, stretch pieces, or the primary texture.
        if ( SGWndRuntimeClass::IsDerivedFrom(g_RuntimeClassRegistry.FindClass(pRes->m_strClassName),
                                              &g_CIFTileWndRuntimeClass) )
        {
            if ( !pRes->m_strDDJ.empty() )
                pTextBoard->SetPrimaryTextureName(pRes->m_strDDJ, 0, 0);
        }
        else if ( SGWndRuntimeClass::IsDerivedFrom(g_RuntimeClassRegistry.FindClass(pRes->m_strClassName),
                                                   &g_CIFStretchWndRuntimeClass) )
        {
            if ( !pRes->m_strDDJ.empty() )
                static_cast<CIFStretchWnd*>(pWnd)->LoadFrameTextures(pRes->m_strDDJ);
            pWnd->VirtualHook47(pRes->m_dwStretchType);   // slot 47: the stretch type
        }
        else
        {
            if ( !pRes->m_strDDJ.empty() )
                pTextBoard->SetPrimaryTextureName(LString(pRes->m_strDDJ.c_str()), 0, 0);
            // A window without a size takes the size of its texture.
            IDirect3DTexture9* pTexture = static_cast<IDirect3DTexture9*>(pWnd->m_currentPrimaryTexture);
            if ( pTexture )
            {
                RECT rcWnd;   // {x, y, cx, cy}
                pWnd->GetRect(&rcWnd);
                if ( !rcWnd.right || !rcWnd.bottom )
                {
                    D3DSURFACE_DESC desc;
                    pTexture->GetLevelDesc(0, &desc);
                    pWnd->SetExtentAlias(desc.Width, desc.Height);
                }
            }
        }

        // Help-bearing slots: the command they stand for and the tooltip.
        if ( SGWndRuntimeClass::IsDerivedFrom(g_RuntimeClassRegistry.FindClass(pRes->m_strClassName),
                                              &g_CIFSlotWithHelpRuntimeClass) )
        {
            static_cast<CIFSlotWithHelp*>(pWnd)->SetHelpTarget(pRes->m_dwCommandID);
            if ( !pRes->m_wstrHelpString.empty() )
                pWnd->SetTooltipText(&pRes->m_wstrHelpString);
        }

        pWnd->SetUVRect(pRes->m_vUV_LT.x, pRes->m_vUV_LT.y, pRes->m_vUV_RT.x, pRes->m_vUV_RT.y,
                        pRes->m_vUV_RB.x, pRes->m_vUV_RB.y, pRes->m_vUV_LB.x, pRes->m_vUV_LB.y);
        pWnd->InitVertexUVs();
        pWnd->VirtualHook40();
    }
    return 1;
}

// 0x8B59F0
char CInterfaceResource::DestroyControlsFromLayout(LString strSection)
{
    CIRMResourceList* pControls = m_pGroup->find(strSection)->second;
    for ( CIRMResourceList::iterator itControl = pControls->begin(); itControl != pControls->end(); ++itControl )
    {
        SIRMResource* pRes = *itControl;
        CIFWnd* pWnd = FindValueByKey(pRes->m_dwID, true);
        if ( pWnd )
        {
            // 0x8B5510: erase the key from the map (equal_range + erase).
            // BUG(CL-1300): the key erased is the bare control id, without the id base FindValueByKey
            // added; with a nonzero id base the entry stays and keeps the deleted window.
            m_interfacemap.erase(pRes->m_dwID);
            CGWnd::ScheduleWindowDelete(pWnd);
        }
    }
    return 1;
}
