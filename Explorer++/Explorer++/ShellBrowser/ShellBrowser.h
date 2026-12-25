// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "SelectionType.h"
#include "ShellBrowser/FolderSettings.h"
#include "SortModes.h"
#include "ViewModes.h"
#include "../Helper/Pidl.h"
#include "../Helper/SortDirection.h"
#include "../Helper/WeakPtr.h"
#include <boost/signals2.hpp>
#include <vector>

struct Column_t;
struct FolderColumns;
struct FolderSettings;
class NavigationManager;
class NavigationRequest;
class ShellBrowserView;
class ShellNavigationController;
class Tab;

class ShellBrowser
{
public:
	using DestroyedSignal = boost::signals2::signal<void()>;

	enum class ViewModeCycleDirection
	{
		Forward,
		Backward
	};

	ShellBrowser();
	virtual ~ShellBrowser() = default;

	int GetId() const;

	virtual ShellBrowserView *GetView() = 0;

	Tab *GetTab();
	const Tab *GetTab() const;
	void SetTab(Tab *tab);

	const PidlAbsolute &GetDirectory() const;
	std::wstring GetDirectoryPath() const;
	const NavigationRequest *MaybeGetLatestActiveNavigation() const;

	virtual const FolderSettings &GetFolderSettings() const = 0;
	virtual ShellNavigationController *GetNavigationController() const = 0;

	virtual ViewMode GetViewMode() const = 0;
	virtual void SetViewMode(ViewMode viewMode) = 0;
	virtual void CycleViewMode(ViewModeCycleDirection direction) = 0;

	virtual std::vector<SortMode> GetAvailableSortModes() const = 0;
	virtual SortMode GetSortMode() const = 0;
	virtual void SetSortMode(SortMode sortMode) = 0;
	virtual SortDirection GetSortDirection() const = 0;
	virtual void SetSortDirection(SortDirection direction) = 0;

	bool CanEnableGroupMode() const;
	virtual bool GetShowInGroups() const = 0;
	virtual void SetShowInGroups(bool showInGroups) = 0;
	virtual SortMode GetGroupMode() const = 0;
	virtual void SetGroupMode(SortMode groupMode) = 0;
	virtual SortDirection GetGroupSortDirection() const = 0;
	virtual void SetGroupSortDirection(SortDirection direction) = 0;

	virtual bool GetShowHidden() const = 0;
	virtual void SetShowHidden(bool showHidden) = 0;

	virtual void SetAllColumnSets(const FolderColumns &folderColumns) = 0;
	virtual const FolderColumns &GetAllColumnSets() const = 0;

	virtual FolderColumnSetType GetCurrentColumnSetType() const = 0;
	virtual void SetColumnSet(FolderColumnSetType columnSetType,
		const std::vector<Column_t> &columns) = 0;
	virtual const std::vector<Column_t> &GetColumnSet(FolderColumnSetType columnSetType) const = 0;

	virtual bool IsAutoArrangeEnabled() const = 0;
	virtual void SetAutoArrangeEnabled(bool enabled) = 0;

	// When auto arrange is turned off, the icons will be positioned to match the width of the
	// window at the time of insertion. Calling this will cause the icons to arrange themselves
	// based on the current width of the window.
	virtual void ArrangeIcons() = 0;

	virtual bool CanAutoSizeColumns() const = 0;
	virtual void AutoSizeColumns() = 0;
	virtual void SaveColumnLayoutAsDefault() = 0;

	virtual bool CanCreateNewFolder() const = 0;
	virtual void CreateNewFolder() = 0;
	virtual bool CanSplitFile() const = 0;
	virtual void SplitFile() = 0;
	virtual bool CanMergeFiles() const = 0;
	virtual void MergeFiles() = 0;
	virtual bool CanDestroyFiles() const = 0;
	virtual void DestroyFiles() = 0;
	virtual bool CanShowLinkTarget() const = 0;
	virtual void ShowLinkTarget() = 0;

	virtual std::vector<PidlAbsolute> GetSelectedItemPidls() const = 0;
	virtual void SelectAllItems() = 0;
	virtual void InvertSelection() = 0;
	virtual void SelectAllOfSameType() = 0;
	virtual bool CanStartWildcardSelection(SelectionType selectionType) const = 0;
	virtual void StartWildcardSelection(SelectionType selectionType) = 0;
	virtual void SelectItemsMatchingPattern(const std::wstring &pattern,
		SelectionType selectionType) = 0;
	virtual bool CanClearSelection() const = 0;
	virtual void ClearSelection() = 0;

	virtual std::wstring GetFilterText() const = 0;
	virtual void SetFilterText(const std::wstring &filter) = 0;
	virtual bool IsFilterCaseSensitive() const = 0;
	virtual void SetFilterCaseSensitive(bool caseSensitive) = 0;
	virtual bool IsFilterEnabled() const = 0;
	virtual void SetFilterEnabled(bool enabled) = 0;
	virtual void EditFilterSettings() = 0;

	virtual bool CanSaveDirectoryListing() const = 0;
	virtual void SaveDirectoryListing() = 0;
	virtual bool CanCopyColumnTextToClipboard() const = 0;
	virtual void CopyColumnTextToClipboard() = 0;

	virtual WeakPtr<ShellBrowser> GetWeakPtr() = 0;

	virtual boost::signals2::connection AddDestroyedObserver(
		const DestroyedSignal::slot_type &observer) = 0;

protected:
	virtual NavigationManager *GetNavigationManager() = 0;
	virtual const NavigationManager *GetNavigationManager() const = 0;

private:
	static inline int idCounter = 1;
	const int m_id;

	Tab *m_tab = nullptr;
};
