// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellBrowserFake.h"
#include "BrowserView.h"
#include "BrowserWindow.h"
#include "Config.h"
#include "PidlTestHelper.h"
#include "ShellBrowser/FolderSettings.h"
#include "ShellBrowser/PreservedShellBrowser.h"
#include "ShellBrowser/ShellNavigationController.h"
#include "ViewModeHelper.h"

ShellBrowserFake::ShellBrowserFake(BrowserWindow *browser,
	const PreservedShellBrowser &preservedShellBrowser, const ShellEnumerator *shellEnumerator,
	const ShellLinkResolver *shellLinkResolver, NavigationEvents *navigationEvents,
	const Config *config) :
	ShellBrowserFake(browser, shellEnumerator, shellLinkResolver, navigationEvents, config,
		preservedShellBrowser.folderSettings, &preservedShellBrowser.folderColumns)
{
	m_navigationController =
		std::make_unique<ShellNavigationController>(this, browser, &m_navigationManager,
			navigationEvents, preservedShellBrowser.history, preservedShellBrowser.currentEntry);
}

ShellBrowserFake::ShellBrowserFake(BrowserWindow *browser, const ShellEnumerator *shellEnumerator,
	const ShellLinkResolver *shellLinkResolver, NavigationEvents *navigationEvents,
	const Config *config, const FolderSettings &folderSettings,
	const FolderColumns *initialColumns) :
	m_view(browser->GetView()),
	m_folderSettings(folderSettings),
	m_folderColumns(initialColumns ? *initialColumns : config->globalFolderSettings.folderColumns),
	m_inlineExecutor(std::make_shared<concurrencpp::inline_executor>()),
	m_navigationManager(this, navigationEvents, shellEnumerator, nullptr, shellLinkResolver,
		m_inlineExecutor, m_inlineExecutor),
	m_navigationController(std::make_unique<ShellNavigationController>(this, browser,
		&m_navigationManager, navigationEvents, CreateSimplePidlForTest(L"c:\\initial_path")))
{
}

ShellBrowserFake::~ShellBrowserFake()
{
	m_destroyedSignal();

	m_inlineExecutor->shutdown();
}

// Although the ShellNavigationController can navigate to a path (by transforming it into a pidl),
// it requires that the path exist. This function will transform the path into a simple pidl, which
// doesn't require the path to exist.
void ShellBrowserFake::NavigateToPath(const std::wstring &path, HistoryEntryType addHistoryType,
	PidlAbsolute *outputPidl)
{
	PidlAbsolute pidl = CreateSimplePidlForTest(path);
	auto navigateParams = NavigateParams::Normal(pidl.Raw(), addHistoryType);
	m_navigationController->Navigate(navigateParams);

	if (outputPidl)
	{
		*outputPidl = pidl;
	}
}

NavigationManager *ShellBrowserFake::GetNavigationManager()
{
	return &m_navigationManager;
}

const NavigationManager *ShellBrowserFake::GetNavigationManager() const
{
	return &m_navigationManager;
}

ShellBrowserView *ShellBrowserFake::GetView()
{
	return &m_view;
}

const FolderSettings &ShellBrowserFake::GetFolderSettings() const
{
	return m_folderSettings;
}

ShellNavigationController *ShellBrowserFake::GetNavigationController() const
{
	return m_navigationController.get();
}

ViewMode ShellBrowserFake::GetViewMode() const
{
	return m_folderSettings.viewMode;
}

void ShellBrowserFake::SetViewMode(ViewMode viewMode)
{
	m_folderSettings.viewMode = viewMode;
}

void ShellBrowserFake::CycleViewMode(ViewModeCycleDirection direction)
{
	ViewMode newViewMode;

	if (direction == ShellBrowser::ViewModeCycleDirection::Forward)
	{
		newViewMode = GetNextViewMode(VIEW_MODES, m_folderSettings.viewMode);
	}
	else
	{
		newViewMode = GetPreviousViewMode(VIEW_MODES, m_folderSettings.viewMode);
	}

	SetViewMode(newViewMode);
}

