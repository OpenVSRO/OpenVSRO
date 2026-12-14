#include "CEFStoredObject.h"

#include <stdio.h>
#include <string.h>

#include "CEFController.h"
#include "CEFUpdater.h"
#include "CEEMemSaveArchive.h"
#include "EFGlobal.h"         // ReleaseEFAnimation
#include "IEESaveArchive.h"
#include "EESerialize.h"
#include "SEERuntimeClass.h"
#include "SEETypeRegistry.h"
#include "SEFControllerRegistry.h"
#include "GFXFileManager/FileManager.h"
#include "GFXFileManager/JArchiveFm.h"

class CPrimAnimation;

// 0xCC2440: the registry name of a controller's class.
static const LString& GetControllerName(CEFController* pController)
{
    return g_EFControllerRegistry.m_names.find(pController->GetRuntimeClass())->second;
}

// 0xCC2780: a new controller of the registered class, its sort key set from the registry. A name
// that is not registered dereferences the end iterator (the original asserts).
static CEFController* CreateRegisteredController(const LString& name)
{
    LMap<LString, SEFControllerRegistry::SType>::Type::iterator it = g_EFControllerRegistry.m_types.find(name);
    CEFController* pController = static_cast<CEFController*>(it->second.pClass->CreateObject());
    pController->m_sortKey = it->second.dwOrder;
    return pController;
}

// 0xCC2710: the controller's registry name, then its settings.
static void SaveController(IEESaveArchive* pArchive, CEFController* pController)
{
    pArchive->WriteString(GetControllerName(pController));
    pController->Save(pArchive);
}

// 0xCC3760
CEFStoredObject::CEFStoredObject()
    : m_children(&CEFStoredObject::m_pPrevSibling, &CEFStoredObject::m_pNextSibling),
      m_controllers(&CEFController::m_pPrev, &CEFController::m_pNext),
      m_globalData(&g_EETypeRegistry),
      m_beginProgram(&m_globalData),
      m_emitProgram(&m_globalData),
      m_updateProgram(&m_globalData),
      m_extinctCommand(&m_globalData),
      m_transformProgram(&m_globalData),
      m_viewCommand(&m_globalData),
      m_renderCommand(&m_globalData),
      m_frameProgram(&m_globalData),
      m_userProgram(&m_globalData)
{
    m_pParent = NULL;
}

// 0xCC2B00
CEFStoredObject::~CEFStoredObject()
{
}

// 0xCC1E20
void CEFStoredObject::Reset()
{
    while (CEFStoredObject* pChild = m_children.GetHead())
        pChild->DetachAndRelease();

    if (g_bEFControllerMode && m_controllers.GetCount())
    {
        do
        {
            CEFController* pController = m_controllers.PopFront();
            if (pController)
                delete pController;
        }
        while (m_controllers.GetCount());
    }
    ResetPrograms();
}

// 0xCC1E80
void CEFStoredObject::DetachAndRelease()
{
    m_pParent->m_children.Remove(this);

    while (CEFStoredObject* pChild = m_children.GetHead())
        pChild->DetachAndRelease();

    if (g_bEFControllerMode && m_controllers.GetCount())
    {
        do
        {
            CEFController* pController = m_controllers.PopFront();
            if (pController)
                delete pController;
        }
        while (m_controllers.GetCount());
    }
    ResetPrograms();
    Recycle();
}

