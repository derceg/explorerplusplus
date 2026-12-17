// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "Explorer++.h"
#include "AddressBar.h"
#include "AddressBarView.h"
#include "AppServices.h"
#include "ApplicationToolbar.h"
#include "ApplicationToolbarView.h"
#include "Bookmarks/UI/BookmarksToolbar.h"
#include "Bookmarks/UI/Views/BookmarksToolbarView.h"
#include "DrivesToolbar.h"
#include "DrivesToolbarView.h"
#include "MainResource.h"
#include "MainToolbar.h"
#include "MenuRanges.h"
#include "Plugins/PluginCommandManager.h"
#include "SelectColumnsDialog.h"
#include "ShellBrowser/NavigateParams.h"
#include "ShellBrowser/ShellBrowserImpl.h"
#include "TabBar.h"
#include "../Helper/Controls.h"

LRESULT Explorerplusplus::WindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_COMMAND:
		return CommandHandler(hwnd, reinterpret_cast<HWND>(lParam), LOWORD(wParam), HIWORD(wParam));
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT Explorerplusplus::CommandHandler(HWND hwnd, HWND control, UINT id, UINT notificationCode)
{
	// Several toolbars will handle their own items.
	if (control
		&& ((m_drivesToolbar && control == m_drivesToolbar->GetView()->GetHWND())
			|| (m_applicationToolbar && control == m_applicationToolbar->GetView()->GetHWND())
			|| (m_bookmarksToolbar && control == m_bookmarksToolbar->GetView()->GetHWND())
			|| (m_mainToolbar && control == m_mainToolbar->GetView()->GetHWND())))
	{
		return 1;
	}

	if (control && notificationCode != 0)
	{
		return HandleControlNotification(hwnd, notificationCode);
	}
	else
	{
		return HandleMenuOrToolbarButtonOrAccelerator(id, notificationCode);
	}
}

// It makes sense to handle menu items/toolbar buttons/accelerators together, since an individual
// command might be represented by all three of those.
LRESULT Explorerplusplus::HandleMenuOrToolbarButtonOrAccelerator(UINT id, UINT notificationCode)
{
	if (notificationCode == 1 && id >= ACCELERATOR_PLUGIN_START_ID
		&& id < ACCELERATOR_PLUGIN_END_ID)
	{
		m_appServices->GetPluginCommandManager()->onAcceleratorPressed(id);
		return 0;
	}

	switch (id)
	{
	case IDM_FILE_NEWTAB:
		OnNewTab();
		break;

	case IDM_FILE_CLOSETAB:
	case IDM_FILE_NEW_WINDOW:
		m_commandController.ExecuteCommand(id);
		break;

	case IDM_FILE_CLONEWINDOW:
		OnCloneWindow();
		break;

	case IDM_FILE_SAVEDIRECTORYLISTING:
	case IDM_FILE_OPENCOMMANDPROMPT:
	case IDM_FILE_OPENCOMMANDPROMPTADMINISTRATOR:
	case IDM_FILE_COPYFOLDERPATH:
	case IDM_FILE_COPYITEMPATH:
	case IDM_FILE_COPYUNIVERSALFILEPATHS:
	case IDM_FILE_COPYCOLUMNTEXT:
	case IDM_FILE_SETFILEATTRIBUTES:
	case IDM_FILE_DELETE:
	case IDM_FILE_DELETEPERMANENTLY:
	case IDM_FILE_RENAME:
	case IDM_FILE_PROPERTIES:
	case IDM_FILE_EXIT:
	case IDM_EDIT_UNDO:
	case IDM_EDIT_CUT:
	case IDM_EDIT_COPY:
	case IDM_EDIT_PASTE:
	case IDM_EDIT_PASTESHORTCUT:
	case IDM_EDIT_PASTEHARDLINK:
	case IDM_EDIT_PASTE_SYMBOLIC_LINK:
	case IDM_EDIT_MOVETOFOLDER:
	case IDM_EDIT_COPYTOFOLDER:
	case IDM_EDIT_SELECTALL:
	case IDM_EDIT_INVERTSELECTION:
	case IDM_EDIT_SELECTALLOFSAMETYPE:
	case IDM_EDIT_SELECTNONE:
	case IDM_EDIT_WILDCARDSELECTION:
	case IDM_EDIT_WILDCARDDESELECT:
	case IDM_EDIT_RESOLVELINK:
	case IDM_VIEW_DUAL_PANE:
	case IDM_VIEW_STATUSBAR:
	case IDM_VIEW_FOLDERS:
	case IDM_VIEW_DISPLAYWINDOW:
	case IDM_VIEW_DECREASE_TEXT_SIZE:
	case IDM_VIEW_INCREASE_TEXT_SIZE:
	case IDA_RESET_TEXT_SIZE:
	case IDM_VIEW_CHANGEDISPLAYCOLOURS:
	case IDM_FILTER_FILTERRESULTS:
	case IDM_FILTER_ENABLE_FILTER:
	case IDM_VIEW_AUTOARRANGE:
	case IDM_VIEW_SHOWHIDDENFILES:
	case IDM_VIEW_REFRESH:
		m_commandController.ExecuteCommand(id);
		break;

	case IDM_SORTBY_MORE:
	case IDM_VIEW_SELECTCOLUMNS:
		OnSelectColumns();
		break;

	case IDM_VIEW_AUTOSIZECOLUMNS:
	case IDM_VIEW_SAVECOLUMNLAYOUTASDEFAULT:
	case IDM_ACTIONS_NEWFOLDER:
	case IDM_ACTIONS_SPLITFILE:
	case IDM_ACTIONS_MERGEFILES:
	case IDM_ACTIONS_DESTROYFILES:
	case IDM_GO_BACK:
	case IDM_GO_FORWARD:
	case IDM_GO_UP:
	case IDM_GO_QUICK_ACCESS:
	case IDM_GO_COMPUTER:
	case IDM_GO_DOCUMENTS:
	case IDM_GO_DOWNLOADS:
	case IDM_GO_MUSIC:
	case IDM_GO_PICTURES:
	case IDM_GO_VIDEOS:
	case IDM_GO_DESKTOP:
	case IDM_GO_RECYCLE_BIN:
	case IDM_GO_CONTROL_PANEL:
	case IDM_GO_PRINTERS:
	case IDM_GO_NETWORK:
	case IDM_GO_WSL_DISTRIBUTIONS:
	case IDM_BOOKMARKS_BOOKMARK_THIS_TAB:
	case IDM_BOOKMARKS_BOOKMARK_ALL_TABS:
	case IDM_BOOKMARKS_MANAGE_BOOKMARKS:
	case IDM_TOOLS_SEARCH:
	case IDM_TOOLS_CUSTOMIZECOLORS:
	case IDM_TOOLS_RUNSCRIPT:
	case IDM_TOOLS_OPTIONS:
	case IDM_WINDOW_SEARCH_TABS:
	case IDM_HELP_ONLINE_DOCUMENTATION:
	case IDM_HELP_CHECKFORUPDATES:
	case IDM_HELP_ABOUT:
	case IDA_SELECT_PREVIOUS_TAB:
	case IDA_SELECT_NEXT_TAB:
	case IDA_ADDRESSBAR:
	case IDA_COMBODROPDOWN:
	case IDA_PREVIOUSWINDOW:
	case IDA_NEXTWINDOW:
	case IDA_DUPLICATE_TAB:
	case IDA_HOME:
	case IDA_SELECT_TAB_1:
	case IDA_SELECT_TAB_2:
	case IDA_SELECT_TAB_3:
	case IDA_SELECT_TAB_4:
	case IDA_SELECT_TAB_5:
	case IDA_SELECT_TAB_6:
	case IDA_SELECT_TAB_7:
	case IDA_SELECT_TAB_8:
	case IDA_SELECT_LAST_TAB:
	case IDA_RESTORE_LAST_TAB:
	case IDM_CYCLE_VIEW:
		m_commandController.ExecuteCommand(id, DetermineOpenDisposition(false));
		break;
	}

	return 1;
}

