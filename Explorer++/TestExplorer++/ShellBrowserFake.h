// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellBrowser/FolderSettings.h"
#include "ShellBrowser/NavigateParams.h"
#include "ShellBrowser/NavigationManager.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellBrowserView.h"
#include "../Helper/Pidl.h"
#include "../Helper/WeakPtrFactory.h"
#include <concurrencpp/concurrencpp.h>
#include <memory>
#include <vector>

class BrowserWindow;
struct Config;
class NavigationEvents;
struct PreservedShellBrowser;
class ShellEnumerator;
class ShellLinkResolver;
class ShellNavigationController;

class ShellBrowserFake : public ShellBrowser
{
public:
	ShellBrowserFake(BrowserWindow *browser, const PreservedShellBrowser &preservedShellBrowser,
		const ShellEnumerator *shellEnumerator, const ShellLinkResolver *shellLinkResolver,
		NavigationEvents *navigationEvents, const Config *config);
	ShellBrowserFake(BrowserWindow *browser, const ShellEnumerator *shellEnumerator,
		const ShellLinkResolver *shellLinkResolver, NavigationEvents *navigationEvents,
		const Config *config, const FolderSettings &folderSettings = {},
		const FolderColumns *initialColumns = nullptr);
	~ShellBrowserFake();

	void NavigateToPath(const std::wstring &path,
		HistoryEntryType addHistoryType = HistoryEntryType::AddEntry,
		PidlAbsolute *outputPidl = nullptr);

	// ShellBrowser
	ShellBrowserView *GetView() override;
	const FolderSettings &GetFolderSettings() const override;
	ShellNavigationController *GetNavigationController() const override;
	ViewMode GetViewMode() const override;
	void SetViewMode(ViewMode viewMode) override;
	void CycleViewMode(ViewModeCycleDirection direction) override;
	std::vector<SortMode> GetAvailableSortModes() const override;
	SortMode GetSortMode() const override;
	void SetSortMode(SortMode sortMode) override;
	SortDirection GetSortDirection() const override;
	void SetSortDirection(SortDirection direction) override;
	bool GetShowInGroups() const override;
	void SetShowInGroups(bool showInGroups) override;
	SortMode GetGroupMode() const override;
	void SetGroupMode(SortMode groupMode) override;
	SortDirection GetGroupSortDirection() const override;
	void SetGroupSortDirection(SortDirection direction) override;
	bool GetShowHidden() const override;
	void SetShowHidden(bool showHidden) override;
	void SetAllColumnSets(const FolderColumns &folderColumns) override;
	const FolderColumns &GetAllColumnSets() const override;
	FolderColumnSetType GetCurrentColumnSetType() const override;
	void SetColumnSet(FolderColumnSetType columnSetType,
		const std::vector<Column_t> &columns) override;
	const std::vector<Column_t> &GetColumnSet(FolderColumnSetType columnSetType) const override;
	bool IsAutoArrangeEnabled() const override;
	void SetAutoArrangeEnabled(bool enabled) override;
	void ArrangeIcons() override;
	bool CanAutoSizeColumns() const override;
	void AutoSizeColumns() override;
	void SaveColumnLayoutAsDefault() override;
	bool CanCreateNewFolder() const override;
	void CreateNewFolder() override;
	bool CanSplitFile() const override;
	void SplitFile() override;
	bool CanMergeFiles() const override;
	void MergeFiles() override;
	bool CanDestroyFiles() const override;
	void DestroyFiles() override;
	bool CanShowLinkTarget() const override;
	void ShowLinkTarget() override;
	std::vector<PidlAbsolute> GetSelectedItemPidls() const override;
	void SelectAllItems() override;
	void InvertSelection() override;
	void SelectAllOfSameType() override;
	bool CanStartWildcardSelection(SelectionType selectionType) const override;
	void StartWildcardSelection(SelectionType selectionType) override;
	void SelectItemsMatchingPattern(const std::wstring &pattern,
		SelectionType selectionType) override;
	bool CanClearSelection() const override;
	void ClearSelection() override;
	std::wstring GetFilterText() const override;
	void SetFilterText(const std::wstring &filter) override;
	bool IsFilterCaseSensitive() const override;
	void SetFilterCaseSensitive(bool caseSensitive) override;
	bool IsFilterEnabled() const override;
	void SetFilterEnabled(bool enabled) override;
	void EditFilterSettings() override;
	bool CanSaveDirectoryListing() const override;
	void SaveDirectoryListing() override;
	bool CanCopyColumnTextToClipboard() const override;
	void CopyColumnTextToClipboard() override;
	WeakPtr<ShellBrowser> GetWeakPtr() override;
	boost::signals2::connection AddDestroyedObserver(
		const DestroyedSignal::slot_type &observer) override;

	void SetAvailableSortModes(const std::vector<SortMode> &sortModes);

protected:
	NavigationManager *GetNavigationManager() override;
	const NavigationManager *GetNavigationManager() const override;

private:
	ShellBrowserView m_view;
	FolderSettings m_folderSettings;
	FolderColumns m_folderColumns;
	const std::shared_ptr<concurrencpp::inline_executor> m_inlineExecutor;
	NavigationManager m_navigationManager;
	std::unique_ptr<ShellNavigationController> m_navigationController;
	std::vector<SortMode> m_availableSortModes;
	DestroyedSignal m_destroyedSignal;

	WeakPtrFactory<ShellBrowserFake> m_weakPtrFactory{ this };
};
