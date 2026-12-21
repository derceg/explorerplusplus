// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BrowserCommandController.h"
#include "AboutDialog.h"
#include "AddressBarView.h"
#include "AppController.h"
#include "AppInfo.h"
#include "AppServices.h"
#include "Bookmarks/BookmarkHelper.h"
#include "Bookmarks/UI/ManageBookmarksDialog.h"
#include "BrowserCommands.h"
#include "BrowserView.h"
#include "BrowserWindow.h"
#include "Config.h"
#include "CustomizeColorsDialog.h"
#include "DisplayColoursDialog.h"
#include "MainResource.h"
#include "ModelessDialogHelper.h"
#include "NavigationHelper.h"
#include "OptionsDialog.h"
#include "PlatformContext.h"
#include "ScriptingDialog.h"
#include "SearchDialog.h"
#include "SearchTabsDialog.h"
#include "SearchTabsModel.h"
#include "SelectColumnsDialog.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellNavigationController.h"
#include "SystemFontHelper.h"
#include "TabBar.h"
#include "TabRestorer.h"
#include "UpdateCheckDialog.h"
#include "../Helper/ClipboardHelper.h"
#include "../Helper/DpiCompatibility.h"
#include "../Helper/FileActionHandler.h"
#include <memory>

using namespace std::string_literals;

namespace
{

constexpr bool AreSelectTabItemIdsContiguous()
{
	constexpr int ids[] = { IDA_SELECT_TAB_1, IDA_SELECT_TAB_2, IDA_SELECT_TAB_3, IDA_SELECT_TAB_4,
		IDA_SELECT_TAB_5, IDA_SELECT_TAB_6, IDA_SELECT_TAB_7, IDA_SELECT_TAB_8 };

	for (size_t i = 1; i < std::size(ids); i++)
	{
		if (ids[i] != (ids[i - 1] + 1))
		{
			return false;
		}
	}

	return true;
}

// It's assumed below that the select tab item IDs are contiguous, which is why this check is
// present.
static_assert(AreSelectTabItemIdsContiguous());

}

BrowserCommandController::BrowserCommandController(BrowserWindow *browser,
	AppServices *appServices) :
	m_browser(browser),
	m_appServices(appServices),
	m_config(appServices->GetConfig())
{
}

bool BrowserCommandController::IsCommandEnabled(int command) const
{
	if (IsCommandContextSensitive(command))
	{
		return m_browser->GetCommandTargetManager()->GetCurrentTarget()->IsCommandEnabled(command);
	}

	switch (command)
	{
	case IDM_FILE_CLOSETAB:
		return m_browser->GetActiveTabBar()->CanCloseTab(
			m_browser->GetActiveTabBar()->GetSelectedTab());

	case IDM_FILE_SAVEDIRECTORYLISTING:
		return GetActiveShellBrowser()->CanSaveDirectoryListing();

	case IDM_FILE_OPENCOMMANDPROMPT:
	case IDM_FILE_OPENCOMMANDPROMPTADMINISTRATOR:
		return CanStartCommandPrompt();

	case IDM_FILE_COPYCOLUMNTEXT:
		return GetActiveShellBrowser()->CanCopyColumnTextToClipboard();

	case IDM_EDIT_UNDO:
		return m_appServices->GetFileActionHandler()->CanUndo();

	case IDM_EDIT_SELECTNONE:
		return GetActiveShellBrowser()->CanClearSelection();

	case IDM_EDIT_WILDCARDDESELECT:
		return GetActiveShellBrowser()->CanStartWildcardSelection(SelectionType::Deselect);

	case IDM_EDIT_RESOLVELINK:
		return GetActiveShellBrowser()->CanShowLinkTarget();

	case IDM_VIEW_DECREASE_TEXT_SIZE:
		return CanChangeMainFontSize(FontSizeType::Decrease);

	case IDM_VIEW_INCREASE_TEXT_SIZE:
		return CanChangeMainFontSize(FontSizeType::Increase);

	case IDM_VIEW_AUTOARRANGE:
		return CanAutoArrange();

	case IDM_VIEW_AUTOSIZECOLUMNS:
		return GetActiveShellBrowser()->CanAutoSizeColumns();

	case IDM_ACTIONS_NEWFOLDER:
		return GetActiveShellBrowser()->CanCreateNewFolder();

	case IDM_ACTIONS_SPLITFILE:
		return GetActiveShellBrowser()->CanSplitFile();

	case IDM_ACTIONS_MERGEFILES:
		return GetActiveShellBrowser()->CanMergeFiles();

	case IDM_ACTIONS_DESTROYFILES:
		return GetActiveShellBrowser()->CanDestroyFiles();

	case IDM_GO_BACK:
		return GetActiveShellBrowser()->GetNavigationController()->CanGoBack();

	case IDM_GO_FORWARD:
		return GetActiveShellBrowser()->GetNavigationController()->CanGoForward();

	case IDM_GO_UP:
		return GetActiveShellBrowser()->GetNavigationController()->CanGoUp();
	}

	return true;
}