LRESULT Explorerplusplus::HandleControlNotification(HWND hwnd, UINT notificationCode)
{
	UNREFERENCED_PARAMETER(hwnd);

	switch (notificationCode)
	{
	case CBN_DROPDOWN:
		AddPathsToComboBoxEx(m_addressBar->GetView()->GetHWND(),
			GetActiveShellBrowser()->GetDirectoryPath().c_str());
		break;
	}

	return 1;
}

void Explorerplusplus::OnCloneWindow()
{
	std::wstring currentDirectory = GetActiveShellBrowser()->GetDirectoryPath();

	TCHAR szQuotedCurrentDirectory[MAX_PATH];
	StringCchPrintf(szQuotedCurrentDirectory, std::size(szQuotedCurrentDirectory), _T("\"%s\""),
		currentDirectory.c_str());

	LaunchCurrentProcess(m_view.GetHWND(), szQuotedCurrentDirectory);
}

void Explorerplusplus::OnSelectColumns()
{
	auto *selectColumnsDialog = SelectColumnsDialog::Create(m_resourceLoader, m_view.GetHWND(),
		GetActivePane()->GetTabBar()->GetSelectedTab().GetShellBrowserImpl());
	selectColumnsDialog->ShowModalDialog();
}

/* Creates a new tab. If a folder is selected, that folder is opened in a new
 * tab, else the default directory is opened. */
void Explorerplusplus::OnNewTab()
{
	const Tab &selectedTab = GetActivePane()->GetTabBar()->GetSelectedTab();
	int selectionIndex = ListView_GetNextItem(selectedTab.GetShellBrowserImpl()->GetListView(), -1,
		LVNI_FOCUSED | LVNI_SELECTED);

	if (selectionIndex != -1)
	{
		auto fileFindData = selectedTab.GetShellBrowserImpl()->GetItemFileFindData(selectionIndex);

		/* If the selected item is a folder, open that folder in a new tab, else
		 * just use the default new tab directory. */
		if (WI_IsFlagSet(fileFindData.dwFileAttributes, FILE_ATTRIBUTE_DIRECTORY))
		{
			auto pidl = selectedTab.GetShellBrowserImpl()->GetItemCompleteIdl(selectionIndex);
			const auto &cols = selectedTab.GetShellBrowserImpl()->GetAllColumnSets();

			auto navigateParams = NavigateParams::Normal(pidl.get());
			GetActivePane()->GetTabBar()->CreateNewTab(navigateParams, { .selected = true },
				nullptr, &cols);
			return;
		}
	}

	/* Either no items are selected, or the focused + selected item was not a
	 * folder; open the default tab directory. */
	GetActivePane()->GetTabBar()->CreateNewTabInDefaultDirectory({ .selected = true });
}
