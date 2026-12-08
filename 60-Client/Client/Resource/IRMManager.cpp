#include "IRMManager.h"
#include "Client/CGame.h"                      // g_Game (its pack files / settings)

#include "IRMAnimation.h"
#include "Client/CTextStringManager.h" // g_TextStringManager (the interface text keys)
#include "Client/Interface/CIFTDocument.h"     // the .ift document / section / control the loader reads
#include "Client/Util/StringConvert.h"    // MultiToWide / MultiToLWString
#include "Client/Interface/SGWndRuntimeClass.h" // the GUI runtime-class record + IsDerivedFrom
#include "Client/CRuntimeClassRegistry.h" // the registry name lookup (0xB9B6A0)
#include "Client/Interface/Controls/CIFStretchWnd.h"     // g_CIFStretchWndRuntimeClass (0xEECB94)
#include "Client/Interface/Controls/CIFSlotWithHelp.h"   // g_CIFSlotWithHelpRuntimeClass (0xEE9B18)

// The media pack file manager is g_Game.m_pMediaFM (0xEED344, inlined accessor 0x4F9C70).


// 0xEEDE08 (dynamic initializer 0xD75BC0, atexit 0xD7CB70)
CIRMManager g_IRMManager;

// 0x82BE30
CIRMManager::CIRMManager()
{
}

// 0x82C140
CIRMManager::~CIRMManager()
{
    Clear();
}

// 0x82BE60
BOOL CIRMManager::Clear()
{
    for (LHashMap<LString, CIRMGroup*>::Type::iterator itGroup = m_hashGroup.begin();
         itGroup != m_hashGroup.end(); ++itGroup)
    {
        CIRMGroup* pGroup = itGroup->second;
        for (CIRMGroup::iterator itList = pGroup->begin(); itList != pGroup->end(); ++itList)
        {
            CIRMResourceList* pList = itList->second;
            for (CIRMResourceList::iterator it = pList->begin(); it != pList->end(); ++it)
            {
                SIRMResource* pRes = *it;
                delete pRes->m_pAnimation;
                delete pRes;
            }
            pList->clear();
            delete pList;
        }
        pGroup->clear();
        delete pGroup;
    }
    m_hashGroup.clear();
    return TRUE;
}