bool BrowserCommandController::CanStartCommandPrompt() const
{
	const auto *shellBrowser = GetActiveShellBrowser();
	return !!MaybeGetWorkingDirectoryForFolder(shellBrowser->GetDirectory());
}

bool BrowserCommandController::CanChangeMainFontSize(FontSizeType sizeType) const
{
	auto &mainFont = m_config->mainFont.get();

	if (!mainFont)
	{
		return true;
	}

	if (sizeType == FontSizeType::Decrease)
	{
		return mainFont->GetSize() > CustomFont::MINIMUM_SIZE;
	}
	else
	{
		return mainFont->GetSize() < CustomFont::MAXIMUM_SIZE;
	}
}

bool BrowserCommandController::CanAutoArrange() const
{
	auto viewMode = GetActiveShellBrowser()->GetViewMode();
	return viewMode != ViewMode::Details && viewMode != ViewMode::List;
}

void BrowserCommandController::ExecuteCommand(int command, OpenFolderDisposition disposition)
{
	if (!IsCommandEnabled(command))
	{
		return;
	}

	if (IsCommandContextSensitive(command))
	{
		m_browser->GetCommandTargetManager()->GetCurrentTarget()->ExecuteCommand(command);
		return;
	}

	switch (command)
	{
	case IDM_FILE_NEWTAB:
		OnNewTab();
		break;

	case IDM_FILE_CLOSETAB:
		OnCloseTab();
		break;

	case IDM_FILE_NEW_WINDOW:
		BrowserCommands::NewWindow(m_browser, m_appServices->GetBrowserWindowFactory());
		break;

	case IDM_FILE_CLONEWINDOW:
		OnCloneWindow();
		break;

	case IDM_FILE_SAVEDIRECTORYLISTING:
		GetActiveShellBrowser()->SaveDirectoryListing();
		break;

	case IDM_FILE_OPENCOMMANDPROMPT:
		StartCommandPrompt();
		break;

	case IDM_FILE_OPENCOMMANDPROMPTADMINISTRATOR:
		StartCommandPrompt(LaunchProcessFlags::Elevated);
		break;

	case IDM_FILE_COPYFOLDERPATH:
		CopyFolderPath();
		break;

	case IDM_FILE_COPYCOLUMNTEXT:
		GetActiveShellBrowser()->CopyColumnTextToClipboard();
		break;

	case IDM_FILE_EXIT:
		m_appServices->GetAppController()->TryExit();
		break;

	case IDM_EDIT_UNDO:
		m_appServices->GetFileActionHandler()->Undo();
		break;

	case IDM_EDIT_SELECTALL:
		GetActiveShellBrowser()->SelectAllItems();
		break;

	case IDM_EDIT_INVERTSELECTION:
		GetActiveShellBrowser()->InvertSelection();
		break;

	case IDM_EDIT_SELECTALLOFSAMETYPE:
		GetActiveShellBrowser()->SelectAllOfSameType();
		break;

	case IDM_EDIT_SELECTNONE:
		GetActiveShellBrowser()->ClearSelection();
		break;

	case IDM_EDIT_WILDCARDSELECTION:
		GetActiveShellBrowser()->StartWildcardSelection(SelectionType::Select);
		break;

	case IDM_EDIT_WILDCARDDESELECT:
		GetActiveShellBrowser()->StartWildcardSelection(SelectionType::Deselect);
		break;

	case IDM_EDIT_RESOLVELINK:
		GetActiveShellBrowser()->ShowLinkTarget();
		break;

	case IDM_VIEW_DUAL_PANE:
		m_config->dualPane = !m_config->dualPane;
		break;

	case IDM_VIEW_STATUSBAR:
		m_config->showStatusBar = !m_config->showStatusBar.get();
		break;

	case IDM_VIEW_FOLDERS:
		m_config->showFolders = !m_config->showFolders.get();
		break;

	case IDM_VIEW_DISPLAYWINDOW:
		m_config->showDisplayWindow = !m_config->showDisplayWindow.get();
		break;

	case IDM_VIEW_DECREASE_TEXT_SIZE:
		OnChangeMainFontSize(FontSizeType::Decrease);
		break;

	case IDM_VIEW_INCREASE_TEXT_SIZE:
		OnChangeMainFontSize(FontSizeType::Increase);
		break;

	case IDA_RESET_TEXT_SIZE:
		OnResetMainFontSize();
		break;

	case IDM_VIEW_AUTOARRANGE:
		GetActiveShellBrowser()->SetAutoArrangeEnabled(
			!GetActiveShellBrowser()->IsAutoArrangeEnabled());
		break;

	case IDM_VIEW_SHOWHIDDENFILES:
		GetActiveShellBrowser()->SetShowHidden(!GetActiveShellBrowser()->GetShowHidden());
		break;

	case IDM_VIEW_REFRESH:
		GetActiveShellBrowser()->GetNavigationController()->Refresh();
		break;

	case IDM_VIEW_SELECTCOLUMNS:
		OnSelectColumns();
		break;

	case IDM_VIEW_AUTOSIZECOLUMNS:
		GetActiveShellBrowser()->AutoSizeColumns();
		break;

	case IDM_VIEW_SAVECOLUMNLAYOUTASDEFAULT:
		GetActiveShellBrowser()->SaveColumnLayoutAsDefault();
		break;

	case IDM_VIEW_CHANGEDISPLAYCOLOURS:
		OnChangeDisplayColors();
		break;

	case IDM_FILTER_FILTERRESULTS:
		GetActiveShellBrowser()->EditFilterSettings();
		break;

	case IDM_FILTER_ENABLE_FILTER:
		GetActiveShellBrowser()->SetFilterEnabled(!GetActiveShellBrowser()->IsFilterEnabled());
		break;

	case IDM_ACTIONS_NEWFOLDER:
		GetActiveShellBrowser()->CreateNewFolder();
		break;

	case IDM_ACTIONS_SPLITFILE:
		GetActiveShellBrowser()->SplitFile();
		break;

	case IDM_ACTIONS_MERGEFILES:
		GetActiveShellBrowser()->MergeFiles();
		break;

	case IDM_ACTIONS_DESTROYFILES:
		GetActiveShellBrowser()->DestroyFiles();
		break;

	case IDM_GO_BACK:
		GoBack(disposition);
		break;

	case IDM_GO_FORWARD:
		GoForward(disposition);
		break;

	case IDM_GO_UP:
		GoUp(disposition);
		break;

	case IDM_GO_QUICK_ACCESS:
		GoToPath(QUICK_ACCESS_PATH, disposition);
		break;

	case IDM_GO_COMPUTER:
		GoToKnownFolder(FOLDERID_ComputerFolder, disposition);
		break;

	case IDM_GO_DOCUMENTS:
		GoToKnownFolder(FOLDERID_Documents, disposition);
		break;

	case IDM_GO_DOWNLOADS:
		GoToKnownFolder(FOLDERID_Downloads, disposition);
		break;

	case IDM_GO_MUSIC:
		GoToKnownFolder(FOLDERID_Music, disposition);
		break;

	case IDM_GO_PICTURES:
		GoToKnownFolder(FOLDERID_Pictures, disposition);
		break;

	case IDM_GO_VIDEOS:
		GoToKnownFolder(FOLDERID_Videos, disposition);
		break;

	case IDM_GO_DESKTOP:
		GoToKnownFolder(FOLDERID_Desktop, disposition);
		break;

	case IDM_GO_RECYCLE_BIN:
		GoToKnownFolder(FOLDERID_RecycleBinFolder, disposition);
		break;

	case IDM_GO_CONTROL_PANEL:
		GoToKnownFolder(FOLDERID_ControlPanelFolder, disposition);
		break;

	case IDM_GO_PRINTERS:
		GoToKnownFolder(FOLDERID_PrintersFolder, disposition);
		break;

	case IDM_GO_NETWORK:
		GoToKnownFolder(FOLDERID_NetworkFolder, disposition);
		break;

	case IDM_GO_WSL_DISTRIBUTIONS:
		GoToPath(WSL_DISTRIBUTIONS_PATH, disposition);
		break;

	case IDM_BOOKMARKS_BOOKMARK_THIS_TAB:
		BookmarkHelper::AddBookmarkItem(m_appServices->GetBookmarkTree(),
			BookmarkItem::Type::Bookmark, nullptr, std::nullopt, m_browser->GetView()->GetHWND(),
			m_browser, m_appServices->GetAcceleratorManager(), m_appServices->GetResourceLoader(),
			m_appServices->GetPlatformContext());
		break;

	case IDM_BOOKMARKS_BOOKMARK_ALL_TABS:
		BookmarkHelper::BookmarkAllTabs(m_appServices->GetBookmarkTree(), m_browser,
			m_appServices->GetPlatformContext(), m_appServices->GetAcceleratorManager(),
			m_appServices->GetResourceLoader());
		break;

	case IDM_BOOKMARKS_MANAGE_BOOKMARKS:
		CreateOrSwitchToModelessDialog(m_appServices->GetModelessDialogList(),
			L"ManageBookmarksDialog",
			[this]
			{
				return ManageBookmarksDialog::Create(m_browser->GetView()->GetHWND(),
					m_appServices);
			});
		break;

	case IDM_TOOLS_SEARCH:
		OnSearch();
		break;

	case IDM_TOOLS_CUSTOMIZECOLORS:
		OnCustomizeColors();
		break;

	case IDM_TOOLS_RUNSCRIPT:
		OnRunScript();
		break;

	case IDM_TOOLS_OPTIONS:
		OnShowOptions();
		break;

	case IDM_WINDOW_SEARCH_TABS:
		OnSearchTabs();
		break;

	case IDM_HELP_ONLINE_DOCUMENTATION:
		OnOpenOnlineDocumentation();
		break;

	case IDM_HELP_CHECKFORUPDATES:
		OnCheckForUpdates();
		break;

	case IDM_HELP_ABOUT:
		OnAbout();
		break;

	case IDA_SELECT_PREVIOUS_TAB:
		m_browser->GetActiveTabBar()->SelectAdjacentTab(TabBar::SelectionDirection::Previous);
		break;

	case IDA_SELECT_NEXT_TAB:
		m_browser->GetActiveTabBar()->SelectAdjacentTab(TabBar::SelectionDirection::Next);
		break;

	case IDA_ADDRESSBAR:
		m_browser->GetView()->GetAddressBarView()->Focus();
		break;

	case IDA_COMBODROPDOWN:
		m_browser->GetView()->GetAddressBarView()->ShowDropDown();
		break;

	case IDA_PREVIOUSWINDOW:
		m_browser->GetView()->FocusNextWindow(BrowserView::FocusChangeDirection::Previous);
		break;

	case IDA_NEXTWINDOW:
		m_browser->GetView()->FocusNextWindow(BrowserView::FocusChangeDirection::Next);
		break;

	case IDA_DUPLICATE_TAB:
		OnDuplicateTab();
		break;

	case IDA_HOME:
		GetActiveShellBrowser()->GetNavigationController()->Navigate(m_config->defaultTabDirectory);
		break;

	case IDA_SELECT_TAB_1:
	case IDA_SELECT_TAB_2:
	case IDA_SELECT_TAB_3:
	case IDA_SELECT_TAB_4:
	case IDA_SELECT_TAB_5:
	case IDA_SELECT_TAB_6:
	case IDA_SELECT_TAB_7:
	case IDA_SELECT_TAB_8:
		OnSelectTabAtIndex(command - IDA_SELECT_TAB_1);
		break;

	case IDA_SELECT_LAST_TAB:
		OnSelectLastTab();
		break;

	case IDA_RESTORE_LAST_TAB:
		m_appServices->GetTabRestorer()->RestoreLastTab();
		break;

	case IDM_CYCLE_VIEW:
		GetActiveShellBrowser()->CycleViewMode(ShellBrowser::ViewModeCycleDirection::Forward);
		break;

	default:
		DCHECK(false);
		break;
	}
}

