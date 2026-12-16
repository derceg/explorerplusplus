// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserCommandTarget.h"
#include "DirectoryWatcher.h"
#include "MainFontSetter.h"
#include "ScopedBrowserCommandTarget.h"
#include "../Helper/ClipboardHelper.h"
#include "../Helper/FileOperations.h"
#include "../Helper/ScopedDropTargetRegistration.h"
#include "../Helper/ShellDropTargetDelegate.h"
#include "../Helper/SignalWrapper.h"
#include "../Helper/WeakPtrFactory.h"
#include "../Helper/WilExtraTypes.h"
#include "../Helper/WindowSubclass.h"
#include "../ThirdParty/CTPL/cpl_stl.h"
#include <boost/signals2.hpp>
#include <concurrencpp/concurrencpp.h>
#include <wil/com.h>
#include <optional>

class AppServices;
class BrowserWindow;
class CachedIcons;
class ClipboardStore;
struct Config;
class ShellBrowserImpl;
class ShellTreeNode;

class ShellTreeView : public BrowserCommandTarget, private ShellDropTargetDelegate<HTREEITEM>
{
public:
	static ShellTreeView *Create(HWND parent, BrowserWindow *browser, AppServices *appServices);

	HWND GetHWND() const;

	void SetShowHidden(BOOL bShowHidden);

	// BrowserCommandTarget
	bool IsCommandEnabled(int command) const override;
	void ExecuteCommand(int command) override;

private:
	static const UINT WM_APP_ICON_RESULT_READY = WM_APP + 1;
	static const UINT WM_APP_SUBFOLDERS_RESULT_READY = WM_APP + 2;

	static const LONG DROP_SCROLL_MARGIN_X_96DPI = 10;
	static const LONG DROP_SCROLL_MARGIN_Y_96DPI = 10;

	static const SIGDN DISPLAY_NAME_TYPE = SIGDN_NORMALDISPLAY;

	struct BasicItemInfo
	{
		BasicItemInfo() = default;

		BasicItemInfo(const BasicItemInfo &other)
		{
			pidl.reset(ILCloneFull(other.pidl.get()));
		}

		unique_pidl_absolute pidl;
	};

	struct IconResult
	{
		int nodeId;
		HTREEITEM treeItem;
		int iconIndex;
		int overlayIndex;
	};

	struct SubfoldersResult
	{
		HTREEITEM item;
		bool hasSubfolder;
	};

	// Maintains information about an item that was cut or copied within the treeview.
	class CutCopiedItemManager
	{
	public:
		void SetCopiedItem(IDataObject *clipboardDataObject);
		void SetCutItem(HTREEITEM cutItem, IDataObject *clipboardDataObject);

		void ClearCutCopiedItem();

		HTREEITEM GetCutItem() const;
		IDataObject *GetCutCopiedClipboardDataObject() const;

		// Signals
		SignalWrapper<CutCopiedItemManager, void(HTREEITEM previousCutItem, HTREEITEM newCutItem)>
			cutItemChangedSignal;

	private:
		void SetDataInternal(HTREEITEM cutItem, IDataObject *clipboardDataObject);

		HTREEITEM m_cutItem = nullptr;
		wil::com_ptr_nothrow<IDataObject> m_clipboardDataObject;
	};

	ShellTreeView(HWND parent, BrowserWindow *browser, AppServices *appServices);
	~ShellTreeView();

	static HWND CreateTreeView(HWND parent);