std::vector<SortMode> ShellBrowserFake::GetAvailableSortModes() const
{
	return m_availableSortModes;
}

SortMode ShellBrowserFake::GetSortMode() const
{
	return m_folderSettings.sortMode;
}

void ShellBrowserFake::SetSortMode(SortMode sortMode)
{
	m_folderSettings.sortMode = sortMode;
}

SortDirection ShellBrowserFake::GetSortDirection() const
{
	return m_folderSettings.sortDirection;
}

void ShellBrowserFake::SetSortDirection(SortDirection direction)
{
	m_folderSettings.sortDirection = direction;
}

bool ShellBrowserFake::GetShowInGroups() const
{
	return m_folderSettings.showInGroups;
}

void ShellBrowserFake::SetShowInGroups(bool showInGroups)
{
	m_folderSettings.showInGroups = showInGroups;
}

SortMode ShellBrowserFake::GetGroupMode() const
{
	return m_folderSettings.groupMode;
}

void ShellBrowserFake::SetGroupMode(SortMode groupMode)
{
	m_folderSettings.groupMode = groupMode;
}

SortDirection ShellBrowserFake::GetGroupSortDirection() const
{
	return m_folderSettings.groupSortDirection;
}

void ShellBrowserFake::SetGroupSortDirection(SortDirection direction)
{
	m_folderSettings.groupSortDirection = direction;
}

bool ShellBrowserFake::GetShowHidden() const
{
	return m_folderSettings.showHidden;
}

void ShellBrowserFake::SetShowHidden(bool showHidden)
{
	m_folderSettings.showHidden = showHidden;
}

void ShellBrowserFake::SetAllColumnSets(const FolderColumns &folderColumns)
{
	m_folderColumns = folderColumns;
}

const FolderColumns &ShellBrowserFake::GetAllColumnSets() const
{
	return m_folderColumns;
}

FolderColumnSetType ShellBrowserFake::GetCurrentColumnSetType() const
{
	return FolderColumnSetType::FilesystemFolder;
}

void ShellBrowserFake::SetColumnSet(FolderColumnSetType columnSetType,
	const std::vector<Column_t> &columns)
{
	switch (columnSetType)
	{
	case FolderColumnSetType::ControlPanel:
		m_folderColumns.controlPanelColumns = columns;
		break;

	case FolderColumnSetType::MyComputer:
		m_folderColumns.myComputerColumns = columns;
		break;

	case FolderColumnSetType::RecycleBin:
		m_folderColumns.recycleBinColumns = columns;
		break;

	case FolderColumnSetType::Printers:
		m_folderColumns.printersColumns = columns;
		break;

	case FolderColumnSetType::NetworkConnections:
		m_folderColumns.networkConnectionsColumns = columns;
		break;

	case FolderColumnSetType::NetworkPlaces:
		m_folderColumns.myNetworkPlacesColumns = columns;
		break;

	case FolderColumnSetType::FilesystemFolder:
		m_folderColumns.realFolderColumns = columns;
		break;
	}
}

const std::vector<Column_t> &ShellBrowserFake::GetColumnSet(FolderColumnSetType columnSetType) const
{
	switch (columnSetType)
	{
	case FolderColumnSetType::ControlPanel:
		return m_folderColumns.controlPanelColumns;

	case FolderColumnSetType::MyComputer:
		return m_folderColumns.myComputerColumns;

	case FolderColumnSetType::RecycleBin:
		return m_folderColumns.recycleBinColumns;

	case FolderColumnSetType::Printers:
		return m_folderColumns.printersColumns;

	case FolderColumnSetType::NetworkConnections:
		return m_folderColumns.networkConnectionsColumns;

	case FolderColumnSetType::NetworkPlaces:
		return m_folderColumns.myNetworkPlacesColumns;

	case FolderColumnSetType::FilesystemFolder:
		return m_folderColumns.realFolderColumns;
	}

	LOG(FATAL) << "Invalid FolderColumnSetType value";
}