bool BrowserCommandController::IsCommandContextSensitive(int command) const
{
	switch (command)
	{
	// These commands are context-sensitive (i.e. they depend on the active target).
	case IDM_FILE_COPYITEMPATH:
	case IDM_FILE_COPYUNIVERSALFILEPATHS:
	case IDM_FILE_SETFILEATTRIBUTES:
	case IDM_FILE_DELETE:
	case IDM_FILE_DELETEPERMANENTLY:
	case IDM_FILE_RENAME:
	case IDM_FILE_PROPERTIES:
	case IDM_EDIT_CUT:
	case IDM_EDIT_COPY:
	case IDM_EDIT_PASTE:
	case IDM_EDIT_PASTESHORTCUT:
	case IDM_EDIT_PASTEHARDLINK:
	case IDM_EDIT_PASTE_SYMBOLIC_LINK:
	case IDM_EDIT_MOVETOFOLDER:
	case IDM_EDIT_COPYTOFOLDER:
		return true;

	default:
		return false;
	}
}

void BrowserCommandController::OnNewTab()
{
	auto selectedItemPidls = GetActiveShellBrowser()->GetSelectedItemPidls();

	if (!selectedItemPidls.empty())
	{
		const auto &pidl = selectedItemPidls[0];

		if (ShouldOpenAsFolder(pidl, m_config))
		{
			m_browser->OpenItem(pidl.Raw(), OpenFolderDisposition::ForegroundTab);
			return;
		}
	}

	m_browser->OpenDefaultItem(OpenFolderDisposition::ForegroundTab);
}

