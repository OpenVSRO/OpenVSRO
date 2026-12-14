#include "client/IRMManager.h"
#include "CGame.h"                      // g_Game (its pack files / settings)

#include "client/IRMAnimation.h"
#include "client/CTextStringManager.h" // g_TextStringManager (the interface text keys)
#include "client/CIFTDocument.h"     // the .ift document / section / control the loader reads
#include "client/StringConvert.h"    // MultiToWide / MultiToLWString
#include "client/SGWndRuntimeClass.h" // the GUI runtime-class record + IsDerivedFrom
#include "client/CRuntimeClassRegistry.h" // the registry name lookup (0xB9B6A0)
#include "client/CIFStretchWnd.h"     // g_CIFStretchWndRuntimeClass (0xEECB94)
#include "client/CIFSlotWithHelp.h"   // g_CIFSlotWithHelpRuntimeClass (0xEE9B18)

// The media pack file manager is g_Game.m_pMediaFM (0xEED344, inlined accessor 0x4F9C70).


// The value of a key of an .ift control; a key the control does not have gives 0 or an empty value.
static int IftInt(CIFTControl* pControl, const char* pszKey)
{
    SIFTVariable* pVar = pControl->FindVariableByName(pszKey);
    return pVar ? *pVar->GetInt() : 0;
}

static unsigned long IftColor(CIFTControl* pControl, const char* pszKey)
{
    SIFTVariable* pVar = pControl->FindVariableByName(pszKey);
    return pVar ? *pVar->GetColor() : 0;
}

static Vector2 IftVector2(CIFTControl* pControl, const char* pszKey)
{
    SIFTVariable* pVar = pControl->FindVariableByName(pszKey);
    Vector2 vZero = { 0.0f, 0.0f };
    return pVar ? *pVar->GetVector2() : vZero;
}

static Vector4 IftVector4(CIFTControl* pControl, const char* pszKey)
{
    SIFTVariable* pVar = pControl->FindVariableByName(pszKey);
    Vector4 vZero = { 0.0f, 0.0f, 0.0f, 0.0f };
    return pVar ? *pVar->GetVector4() : vZero;
}

static LString IftString(CIFTControl* pControl, const char* pszKey)
{
    SIFTVariable* pVar = pControl->FindVariableByName(pszKey);
    return pVar ? *pVar->GetString() : LString();
}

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

            // A key the control does not have reads as 0 / empty (the original dereferences the NULL
            // variable of every key except "ADDID").
            pResource->m_dwID = IftInt(pControl, "ID");

            SIFTVariable* pAddId = pControl->FindVariableByName("ADDID");
            pResource->m_dwAddID = pAddId ? *pAddId->GetInt() : 0;

            pResource->m_dwStyle = IftInt(pControl, "Style");

            // quirk: the four Rect floats are truncated to int and stored raw as {x,y,z,w}, not as
            // left/top/right/bottom geometry.
            Vector4 vRect = IftVector4(pControl, "Rect");
            pResource->m_rcRect.left   = (int)vRect.x;
            pResource->m_rcRect.top    = (int)vRect.y;
            pResource->m_rcRect.right  = (int)vRect.z;
            pResource->m_rcRect.bottom = (int)vRect.w;

            Vector4 vClientRect = IftVector4(pControl, "ClientRect");
            pResource->m_rcClientRect.left   = (int)vClientRect.x;
            pResource->m_rcClientRect.top    = (int)vClientRect.y;
            pResource->m_rcClientRect.right  = (int)vClientRect.z;
            pResource->m_rcClientRect.bottom = (int)vClientRect.w;

            pResource->m_dwFontIndex = IftInt(pControl, "FontIndex");

            // "Text" is a key into the localized text table (looked up through its wide form).
            LWString strTextKey = MultiToLWString(IftString(pControl, "Text"));
            pResource->m_wstrText = *g_TextStringManager.GetText(strTextKey.c_str());   // 0x8C9C30

            pResource->m_wHAlign = (WORD)IftInt(pControl, "HAlign");
            pResource->m_wVAlign = (WORD)IftInt(pControl, "VAlign");
            pResource->m_dwFontColor = IftColor(pControl, "FontColor");
            pResource->m_strDDJ = IftString(pControl, "DDJ");

            pResource->m_vUV_LT = IftVector2(pControl, "UV_LT");
            pResource->m_vUV_RT = IftVector2(pControl, "UV_RT");
            pResource->m_vUV_RB = IftVector2(pControl, "UV_RB");
            pResource->m_vUV_LB = IftVector2(pControl, "UV_LB");

            // Button family (CIFSlotWithHelp and derivatives): command id + help string.
            SGWndRuntimeClass* pRuntimeClass = g_RuntimeClassRegistry.FindClass(pResource->m_strClassName);
            if (pRuntimeClass && SGWndRuntimeClass::IsDerivedFrom(pRuntimeClass, &g_CIFSlotWithHelpRuntimeClass))
            {
                pResource->m_dwCommandID = IftInt(pControl, "CommandID");
                MultiToWide(IftString(pControl, "HelpString").c_str(),
                            &pResource->m_wstrHelpString);
            }

            // Stretch-window family (CIFNPCName and relatives): stretch type.
            pRuntimeClass = g_RuntimeClassRegistry.FindClass(pResource->m_strClassName);
            if (pRuntimeClass && SGWndRuntimeClass::IsDerivedFrom(pRuntimeClass, &g_CIFStretchWndRuntimeClass))
                pResource->m_dwStretchType = IftInt(pControl, "StretchType");

            // Style 512: a frame animation.
            if (pResource->m_dwStyle == 512)
            {
                SIRMAnimation* pAnimation = new SIRMAnimation;
                pResource->m_pAnimation = pAnimation;
                pAnimation->m_bEnableLoop      = IftInt(pControl, "EnableLoop");
                pAnimation->m_bEnableStopTimer = IftInt(pControl, "EnableStopTimer");
                pAnimation->m_byFrameCount     = (BYTE)IftInt(pControl, "FrameCount");
                pAnimation->m_byFrameIndex     = (BYTE)IftInt(pControl, "FrameIndex");
                pAnimation->m_byWidthCount     = (BYTE)IftInt(pControl, "WidthCount");
                pAnimation->m_byHeightCount    = (BYTE)IftInt(pControl, "HeightCount");
                pAnimation->m_dwSpeed          = IftInt(pControl, "Speed");
                pAnimation->m_dwStopTime       = IftInt(pControl, "StopTime");
                pAnimation->m_dwImageWidth     = IftInt(pControl, "ImageWidth");
                pAnimation->m_dwImageHeight    = IftInt(pControl, "ImageHeight");
            }

            pList->push_back(pResource);
        }
    }

    // Cache the group under the exact path string and return it.
    m_hashGroup.insert(LHashMap<LString, CIRMGroup*>::Type::value_type(strKey, pGroup));
    return pGroup;
}