	LRESULT TreeViewProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	LRESULT ParentWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	static int CALLBACK CompareItemsStub(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

	void AddRootItems();
	void AddQuickAccessRootItem();
	static HRESULT ParseShellFolderNameAndCheckExistence(const std::wstring &shellFolderPath,
		PIDLIST_ABSOLUTE *pidl);
	void AddShellNamespaceRootItem();
	HTREEITEM AddRootItem(PCIDLIST_ABSOLUTE pidl, HTREEITEM insertAfter = TVI_LAST);
	void OnShowQuickAccessUpdated(bool newValue);
	int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2);
	HRESULT ExpandDirectory(HTREEITEM hParent);
	HTREEITEM AddItem(HTREEITEM parent, PCIDLIST_ABSOLUTE pidl, HTREEITEM insertAfter = TVI_LAST);
	void SortChildren(HTREEITEM parent);
	void OnGetDisplayInfo(NMTVDISPINFO *pnmtvdi);
	void OnSelectionChanged(const NMTREEVIEW *eventInfo);
	void OnSelectionChangedTimer();
	void HandleSelectionChanged(const NMTREEVIEW *eventInfo);
	void OnItemExpanding(const NMTREEVIEW *nmtv);
	LRESULT OnKeyDown(const NMTVKEYDOWN *keyDown);
	void OnMiddleButtonDown(const POINT *pt);
	void OnMiddleButtonUp(const POINT *pt, UINT keysDown);
	bool OnBeginLabelEdit(const NMTVDISPINFO *dispInfo);
	bool OnEndLabelEdit(const NMTVDISPINFO *dispInfo);
	void OnShowContextMenu(const POINT &ptScreen);
	bool MaybeHandleShellMenuItem(const PidlAbsolute &directory,
		const std::vector<PidlChild> &items, const std::wstring &verb);
	void UpdateSelection();
	void UpdateRowHeight();
	void StartRenamingSelectedItem();
	void StartRenamingItem(PCIDLIST_ABSOLUTE pidl);
	void ShowPropertiesForSelectedItem() const;
	void DeleteSelectedItem(bool permanent);

	void CopySelectedItemToClipboard(ClipboardAction action);
	void CopyItemToClipboard(PCIDLIST_ABSOLUTE pidl, ClipboardAction action);
	void CopyItemToClipboard(HTREEITEM treeItem, ClipboardAction action);
	void OnClipboardUpdate();
	void Paste();
	void PasteShortcut();
	void PasteHardLinks();
	void PasteSymLinks();

	void CopySelectedItemPath(PathType pathType) const;
	void SetFileAttributesForSelectedItem();
	void CopySelectedItemToFolder(TransferAction action);

	unique_pidl_absolute GetNodePidl(HTREEITEM hTreeItem) const;

	// Directory monitoring
	void StartDirectoryMonitoringForNode(ShellTreeNode *node);
	void StopDirectoryMonitoringForNode(ShellTreeNode *node);
	void StopDirectoryMonitoringForNodeAndChildren(ShellTreeNode *node);
	void RestartDirectoryMonitoringForNodeAndChildren(ShellTreeNode *node);
	void RestartDirectoryMonitoringForNode(ShellTreeNode *node);
	void ProcessDirectoryChangeNotification(DirectoryWatcher::Event event,
		const PidlAbsolute &simplePidl1, const PidlAbsolute &simplePidl2);
	void OnItemAdded(PCIDLIST_ABSOLUTE simplePidl);
	void OnItemUpdated(PCIDLIST_ABSOLUTE simplePidl, PCIDLIST_ABSOLUTE simpleUpdatedPidl);
	void OnItemRemoved(PCIDLIST_ABSOLUTE simplePidl);
	void RemoveItem(HTREEITEM item);
	void OnDirectoryUpdated(PCIDLIST_ABSOLUTE simplePidl);

	/* Icons. */
	void QueueIconTask(HTREEITEM treeItem);
	static std::optional<IconResult> FindIconAsync(HWND treeView, int iconResultId, int nodeId,
		HTREEITEM treeItem, PCIDLIST_ABSOLUTE pidl);
	void ProcessIconResult(int iconResultId);
	std::optional<int> GetCachedIconIndex(const ShellTreeNode *node);

	void QueueSubfoldersTask(HTREEITEM item);
	static std::optional<SubfoldersResult> CheckSubfoldersAsync(HWND treeView,
		int subfoldersResultId, HTREEITEM item, PCIDLIST_ABSOLUTE pidl);
	void ProcessSubfoldersResult(int subfoldersResultId);