void BrowserCommandController::OnCloseTab()
{
	auto *tabBar = m_browser->GetActiveTabBar();
	tabBar->CloseTab(tabBar->GetSelectedTab());
}

void BrowserCommandController::OnCloneWindow()
{
	std::wstring currentDirectory = GetActiveShellBrowser()->GetDirectoryPath();
	auto quotedCurrentDirectory = L"\"" + currentDirectory + L"\"";
	LaunchCurrentProcess(m_browser->GetView()->GetHWND(), quotedCurrentDirectory);
}

void BrowserCommandController::StartCommandPrompt(LaunchProcessFlags flags)
{
	wil::unique_cotaskmem_string systemPath;
	HRESULT hr = SHGetKnownFolderPath(FOLDERID_System, KF_FLAG_DEFAULT, nullptr, &systemPath);

	if (FAILED(hr))
	{
		return;
	}

	std::filesystem::path fullPath(systemPath.get());
	fullPath /= L"cmd.exe";

	const auto *shellBrowser = GetActiveShellBrowser();
	auto workingDirectory = MaybeGetWorkingDirectoryForFolder(shellBrowser->GetDirectory());

	if (!workingDirectory)
	{
		return;
	}

	std::wstring parameters;

	if (WI_IsFlagSet(flags, LaunchProcessFlags::Elevated))
	{
		parameters = L"/K cd /d "s + *workingDirectory;
	}

	LaunchProcess(nullptr, fullPath.c_str(), parameters, *workingDirectory, flags);
}