// 0xCC1EF0
void CEFStoredObject::ApplyControllers()
{
    ResetPrograms();
    for (CEFController* pController = m_controllers.GetHead(); pController; pController = m_controllers.GetNext(pController))
        pController->ApplyLinks();
    for (CEFController* pController = m_controllers.GetHead(); pController; pController = m_controllers.GetNext(pController))
        pController->Apply();
    EvaluatePrograms();
    for (CEFStoredObject* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        pChild->ApplyControllers();
}

// 0xCC28F0
void CEFStoredObject::ResetPrograms()
{
    m_bResolveMatrix = 0;
    m_bSavePosition = 0;
    m_nPositionTransformDepth = 0;
    m_nMatrixTransformDepth = 0;
    m_nDisplacementTransformDepth = 0;
    m_bConcatenateExtraMatrix = 0;
    m_nPositionAnchorDepth = 0;
    m_bComposeMatrix130 = 0;

    m_viewCommand.SetSource("ViewNone", 0);
    m_renderData.Reset();
    m_renderCommand.SetSource("RenderNone", 0);
    m_frameProgram.ClearSources();
    m_userProgram.ClearSources();

    LVector<CPrimAnimation*>::Type* pAnimations =
        static_cast<LVector<CPrimAnimation*>::Type*>(m_globalData.GetValue("BSAnimation"));
    if (pAnimations)
    {
        for (size_t i = 0; i < pAnimations->size(); ++i)
            ReleaseEFAnimation((*pAnimations)[i]);
    }

    m_globalData.FreeAllValues();
    m_beginProgram.ClearSources();
    m_emitProgram.ClearSources();
    m_updateProgram.ClearSources();
    m_extinctCommand.RebuildCommands();
    m_transformProgram.ClearSources();
    m_extinctCommand.SetSource("NeverExtinct", 0);
}

// 0xCC2510
void CEFStoredObject::SavePrograms(IEESaveArchive* pArchive)
{
    IEESaveArchive& archive = *pArchive;
    archive << m_globalData;
    archive << m_beginProgram;
    archive << m_emitProgram;
    archive << m_updateProgram;
    archive << m_extinctCommand;
    archive << m_transformProgram;
    archive.Write(&m_bResolveMatrix, 1);
    archive.Write(&m_bSavePosition, 1);
    archive.Write(&m_nPositionTransformDepth, 4);
    archive.Write(&m_nMatrixTransformDepth, 4);
    archive.Write(&m_nDisplacementTransformDepth, 4);
    archive.Write(&m_bConcatenateExtraMatrix, 1);
    archive.Write(&m_nPositionAnchorDepth, 4);
    archive.Write(&m_bComposeMatrix130, 1);
    archive << m_viewCommand;
    IEESaveArchive& rest = archive << m_renderData;
    rest << m_renderCommand;
    rest << m_frameProgram;
    rest << m_userProgram;
}

// 0xCC3500
void CEFStoredObject::LoadPrograms(CJArchiveFm* pArchive)
{
    CJArchiveFm& archive = *pArchive;
    archive >> m_globalData;
    archive >> static_cast<CEESourceList&>(m_beginProgram);
    archive >> static_cast<CEESourceList&>(m_emitProgram);
    archive >> static_cast<CEESourceList&>(m_updateProgram);
    archive >> static_cast<CEESource&>(m_extinctCommand);
    archive >> static_cast<CEESourceList&>(m_transformProgram);
    archive.ReadValue(m_bResolveMatrix);
    archive.ReadValue(m_bSavePosition);
    archive.ReadValue(m_nPositionTransformDepth);
    archive.ReadValue(m_nMatrixTransformDepth);
    archive.ReadValue(m_nDisplacementTransformDepth);
    archive.ReadValue(m_bConcatenateExtraMatrix);
    archive.ReadValue(m_nPositionAnchorDepth);
    archive.ReadValue(m_bComposeMatrix130);
    archive >> static_cast<CEESource&>(m_viewCommand);
    CJArchiveFm& rest = archive >> m_renderData;
    rest >> static_cast<CEESource&>(m_renderCommand);
    rest >> static_cast<CEESourceList&>(m_frameProgram);
    rest >> static_cast<CEESourceList&>(m_userProgram);
}

// 0xCC18F0
void CEFStoredObject::EvaluatePrograms()
{
    m_globalData.EvaluateParameters();
    m_beginProgram.EvaluateSources();
    m_emitProgram.EvaluateSources();
    m_updateProgram.EvaluateSources();
    m_extinctCommand.EvaluateSources();
    m_transformProgram.EvaluateSources();
}

// 0xCC20B0
CEFUpdater* CEFStoredObject::InstantiateUpdater(CEFEffect* pEffect)
{
    CEFUpdater* pUpdater = CEFUpdater::Allocate();
    pUpdater->m_pStoredObject = this;
    pUpdater->m_pEffect = pEffect;
    pUpdater->m_pGroupTailSnapshot = NULL;
    pUpdater->m_pElementTailSnapshot = NULL;
    for (CEFStoredObject* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        pUpdater->m_children.Append(pChild->InstantiateUpdater(pEffect));
    return pUpdater;
}

// 0xCC3A10
CEFStoredObject* CEFStoredObject::AddChild()
{
    CEFStoredObject* pChild = Allocate();
    pChild->m_pParent = this;
    pChild->Reset();
    m_children.Append(pChild);
    return pChild;
}

// 0xCC3A40
void CEFStoredObject::Load(CJArchiveFm* pArchive)
{
    CEFStoredObject::Reset();

    DWORD dwControllerBlockSize;
    ReadEffectBytes(*pArchive, &dwControllerBlockSize, sizeof(dwControllerBlockSize));
    if (g_bEFControllerMode)
    {
        pArchive->ReadString(m_name);
        int nControllers;
        pArchive->ReadValue(nControllers);
        if (nControllers > 1000)
        {
            // The count is reported (message box and Particles\EffFile_Error.txt) but still used.
            char szMessage[512];
            char szFileName[260];
            memset(szMessage, 0, sizeof(szMessage));
            pArchive->m_pFileManager->GetFileName(pArchive->m_hFile, szFileName, sizeof(szFileName));
            // 0xE0FB5C (CP949): "%s file has an error. Delete it!!"
            sprintf_s(szMessage, sizeof(szMessage),
                      "%s \xc6\xc4\xc0\xcf\xbf\xa1 \xbf\xc0\xb7\xf9\xb0\xa1 \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9. "
                      "\xbb\xe8\xc1\xa6 \xbf\xe4\xb8\xc1!!",
                      szFileName);
            MessageBoxA(NULL, szMessage, "Error!", MB_OK);

            char szDirectory[260];
            GetCurrentDirectoryA(sizeof(szDirectory), szDirectory);
            LString path(szDirectory);
            path.resize(path.find("\\Particles\\", 0) + 1);
            path.append("EffFile_Error.txt");
            FILE* pFile;
            fopen_s(&pFile, path.c_str(), "wt");
            fwrite(szMessage, strlen(szMessage), 1, pFile);
            fclose(pFile);
        }
        for (; nControllers; --nControllers)
            LoadController(pArchive);
        ApplyControllers();
    }
    else
    {
        IFileManager* pFile = pArchive->m_pFileManager;
        DWORD highSize = 0;
        const DWORD size = pFile->GetFileSize(pArchive->m_hFile, &highSize);
        const DWORD physicalPosition = pFile->Seek(pArchive->m_hFile, 0, FILE_CURRENT);
        const size_t nBuffered = pArchive->m_pEnd - pArchive->m_pCur;
        if (highSize || size == INVALID_FILE_SIZE || physicalPosition == INVALID_SET_FILE_POINTER
            || physicalPosition > size || nBuffered > physicalPosition
            || dwControllerBlockSize > size - (physicalPosition - nBuffered))
        {
            char details[192];
            sprintf_s(details, sizeof(details), "effect controller block exceeds archive: block=%lu size=%lu physical=%lu buffered=%Iu",
                      dwControllerBlockSize, size, physicalPosition, nBuffered);
            throw std::invalid_argument(details);
        }
        pArchive->Skip(static_cast<int>(dwControllerBlockSize));
    }

    LoadPrograms(pArchive);

    int nChildren;
    ReadEffectBytes(*pArchive, &nChildren, sizeof(nChildren));
    if (nChildren < 0)
        throw std::invalid_argument("negative particle child count");
    for (; nChildren; --nChildren)
    {
        CEFStoredObject* pChild = Allocate();
        pChild->m_pParent = this;
        m_children.Append(pChild);
        pChild->Load(pArchive);
    }
}

// 0xCC27E0
void CEFStoredObject::SaveTree(IEESaveArchive* pArchive)
{
    CEEMemSaveArchive controllerBlock;
    controllerBlock.WriteString(m_name);
    DWORD dwControllers = m_controllers.GetCount();
    controllerBlock.Write(&dwControllers, 4);
    for (CEFController* pController = m_controllers.GetHead(); pController; pController = m_controllers.GetNext(pController))
        SaveController(&controllerBlock, pController);

    DWORD dwBlockSize = (DWORD)controllerBlock.m_nTotalSize;
    pArchive->Write(&dwBlockSize, 4);
    controllerBlock.WriteTo(pArchive);

    SavePrograms(pArchive);

    DWORD dwChildren = m_children.GetCount();
    pArchive->Write(&dwChildren, 4);
    for (CEFStoredObject* pChild = m_children.GetHead(); pChild; pChild = m_children.GetNext(pChild))
        pChild->SaveTree(pArchive);
}

// 0xCC2F30
void CEFStoredObject::LoadController(CJArchiveFm* pArchive)
{
    LString name;
    pArchive->ReadString(name);
    CEFController* pController = FindController(name.c_str());
    if (!pController)
    {
        pController = CreateRegisteredController(name);
        m_controllers.Append(pController);
    }
    pController->m_pOwner = this;
    pController->Init();
    pController->Load(pArchive);
}

// 0xCC2640
CEFController* CEFStoredObject::FindController(const char* name)
{
    for (CEFController* pController = m_controllers.GetHead(); pController; pController = m_controllers.GetNext(pController))
    {
        if (GetControllerName(pController).compare(name) == 0)
            return pController;
    }
    return NULL;
}

// 0xCC2C30
void CEFStoredObject::RemoveController(const char* name)
{
    for (CEFController* pController = m_controllers.GetHead(); pController; pController = m_controllers.GetNext(pController))
    {
        LString controllerName(GetControllerName(pController));
        if (controllerName.compare(name) == 0)
        {
            m_controllers.Remove(pController);
            delete pController;
            return;
        }
    }
}

// 0xCC3E10
CEFController* CEFStoredObject::AddController(const char* name)
{
    if (FindController(name))
        return NULL;

    LMap<LString, LList<LString>::Type>::Type& exclusions = g_EFControllerRegistry.m_exclusions;
    if (exclusions.find(LString(name)) != exclusions.end())
    {
        LList<LString>::Type& excluded = exclusions[LString(name)];
        for (LList<LString>::Type::iterator it = excluded.begin(); it != excluded.end(); ++it)
            RemoveController(it->c_str());
    }

    CEFController* pController = CreateRegisteredController(LString(name));
    pController->m_pOwner = this;
    pController->Init();

    CEFController* pBefore = m_controllers.GetHead();
    while (pBefore && pBefore->m_sortKey <= pController->m_sortKey)
        pBefore = m_controllers.GetNext(pBefore);
    m_controllers.InsertBefore(pController, pBefore);
    return pController;
}