bool ShellBrowserFake::IsAutoArrangeEnabled() const
{
	return m_folderSettings.autoArrangeEnabled;
}

void ShellBrowserFake::SetAutoArrangeEnabled(bool enabled)
{
	m_folderSettings.autoArrangeEnabled = enabled;
}

void ShellBrowserFake::ArrangeIcons()
{
}

bool ShellBrowserFake::CanAutoSizeColumns() const
{
	return false;
}

void ShellBrowserFake::AutoSizeColumns()
{
}

void ShellBrowserFake::SaveColumnLayoutAsDefault()
{
}

bool ShellBrowserFake::CanCreateNewFolder() const
{
	return false;
}

void ShellBrowserFake::CreateNewFolder()
{
}

bool ShellBrowserFake::CanSplitFile() const
{
	return false;
}

void ShellBrowserFake::SplitFile()
{
}

bool ShellBrowserFake::CanMergeFiles() const
{
	return false;
}

void ShellBrowserFake::MergeFiles()
{
}

bool ShellBrowserFake::CanDestroyFiles() const
{
	return false;
}

void ShellBrowserFake::DestroyFiles()
{
}

bool ShellBrowserFake::CanShowLinkTarget() const
{
	return false;
}

void ShellBrowserFake::ShowLinkTarget()
{
}

std::vector<PidlAbsolute> ShellBrowserFake::GetSelectedItemPidls() const
{
	return {};
}

void ShellBrowserFake::SelectAllItems()
{
}

void ShellBrowserFake::InvertSelection()
{
}

void ShellBrowserFake::SelectAllOfSameType()
{
}

bool ShellBrowserFake::CanStartWildcardSelection(SelectionType selectionType) const
{
	UNREFERENCED_PARAMETER(selectionType);

	return false;
}

void ShellBrowserFake::StartWildcardSelection(SelectionType selectionType)
{
	UNREFERENCED_PARAMETER(selectionType);
}

void ShellBrowserFake::SelectItemsMatchingPattern(const std::wstring &pattern,
	SelectionType selectionType)
{
	UNREFERENCED_PARAMETER(pattern);
	UNREFERENCED_PARAMETER(selectionType);
}

bool ShellBrowserFake::CanClearSelection() const
{
	return false;
}

void ShellBrowserFake::ClearSelection()
{
}

std::wstring ShellBrowserFake::GetFilterText() const
{
	return m_folderSettings.filter;
}

void ShellBrowserFake::SetFilterText(const std::wstring &filter)
{
	m_folderSettings.filter = filter;
}

bool ShellBrowserFake::IsFilterCaseSensitive() const
{
	return m_folderSettings.filterCaseSensitive;
}

void ShellBrowserFake::SetFilterCaseSensitive(bool caseSensitive)
{
	m_folderSettings.filterCaseSensitive = caseSensitive;
}

bool ShellBrowserFake::IsFilterEnabled() const
{
	return m_folderSettings.filterEnabled;
}

void ShellBrowserFake::SetFilterEnabled(bool enabled)
{
	m_folderSettings.filterEnabled = enabled;
}

void ShellBrowserFake::EditFilterSettings()
{
}

bool ShellBrowserFake::CanSaveDirectoryListing() const
{
	return false;
}

void ShellBrowserFake::SaveDirectoryListing()
{
}

bool ShellBrowserFake::CanCopyColumnTextToClipboard() const
{
	return false;
}

void ShellBrowserFake::CopyColumnTextToClipboard()
{
}

WeakPtr<ShellBrowser> ShellBrowserFake::GetWeakPtr()
{
	return m_weakPtrFactory.GetWeakPtr();
}

boost::signals2::connection ShellBrowserFake::AddDestroyedObserver(
	const DestroyedSignal::slot_type &observer)
{
	return m_destroyedSignal.connect(observer);
}

void ShellBrowserFake::SetAvailableSortModes(const std::vector<SortMode> &sortModes)
{
	m_availableSortModes = sortModes;
}