void BrowserCommandController::CopyFolderPath() const
{
	const auto *shellBrowser = GetActiveShellBrowser();
	CopyItemPathsToClipboard(m_appServices->GetPlatformContext()->GetClipboardStore(),
		{ shellBrowser->GetDirectory() }, PathType::Parsing);
}

void BrowserCommandController::OnChangeMainFontSize(FontSizeType sizeType)
{
	auto &mainFont = m_config->mainFont.get();
	std::wstring updatedFontName;
	int updatedFontSize;

	if (mainFont)
	{
		updatedFontName = mainFont->GetName();
		updatedFontSize = mainFont->GetSize();
	}
	else
	{
		auto systemLogFont = GetDefaultSystemFontForDefaultDpi();
		int systemFontSize = std::abs(
			DpiCompatibility::GetInstance().PixelsToPointsForDefaultDpi(systemLogFont.lfHeight));

		updatedFontName = systemLogFont.lfFaceName;
		updatedFontSize = systemFontSize;
	}

	if (sizeType == FontSizeType::Decrease)
	{
		updatedFontSize -= FONT_SIZE_CHANGE_DELTA;
	}
	else
	{
		updatedFontSize += FONT_SIZE_CHANGE_DELTA;
	}

	m_config->mainFont = CustomFont(updatedFontName, updatedFontSize);
}