// 0x82C1D0
CIRMGroup* CIRMManager::LoadOrFindInterfaceFile(const char* pszFile)
{
    LString strKey(pszFile);

    // Cache hit: the group for this exact path is already loaded.
    LHashMap<LString, CIRMGroup*>::Type::iterator itCached = m_hashGroup.find(strKey);
    if (itCached != m_hashGroup.end())
        return itCached->second;

    // Parse the .ift document (stack local; destroyed on this cache-miss path at return).
    CIFTDocument document;
    document.LoadFromFile(g_Game.m_pMediaFM, pszFile);

    LList<LString>::Type sectionNames;
    document.GetSectionNames(&sectionNames);       // in key (map) order

    CIRMGroup* pGroup = new CIRMGroup;
    for (LList<LString>::Type::iterator itSection = sectionNames.begin();
         itSection != sectionNames.end(); ++itSection)
    {
        const LString& strSection = *itSection;

        CIRMResourceList* pList = new CIRMResourceList;
        pGroup->insert(CIRMGroup::value_type(strSection, pList));

        CIFTSection* pSection = document.FindSectionByName(strSection.c_str());

        LList<LString>::Type controlNames;
        pSection->GetControlNames(&controlNames);   // quirk: tail->head, i.e. REVERSE of file order

        for (LList<LString>::Type::iterator itControl = controlNames.begin();
             itControl != controlNames.end(); ++itControl)
        {
            const LString& strControl = *itControl;

            SIRMResource* pResource = new SIRMResource;
            CIFTControl*  pControl   = pSection->FindControlByName(strControl.c_str());

            // The section name (control-instance name) as wide, and the control's class label.
            MultiToWide(pControl->m_strName.c_str(), &pResource->m_wstrName);
            pResource->m_strClassName = pControl->m_strTypeName;

            // BUG(CL-1008): every variable lookup below (except "ADDID") dereferences the result of
            // FindVariableByName with no NULL check; a resource missing one of these keys crashes in
            // the original. Reproduced as-is.
            pResource->m_dwID = *pControl->FindVariableByName("ID")->GetInt();

            SIFTVariable* pAddId = pControl->FindVariableByName("ADDID");
            pResource->m_dwAddID = pAddId ? *pAddId->GetInt() : 0;

            pResource->m_dwStyle = *pControl->FindVariableByName("Style")->GetInt();

            // quirk: the four Rect floats are truncated to int and stored raw as {x,y,z,w}, not as
            // left/top/right/bottom geometry.
            Vector4* pRect = pControl->FindVariableByName("Rect")->GetVector4();
            pResource->m_rcRect.left   = (int)pRect->x;
            pResource->m_rcRect.top    = (int)pRect->y;
            pResource->m_rcRect.right  = (int)pRect->z;
            pResource->m_rcRect.bottom = (int)pRect->w;

            Vector4* pClientRect = pControl->FindVariableByName("ClientRect")->GetVector4();
            pResource->m_rcClientRect.left   = (int)pClientRect->x;
            pResource->m_rcClientRect.top    = (int)pClientRect->y;
            pResource->m_rcClientRect.right  = (int)pClientRect->z;
            pResource->m_rcClientRect.bottom = (int)pClientRect->w;

            pResource->m_dwFontIndex = *pControl->FindVariableByName("FontIndex")->GetInt();

            // "Text" is a key into the localized text table (looked up through its wide form).
            LWString strTextKey = MultiToLWString(*pControl->FindVariableByName("Text")->GetString());
            pResource->m_wstrText = *g_TextStringManager.GetText(strTextKey.c_str());   // 0x8C9C30

            pResource->m_wHAlign = (WORD)*pControl->FindVariableByName("HAlign")->GetInt();
            pResource->m_wVAlign = (WORD)*pControl->FindVariableByName("VAlign")->GetInt();
            pResource->m_dwFontColor = *pControl->FindVariableByName("FontColor")->GetColor();
            pResource->m_strDDJ = *pControl->FindVariableByName("DDJ")->GetString();

            pResource->m_vUV_LT = *pControl->FindVariableByName("UV_LT")->GetVector2();
            pResource->m_vUV_RT = *pControl->FindVariableByName("UV_RT")->GetVector2();
            pResource->m_vUV_RB = *pControl->FindVariableByName("UV_RB")->GetVector2();
            pResource->m_vUV_LB = *pControl->FindVariableByName("UV_LB")->GetVector2();

            // Button family (CIFSlotWithHelp and derivatives): command id + help string.
            SGWndRuntimeClass* pRuntimeClass = g_RuntimeClassRegistry.FindClass(pResource->m_strClassName);
            if (pRuntimeClass && SGWndRuntimeClass::IsDerivedFrom(pRuntimeClass, &g_CIFSlotWithHelpRuntimeClass))
            {
                pResource->m_dwCommandID = *pControl->FindVariableByName("CommandID")->GetInt();
                MultiToWide(pControl->FindVariableByName("HelpString")->GetString()->c_str(),
                            &pResource->m_wstrHelpString);
            }

            // Stretch-window family (CIFNPCName and relatives): stretch type.
            pRuntimeClass = g_RuntimeClassRegistry.FindClass(pResource->m_strClassName);
            if (pRuntimeClass && SGWndRuntimeClass::IsDerivedFrom(pRuntimeClass, &g_CIFStretchWndRuntimeClass))
                pResource->m_dwStretchType = *pControl->FindVariableByName("StretchType")->GetInt();

            // Style 512: a frame animation.
            if (pResource->m_dwStyle == 512)
            {
                SIRMAnimation* pAnimation = new SIRMAnimation;
                pResource->m_pAnimation = pAnimation;
                pAnimation->m_bEnableLoop      = *pControl->FindVariableByName("EnableLoop")->GetInt();
                pAnimation->m_bEnableStopTimer = *pControl->FindVariableByName("EnableStopTimer")->GetInt();
                pAnimation->m_byFrameCount     = (BYTE)*pControl->FindVariableByName("FrameCount")->GetInt();
                pAnimation->m_byFrameIndex     = (BYTE)*pControl->FindVariableByName("FrameIndex")->GetInt();
                pAnimation->m_byWidthCount     = (BYTE)*pControl->FindVariableByName("WidthCount")->GetInt();
                pAnimation->m_byHeightCount    = (BYTE)*pControl->FindVariableByName("HeightCount")->GetInt();
                pAnimation->m_dwSpeed          = *pControl->FindVariableByName("Speed")->GetInt();
                pAnimation->m_dwStopTime       = *pControl->FindVariableByName("StopTime")->GetInt();
                pAnimation->m_dwImageWidth     = *pControl->FindVariableByName("ImageWidth")->GetInt();
                pAnimation->m_dwImageHeight    = *pControl->FindVariableByName("ImageHeight")->GetInt();
            }

            pList->push_back(pResource);
        }
    }

    // Cache the group under the exact path string and return it.
    m_hashGroup.insert(LHashMap<LString, CIRMGroup*>::Type::value_type(strKey, pGroup));
    return pGroup;
}
