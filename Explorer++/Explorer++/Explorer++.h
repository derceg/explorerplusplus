// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ApplicationExecutorImpl.h"
#include "BrowserCommandController.h"
#include "BrowserPane.h"
#include "BrowserViewImpl.h"
#include "BrowserWindow.h"
#include "Tab.h"
#include "TaskbarTabManager.h"
#include "WindowStorage.h"
#include "../Helper/WeakPtr.h"
#include "../Helper/WeakPtrFactory.h"
#include <boost/signals2.hpp>
#include <concurrencpp/concurrencpp.h>
#include <functional>

class AcceleratorManager;
class AddressBar;
class AppServices;
class BookmarksToolbar;
class BrowserList;
struct Config;
class DisplayWindow;
class DrivesToolbar;
class FoldersPane;
class MainMenu;
class MainRebar;
class MainToolbar;
class NavigationEvents;
class ResourceLoader;
class Runtime;
class ShellBrowserEvents;
class ShellBrowserFactory;
class ShellBrowserImpl;
class ShellTreeView;
class StatusBar;
class TabBar;
class TabEvents;
class WindowSubclass;

namespace Applications
{

class ApplicationToolbar;

}

class Explorerplusplus : public BrowserWindow
{
public:
	using ClosedCallback = std::function<void(Explorerplusplus *browser)>;

	Explorerplusplus(const WindowStorageData &storageData, ShellBrowserFactory *shellBrowserFactory,
		AppServices *appServices, ClosedCallback closedCallback);
	~Explorerplusplus();

	// BrowserWindow
	BrowserView *GetView() override;
	const BrowserView *GetView() const override;
	BrowserCommandController *GetCommandController() override;
	void OnActivated() override;
	BrowserPane *GetActivePane() const override;
	TabBar *GetActiveTabBar() override;
	const TabBar *GetActiveTabBar() const override;
	Tab *CreateTabFromPreservedTab(const PreservedTab *tab) override;
	using BrowserWindow::OpenDefaultItem;
	using BrowserWindow::OpenItem;
	void OpenDefaultItem(OpenFolderDisposition openFolderDisposition) override;
	void OpenItem(const std::wstring &itemPath,
		OpenFolderDisposition openFolderDisposition) override;
	void OpenItem(PCIDLIST_ABSOLUTE pidlItem, OpenFolderDisposition openFolderDisposition) override;
	void OpenFileItem(const std::wstring &itemPath, const std::wstring &parameters) override;
	void OpenFileItem(PCIDLIST_ABSOLUTE pidlItem, const std::wstring &parameters) override;

	// Note that there is also GetActiveShellBrowserImpl() declared below. There are some places
	// where this method can be used, as the calling code only uses methods from the ShellBrowser
	// interface. However, there are other places where implementation-only methods are used, in
	// which case GetActiveShellBrowserImpl() is required. That's the reason these two methods
	// exist.
	ShellBrowser *GetActiveShellBrowser() override;

	const ShellBrowser *GetActiveShellBrowser() const override;
	WindowStorageData GetStorageData() const override;
	void TryClose() override;
	void Close() override;

	// MenuHelpTextHost
	void NotifyTopLevelMenuShown() override;
	void NotifyTopLevelMenuClosed() override;
	void SetMenuHelpText(const std::wstring &text) override;

private:
	// Main rebar band IDs. These are used to load and save data, so the values shouldn't be
	// changed.
	static constexpr UINT REBAR_BAND_ID_MAIN_TOOLBAR = 0;
	static constexpr UINT REBAR_BAND_ID_ADDRESS_BAR = 1;
	static constexpr UINT REBAR_BAND_ID_BOOKMARKS_TOOLBAR = 2;
	static constexpr UINT REBAR_BAND_ID_DRIVES_TOOLBAR = 3;
	static constexpr UINT REBAR_BAND_ID_APPLICATIONS_TOOLBAR = 4;

	LRESULT WindowProcedure(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	LRESULT CommandHandler(HWND hwnd, HWND control, UINT id, UINT notificationCode);
	LRESULT HandleMenuOrToolbarButtonOrAccelerator(UINT id, UINT notificationCode);
	LRESULT HandleControlNotification(HWND hwnd, UINT notificationCode);

	void Initialize(const WindowStorageData &storageData, ShellBrowserFactory *shellBrowserFactory);
	void InitializeTabObservers();
	void InitializeMainMenu();
	void CreateMainRebarAndChildren(const WindowStorageData &storageData);
	void CreateFolderControls();
	void OnTabPreRemoval(const Tab &tab, int index);
	void OnTabRemoved(const Tab &tab);
	void CreateInitialTabs(const WindowStorageData &storageData);
	void CreateTabsFromStorageData(const WindowStorageData &storageData);

	/* Main menu handlers. */
	void OnNewTab();
	void OnCloneWindow();
	void OnSelectColumns();

	void OpenShortcutItem(PCIDLIST_ABSOLUTE pidlItem, OpenFolderDisposition openFolderDisposition);
	void OpenFolderItem(PCIDLIST_ABSOLUTE pidlItem,
		OpenFolderDisposition openFolderDisposition = OpenFolderDisposition::CurrentTab);
	void OpenDirectoryInNewWindow(PCIDLIST_ABSOLUTE pidlDirectory);

	ShellBrowserImpl *GetActiveShellBrowserImpl() const;

	bool ConfirmClose();
	void BeginShutdown();
	static concurrencpp::null_result ScheduleFinishShutdown(WeakPtr<Explorerplusplus> self,
		Runtime *runtime);
	void FinishShutdown();

	AppServices *const m_appServices;
	ClosedCallback m_closedCallback;
	Config *const m_config;
	AcceleratorManager *const m_acceleratorManager;
	BrowserList *const m_browserList;
	TabEvents *const m_tabEvents;
	ShellBrowserEvents *const m_shellBrowserEvents;
	NavigationEvents *const m_navigationEvents;
	const ResourceLoader *const m_resourceLoader;
	BrowserViewImpl m_view;
	BrowserCommandController m_commandController;
	Applications::ApplicationExecutorImpl m_applicationExecutor;
	int m_numTopLevelMenusActive = 0;
	std::unique_ptr<WindowSubclass> m_mainWindowSubclass;
	std::vector<boost::signals2::scoped_connection> m_connections;

	std::unique_ptr<MainMenu> m_mainMenu;

	// Main rebar and children
	std::unique_ptr<MainRebar> m_mainRebar;
	std::unique_ptr<MainToolbar> m_mainToolbar;
	std::unique_ptr<AddressBar> m_addressBar;
	std::unique_ptr<BookmarksToolbar> m_bookmarksToolbar;
	std::unique_ptr<DrivesToolbar> m_drivesToolbar;
	std::unique_ptr<Applications::ApplicationToolbar> m_applicationToolbar;

	// Treeview
	std::unique_ptr<FoldersPane> m_foldersPane;
	ShellTreeView *m_shellTreeView = nullptr;

	std::unique_ptr<BrowserPane> m_browserPane;
	std::unique_ptr<DisplayWindow> m_displayWindow;
	std::unique_ptr<StatusBar> m_statusBar;

	TaskbarTabManager m_taskbarTabManager;

	WeakPtrFactory<Explorerplusplus> m_weakPtrFactory{ this };
};