void BrowserCommandController::OnResetMainFontSize()
{
	auto &mainFont = m_config->mainFont.get();

	if (!mainFont)
	{
		// The default font is being used, so the font size is currently the default size and
		// nothing needs to change.
		return;
	}

	auto systemLogFont = GetDefaultSystemFontForDefaultDpi();
	int systemFontSize = std::abs(
		DpiCompatibility::GetInstance().PixelsToPointsForDefaultDpi(systemLogFont.lfHeight));

	// Different fonts can have different metrics, so there isn't really a concept of a "default"
	// font size. The size of the default system font is taken as a reasonable proxy. This also
	// means that if the user only changes the font size (while still using the system font),
	// resetting the font size will work as expected.
	m_config->mainFont = CustomFont(mainFont->GetName(), systemFontSize);
}

void BrowserCommandController::OnSelectColumns()
{
	auto *selectColumnsDialog = SelectColumnsDialog::Create(m_appServices->GetResourceLoader(),
		m_browser->GetView()->GetHWND(), GetActiveShellBrowser()->GetWeakPtr());
	selectColumnsDialog->ShowModalDialog();
}

void BrowserCommandController::OnChangeDisplayColors()
{
	auto *displayColoursDialog = DisplayColoursDialog::Create(m_appServices->GetResourceLoader(),
		m_browser->GetView()->GetHWND(), m_config);
	displayColoursDialog->ShowModalDialog();
}

void BrowserCommandController::GoBack(OpenFolderDisposition disposition)
{
	auto *shellBrowser = GetActiveShellBrowser();

	if (disposition == OpenFolderDisposition::CurrentTab)
	{
		shellBrowser->GetNavigationController()->GoBack();
	}
	else
	{
		auto *entry = shellBrowser->GetNavigationController()->GetEntry(-1);

		if (!entry)
		{
			return;
		}

		m_browser->OpenItem(entry->GetPidl().Raw(), disposition);
	}
}

void BrowserCommandController::GoForward(OpenFolderDisposition disposition)
{
	auto *shellBrowser = GetActiveShellBrowser();

	if (disposition == OpenFolderDisposition::CurrentTab)
	{
		shellBrowser->GetNavigationController()->GoForward();
	}
	else
	{
		auto *entry = shellBrowser->GetNavigationController()->GetEntry(1);

		if (!entry)
		{
			return;
		}

		m_browser->OpenItem(entry->GetPidl().Raw(), disposition);
	}
}

void BrowserCommandController::GoUp(OpenFolderDisposition disposition)
{
	auto *shellBrowser = GetActiveShellBrowser();

	if (disposition == OpenFolderDisposition::CurrentTab)
	{
		shellBrowser->GetNavigationController()->GoUp();
	}
	else
	{
		auto *currentEntry = shellBrowser->GetNavigationController()->GetCurrentEntry();

		unique_pidl_absolute pidlParent;
		HRESULT hr =
			GetVirtualParentPath(currentEntry->GetPidl().Raw(), wil::out_param(pidlParent));

		if (FAILED(hr))
		{
			return;
		}

		m_browser->OpenItem(pidlParent.get(), disposition);
	}
}

void BrowserCommandController::GoToPath(const std::wstring &path, OpenFolderDisposition disposition)
{
	m_browser->OpenItem(path, disposition);
}

void BrowserCommandController::GoToKnownFolder(REFKNOWNFOLDERID knownFolderId,
	OpenFolderDisposition disposition)
{
	unique_pidl_absolute pidl;
	HRESULT hr =
		SHGetKnownFolderIDList(knownFolderId, KF_FLAG_DEFAULT, nullptr, wil::out_param(pidl));

	if (FAILED(hr))
	{
		return;
	}

	m_browser->OpenItem(pidl.get(), disposition);
}

