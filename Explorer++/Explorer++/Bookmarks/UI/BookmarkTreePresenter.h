// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Bookmarks/BookmarkHelper.h"
#include "Bookmarks/UI/BookmarkDropTargetDelegate.h"
#include "Bookmarks/UI/BookmarkTreeViewContextMenu.h"
#include "Bookmarks/UI/OrganizeBookmarksContextMenuDelegate.h"
#include "ResourceHelper.h"
#include "TreeViewDelegate.h"
#include "../Helper/SignalWrapper.h"
#include <wil/resource.h>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>

class AcceleratorManager;
class BookmarkItem;
class BookmarkTree;
class BookmarkTreeViewAdapter;
class BrowserList;
class PlatformContext;
class ResourceLoader;
class TreeView;

// Manages a TreeView instance that contains a hierarchical set of bookmark folders.
class BookmarkTreePresenter :
	public OrganizeBookmarksContextMenuDelegate,
	private TreeViewDelegate,
	private BookmarkDropTargetDelegate,
	private BookmarkTreeViewContextMenuDelegate
{
public:
	enum class MiddleClickOpenPolicy
	{
		// Indicates that nothing will happen if a folder in the tree is middle-clicked.
		Disabled,

		// Indicates that the items within a folder will be opened if that folder is middle-clicked.
		Enabled
	};

	BookmarkTreePresenter(std::unique_ptr<TreeView> view, BookmarkTree *bookmarkTree,
		const BrowserList *browserListOpt, PlatformContext *platformContext,
		const AcceleratorManager *acceleratorManager, const ResourceLoader *resourceLoader,
		const std::unordered_set<std::wstring> &initiallyExpandedBookmarkIds,
		const std::optional<std::wstring> &initiallySelectedBookmarkId = std::nullopt,
		MiddleClickOpenPolicy middleClickOpenPolicy = MiddleClickOpenPolicy::Enabled);
	~BookmarkTreePresenter();

	TreeView *GetView();
	const TreeView *GetView() const;

	// OrganizeBookmarksContextMenuDelegate
	bool CanSelectAllItems() const override;
	void SelectAllItems() override;
	RawBookmarkItems GetSelectedItems() const override;
	RawBookmarkItems GetSelectedChildItems(const BookmarkItem *targetFolder) const override;

	// BookmarkItemCreationDelegate
	void CreateBookmark(BookmarkItem *parentFolder, size_t index) override;
	void CreateFolder(BookmarkItem *parentFolder, size_t index) override;

	void CreateFolder();
	void SelectFolder(const BookmarkItem *bookmarkItem);
	BookmarkItem *GetSelectedFolder() const;
	RawBookmarkItems GetExpandedBookmarks() const;

	TreeViewDelegate *GetDelegateForTesting();
	BookmarkTreeViewAdapter *GetAdaptorForTesting();
	const BookmarkTreeViewAdapter *GetAdaptorForTesting() const;

	// Signals
	SignalWrapper<BookmarkTreePresenter, void(BookmarkItem *bookmarkFolder)> selectionChangedSignal;

private:
	static inline const double FOLDER_CENTRAL_RECT_INDENT_PERCENTAGE = 0.2;

	void SetUpTreeView(const std::unordered_set<std::wstring> &initiallyExpandedBookmarkIds,
		const std::optional<std::wstring> &initiallySelectedBookmarkId);

	// TreeViewDelegate
	void OnNodeMiddleClicked(TreeViewNode *targetNode, const MouseEvent &event) override;
	bool OnNodeRenamed(TreeViewNode *targetNode, const std::wstring &name) override;
	void OnNodeRemoved(TreeViewNode *targetNode, RemoveMode removeMode) override;
	void OnNodeCopied(TreeViewNode *targetNode) override;
	void OnNodeCut(TreeViewNode *targetNode) override;
	void OnPaste(TreeViewNode *targetNode) override;
	void OnSelectionChanged(TreeViewNode *selectedNode,
		SelectionChangeSource changeSource) override;
	void OnShowContextMenu(TreeViewNode *targetNode, const POINT &ptScreen) override;
	void OnBeginDrag(TreeViewNode *targetNode) override;
	void OnBeginRightButtonDrag(TreeViewNode *targetNode) override;

	// BookmarkTreeViewContextMenuDelegate
	void StartRenamingFolder(BookmarkItem *folder) override;

	// BookmarkDropTargetDelegate
	DropLocation GetDropLocation(const POINT &pt) override;
	void UpdateUiForDropLocation(const DropLocation &dropLocation) override;
	void ResetDropUiState() override;
	void RemoveDropHighlight();

	const std::unique_ptr<TreeView> m_view;
	BookmarkTree *const m_bookmarkTree;
	const BrowserList *const m_browserListOpt;
	PlatformContext *const m_platformContext;
	const AcceleratorManager *const m_acceleratorManager;
	const ResourceLoader *const m_resourceLoader;
	const MiddleClickOpenPolicy m_middleClickOpenPolicy;
	wil::unique_himagelist m_imageList;
	IconImageListMapping m_imageListMappings;
	std::unique_ptr<BookmarkTreeViewAdapter> m_adapter;

	// This will only be set when an item is being dragged over a folder in the view.
	std::optional<std::wstring> m_highlightedItemGuid;
};