	ShellTreeNode *GetSelectedNode() const;
	unique_pidl_absolute GetSelectedNodePidl() const;
	ShellTreeNode *GetNodeFromTreeViewItem(HTREEITEM item) const;
	ShellTreeNode *GetNodeById(int id) const;
	ShellTreeNode *GetNodeByIdRecursive(ShellTreeNode *node, int id) const;

	// ShellDropTargetDelegate
	HTREEITEM GetDropTargetItem(const POINT &pt) override;
	PidlAbsolute GetPidlForTargetItem(HTREEITEM targetItem) override;
	IUnknown *GetSiteForTargetItem(const PidlAbsolute &targetItemPidl) override;
	bool IsTargetSourceOfDrop(HTREEITEM targetItem) override;
	void UpdateUiForDrop(HTREEITEM targetItem, const POINT &pt) override;
	void ResetDropUiState() override;

	/* Drag and drop. */
	void UpdateUiForTargetItem(HTREEITEM targetItem);
	void ScrollTreeViewForDrop(const POINT &pt);
	void OnDropExpandTimer();
	void OnBeginDrag(const ShellTreeNode *node);

	HTREEITEM LocateItem(PCIDLIST_ABSOLUTE pidlDirectory);
	HTREEITEM LocateExistingItem(PCIDLIST_ABSOLUTE pidlDirectory);
	HTREEITEM LocateItemInternal(PCIDLIST_ABSOLUTE pidlDirectory, BOOL bOnlyLocateExistingItem);

	void OnCutItemChanged(HTREEITEM previousCutItem, HTREEITEM newCutItem);
	bool ShouldGhostItem(HTREEITEM item);
	bool TestItemAttributes(ShellTreeNode *node, SFGAOF attributes) const;
	void UpdateItemState(HTREEITEM item, UINT stateMask, UINT state);

	ShellBrowserImpl *GetSelectedShellBrowser() const;

	HWND m_hTreeView;
	BrowserWindow *const m_browser;
	AppServices *const m_appServices;
	HTREEITEM m_quickAccessRootItem = nullptr;
	BOOL m_bShowHidden;
	ScopedDropTargetRegistration m_dropTargetRegistration;
	std::vector<std::unique_ptr<WindowSubclass>> m_windowSubclasses;
	std::vector<boost::signals2::scoped_connection> m_connections;
	const Config *const m_config;
	ClipboardStore *const m_clipboardStore;
	ScopedBrowserCommandTarget m_commandTarget;

	// Note that the treeview control sets the font on the tooltip control it creates each time the
	// tooltip is shown (which can be seen by logging WM_SETFONT calls made on the tooltip control).
	// That means there's no need to manually set the tooltip font; only the treeview font needs to
	// be set. Once the treeview font is set, the same font will be applied to the tooltip control.
	MainFontSetter m_fontSetter;

	ctpl::thread_pool m_iconThreadPool;
	std::unordered_map<int, std::future<std::optional<IconResult>>> m_iconResults;
	int m_iconResultIDCounter;

	ctpl::thread_pool m_subfoldersThreadPool;
	std::unordered_map<int, std::future<std::optional<SubfoldersResult>>> m_subfoldersResults;
	int m_subfoldersResultIDCounter;

	// Contains information about each node stored in the tree. Only root nodes are stored directly
	// in this vector; child nodes are stored underneath their parent node.
	std::vector<std::unique_ptr<ShellTreeNode>> m_nodes;

	CachedIcons *m_cachedIcons;

	int m_iFolderIcon;

	HTREEITEM m_middleButtonItem;

	std::optional<NMTREEVIEW> m_selectionChangedEventInfo;
	concurrencpp::timer m_selectionChangedTimer;

	/* Drag and drop. */
	HTREEITEM m_dropExpandItem;
	concurrencpp::timer m_dropExpandTimer;

	CutCopiedItemManager m_cutCopiedItemManager;

	WeakPtrFactory<ShellTreeView> m_weakPtrFactory{ this };
};
