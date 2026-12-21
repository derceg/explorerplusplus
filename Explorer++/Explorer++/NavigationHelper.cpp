// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "NavigationHelper.h"
#include "Config.h"
#include "../Helper/Helper.h"
#include "../Helper/Pidl.h"
#include "../Helper/ShellHelper.h"
#include <wil/common.h>

OpenFolderDisposition DetermineOpenDisposition(bool isMiddleButtonDown)
{
	return DetermineOpenDisposition(isMiddleButtonDown, IsKeyDown(VK_CONTROL), IsKeyDown(VK_SHIFT));
}

OpenFolderDisposition DetermineOpenDisposition(bool isMiddleButtonDown, bool isCtrlKeyDown,
	bool isShiftKeyDown)
{
	if (isMiddleButtonDown || isCtrlKeyDown)
	{
		if (!isShiftKeyDown)
		{
			return OpenFolderDisposition::NewTabDefault;
		}
		else
		{
			// Shift inverts the usual behavior.
			return OpenFolderDisposition::NewTabAlternate;
		}
	}

	if (isShiftKeyDown)
	{
		return OpenFolderDisposition::NewWindow;
	}

	return OpenFolderDisposition::CurrentTab;
}

bool ShouldOpenAsFolder(const PidlAbsolute &pidl, const Config *config)
{
	SFGAOF attributes = SFGAO_FOLDER | SFGAO_STREAM;
	HRESULT hr = GetItemAttributes(pidl.Raw(), &attributes);

	if (FAILED(hr))
	{
		return false;
	}

	return WI_IsFlagSet(attributes, SFGAO_FOLDER)
		&& (WI_IsFlagClear(attributes, SFGAO_STREAM) || config->openContainerFiles);
}
