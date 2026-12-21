// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "Explorer++.h"
#include "AddressBar.h"
#include "AddressBarView.h"
#include "AppServices.h"
#include "MenuRanges.h"
#include "Plugins/PluginCommandManager.h"
#include "ShellBrowser/ShellBrowser.h"
#include "../Helper/Controls.h"

LRESULT Explorerplusplus::WindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_COMMAND:
		if (CommandHandler(reinterpret_cast<HWND>(lParam), LOWORD(wParam), HIWORD(wParam)))
		{
			return 0;
		}
		break;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

bool Explorerplusplus::CommandHandler(HWND control, UINT id, UINT notificationCode)
{
	if (control)
	{
		return HandleControlNotification(control, notificationCode);
	}
	else if (notificationCode == 1)
	{
		HandleAccelerator(id);
		return true;
	}

	return false;
}

void Explorerplusplus::HandleAccelerator(UINT id)
{
	if (id >= ACCELERATOR_PLUGIN_START_ID && id < ACCELERATOR_PLUGIN_END_ID)
	{
		m_appServices->GetPluginCommandManager()->onAcceleratorPressed(id);
		return;
	}

	m_commandController.ExecuteCommand(id);
}

bool Explorerplusplus::HandleControlNotification(HWND control, UINT notificationCode)
{
	if (control == m_view.GetAddressBarView()->GetHWND())
	{
		switch (notificationCode)
		{
		case CBN_DROPDOWN:
			AddPathsToComboBoxEx(control, GetActiveShellBrowser()->GetDirectoryPath().c_str());
			return true;
		}
	}

	return false;
}