void BrowserCommandController::OnSearch()
{
	CreateOrSwitchToModelessDialog(m_appServices->GetModelessDialogList(), L"SearchDialog",
		[this]
		{
			return SearchDialog::Create(m_appServices->GetResourceLoader(),
				m_browser->GetView()->GetHWND(), GetActiveShellBrowser()->GetDirectoryPath(),
				m_appServices->GetBrowserList(), m_appServices->GetAcceleratorManager());
		});
}

void BrowserCommandController::OnCustomizeColors()
{
	auto *customizeColorsDialog = CustomizeColorsDialog::Create(m_appServices->GetResourceLoader(),
		m_browser->GetView()->GetHWND(), m_appServices->GetColorRuleModel());
	customizeColorsDialog->ShowModalDialog();
}

void BrowserCommandController::OnRunScript()
{
	CreateOrSwitchToModelessDialog(m_appServices->GetModelessDialogList(), L"ScriptingDialog",
		[this]
		{
			return ScriptingDialog::Create(m_appServices->GetResourceLoader(),
				m_browser->GetView()->GetHWND(), m_appServices);
		});
}

void BrowserCommandController::OnShowOptions()
{
	CreateOrSwitchToModelessDialog(m_appServices->GetModelessDialogList(), L"OptionsDialog",
		[this]
		{
			return OptionsDialog::Create(m_appServices->GetResourceLoader(),
				m_browser->GetView()->GetHWND(), m_appServices->GetAppController(), m_config,
				m_appServices->GetDarkModeManager(), m_appServices->GetWindowThemeManager(),
				m_appServices->GetTabList());
		});
}

void BrowserCommandController::OnSearchTabs()
{
	CreateOrSwitchToModelessDialog(m_appServices->GetModelessDialogList(), L"SearchTabsDialog",
		[this]
		{
			auto searchTabsModel = std::make_unique<SearchTabsModel>(m_appServices->GetTabList(),
				m_appServices->GetTabEvents(), m_appServices->GetShellBrowserEvents(),
				m_appServices->GetNavigationEvents());

			return SearchTabsDialog::Create(m_browser->GetView()->GetHWND(),
				std::move(searchTabsModel), m_appServices->GetTabList(),
				m_appServices->GetIconFetcher(),
				m_appServices->GetPlatformContext()->GetKeyboardState(),
				m_appServices->GetAcceleratorManager(), m_appServices->GetResourceLoader());
		});
}

void BrowserCommandController::OnOpenOnlineDocumentation()
{
	ShellExecute(nullptr, L"open", AppInfo::DOCUMENTATION_URL, nullptr, nullptr, SW_SHOWNORMAL);
}

void BrowserCommandController::OnCheckForUpdates()
{
	auto *updateCheckDialog = UpdateCheckDialog::Create(m_appServices->GetResourceLoader(),
		m_browser->GetView()->GetHWND());
	updateCheckDialog->ShowModalDialog();
}

void BrowserCommandController::OnAbout()
{
	auto *aboutDialog =
		AboutDialog::Create(m_appServices->GetResourceLoader(), m_browser->GetView()->GetHWND());
	aboutDialog->ShowModalDialog();
}

void BrowserCommandController::OnDuplicateTab()
{
	auto *tabBar = m_browser->GetActiveTabBar();
	tabBar->DuplicateTab(tabBar->GetSelectedTab());
}

void BrowserCommandController::OnSelectTabAtIndex(int index)
{
	auto *tabBar = m_browser->GetActiveTabBar();
	int numTabs = tabBar->GetNumTabs();
	int selectionIndex;

	if (index < numTabs)
	{
		selectionIndex = index;
	}
	else
	{
		selectionIndex = numTabs - 1;
	}

	tabBar->SelectTabAtIndex(selectionIndex);
}

void BrowserCommandController::OnSelectLastTab()
{
	auto *tabBar = m_browser->GetActiveTabBar();
	int numTabs = tabBar->GetNumTabs();
	tabBar->SelectTabAtIndex(numTabs - 1);
}

ShellBrowser *BrowserCommandController::GetActiveShellBrowser()
{
	return m_browser->GetActiveShellBrowser();
}

const ShellBrowser *BrowserCommandController::GetActiveShellBrowser() const
{
	return m_browser->GetActiveShellBrowser();
}
