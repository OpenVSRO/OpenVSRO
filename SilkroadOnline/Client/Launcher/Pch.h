#pragma once

// The precompiled header of the launcher's MFC sources (targets.py): MFC first (it has to come before windows.h),
// then BSLib\Pch.h and the headers most of its sources include. A source still includes what it uses
// (PCH=0 and CI check that).
#include "Launcher/StdAfx.h"

#include "BSLib/Pch.h"

#include "Launcher/LauncherConfig.h"
#include "Launcher/TextStringManager.h"
