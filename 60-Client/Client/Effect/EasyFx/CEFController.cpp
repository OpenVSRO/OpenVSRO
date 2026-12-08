#include "CEFController.h"

// 0x00E0F8AC (name string 0x00E0F89C)
const SEERuntimeClass CEFController::classCEFController =
    { "CEFController", sizeof(CEFController), NULL, &CEEObject::classCEEObject };

// 0xCBA460: installs the vftable only; the four fields are left to the creator and the owner's list.
CEFController::CEFController()
{
}

// 0xCB9290
CEFController::~CEFController()
{
}

// 0xCB9270
const SEERuntimeClass* CEFController::GetRuntimeClass()
{
    return &classCEFController;
}

// 0xCB9D70
void CEFController::Save(IEESaveArchive* /*pArchive*/)
{
}

// 0xCB9D80
void CEFController::Load(CJArchiveFm* /*pArchive*/)
{
}

// 0xCB9D90
void CEFController::Init()
{
}

// 0xCB9DA0
void CEFController::ApplyLinks()
{
}

// 0xCB9DB0
void CEFController::Apply()
{
}
