// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "Explorer++.h"
#include "AddressBarView.h"
#include "ShellBrowser/ShellBrowser.h"
#include "../Helper/Controls.h"

LRESULT Explorerplusplus::WindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_COMMAND:
		if (lParam != 0
			&& HandleControlNotification(reinterpret_cast<HWND>(lParam), HIWORD(wParam)))
		{
			return 0;
		}
		break;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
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
