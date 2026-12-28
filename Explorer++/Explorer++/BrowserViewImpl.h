// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Browser.h"
#include "BrowserView.h"
#include "DisplayWindowView.h"
#include "LayoutDefaults.h"
#include "Literals.h"
#include "Tab.h"
#include "WindowStorage.h"
#include "../Helper/DropTargetDelegate.h"
#include "../Helper/Rect.h"
#include "../Helper/WeakPtr.h"
#include "../Helper/WeakPtrFactory.h"
#include "../Helper/WindowSubclass.h"
#include <boost/signals2.hpp>
#include <concurrencpp/concurrencpp.h>
#include <memory>
#include <optional>

class AddressBarView;
class AppController;
class AppServices;
struct Config;
class MainToolbarView;
class NavigationEvents;
class NavigationRequest;
class ResourceLoader;
class Runtime;
class ShellBrowser;
class ShellBrowserEvents;
class ShellTreeViewV2;
class TabEvents;
class ThemeManager;
class ThemeWindowTracker;
class WindowThemeManager;

namespace Plugins
{

class PluginCommandManager;

}

class BrowserViewImpl : public BrowserView, private DropTargetDelegate
{
public:
	static constexpr wchar_t WINDOW_CLASS_NAME[] = L"Explorer++";

	struct PanelSizes
	{
		int treeViewWidth = LayoutDefaults::DEFAULT_TREEVIEW_WIDTH;
		int displayWindowWidth = LayoutDefaults::DEFAULT_DISPLAY_WINDOW_WIDTH;
		int displayWindowHeight = LayoutDefaults::DEFAULT_DISPLAY_WINDOW_HEIGHT;
	};

	BrowserViewImpl(Browser *browser, const RECT &bounds, const PanelSizes &layoutSizes,
		AppServices *appServices);
	~BrowserViewImpl();

	// BrowserView
	bool IsActive() const override;
	void Activate() override;
	MenuView *GetMainMenuView() const override;
	MainRebarView *GetMainRebarView() const override;
	MainToolbarView *GetMainToolbarView() const override;
	AddressBarView *GetAddressBarView() const override;
	BookmarksToolbarView *GetBookmarksToolbarView() const override;
	DrivesToolbarView *GetDrivesToolbarView() const override;
	Applications::ApplicationToolbarView *GetApplicationToolbarView() const override;
	FoldersPaneView *GetFoldersPaneView() const override;
	ShellTreeViewV2 *GetShellTreeView() const override;
	DisplayWindowView *GetDisplayWindowView() const override;
	StatusBarView *GetStatusBarView() const override;
	void FocusNextWindow(FocusChangeDirection direction) override;
	void OnTargetFocused(FocusTarget target) override;

	void Show(WindowShowState showState);
	void RedrawMenuBar();

	const PanelSizes &GetPanelSizes() const;

	// ViewBase
	void InvalidateLayout() override;

private:
	friend class BrowserViewImplTestApi;

	static constexpr UINT WM_APP_CLOSE = WM_APP + 1;

	static constexpr int TREEVIEW_MINIMUM_WIDTH = 70_px;
	static constexpr double TREEVIEW_MAXIMUM_WIDTH_PERCENTAGE = 0.8;

	static constexpr int DISPLAY_WINDOW_MINIMUM_WIDTH = 70_px;
	static constexpr int DISPLAY_WINDOW_MINIMUM_HEIGHT = 70_px;

	struct PanelLayout
	{
		Rect mainRebar;
		std::optional<Rect> foldersPane;
		std::optional<Rect> tabBarBacking;
		Rect tabContent;
		std::optional<Rect> displayWindow;
		std::optional<Rect> statusBar;
	};

	static HWND CreateBrowserWindow(const RECT &bounds);
	static ATOM RegisterBrowserWindowClass(HINSTANCE instance);

	void SetUpWindowTitleListeners(TabEvents *tabEvents, ShellBrowserEvents *shellBrowserEvents,
		NavigationEvents *navigationEvents);
	void SetUpTabBarVisibilityListeners(TabEvents *tabEvents);
	void SetUpLayoutListeners(TabEvents *tabEvents);

	void CreateViews(AppServices *appServices);
	void CreateMainRebarAndChildren();
	void OnFoldersPaneResizeRequested(int updatedWidth);
	void OnDisplayWindowResizeRequested(DisplayWindowView::ResizeDimension dimension,
		int updatedSize);

	void MaybeUpdateTabBarVisibility();
	void ShowTabBar();
	void HideTabBar();

	LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	bool OnActivate(int activationState, bool minimized);
	void OnSize(UINT state);
	static concurrencpp::null_result ScheduleUpdateLayout(WeakPtr<BrowserViewImpl> weakSelf);
	void UpdateLayout();
	PanelLayout DeterminePanelLayout();
	void HandleAccelerator(UINT id);
	std::optional<int> MaybeGetCommandForAppCommand(UINT appCommand);
	void OnDpiChanged(const RECT *updatedWindowRect);

	void OnBrowserLifecycleStateChanged(Browser::LifecycleState updatedState);
	void UpdateWindowText();
	void OnTabDeselected(Tab &tab);
	void OnTabSelected(const Tab &tab, const Tab *optPreviousTab);
	void SaveStateToTab(Tab &tab);
	void RestoreStateFromTab(const Tab &tab);
	void SetFocusTo(FocusTarget target);

	// DropTargetDelegate
	DWORD DragEnter(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect) override;
	DWORD DragOver(DWORD keyState, POINT pt, DWORD effect) override;
	void DragLeave() override;
	DWORD Drop(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect) override;

	PanelSizes m_panelSizes;
	const WindowSubclass m_subclass;
	Browser *const m_browser;
	AppController *const m_appController;
	const Runtime *const m_runtime;
	const Config *const m_config;
	WindowThemeManager *const m_windowThemeManager;
	Plugins::PluginCommandManager *const m_pluginCommandManager;
	const ResourceLoader *const m_resourceLoader;
	FocusTarget m_lastFocusedTarget = FocusTarget::ListView;
	bool m_showTabBar = true;
	bool m_layoutRequired = false;
	std::unique_ptr<ThemeWindowTracker> m_themeWindowTracker;
	std::vector<boost::signals2::scoped_connection> m_connections;

#if DCHECK_IS_ON()
	bool m_performingLayout = false;
#endif

	std::unique_ptr<MenuView> m_mainMenuView;

	// Main rebar
	std::unique_ptr<MainRebarView> m_mainRebarView;
	std::unique_ptr<MainToolbarView> m_mainToolbarView;
	std::unique_ptr<AddressBarView> m_addressBarView;
	std::unique_ptr<BookmarksToolbarView> m_bookmarksToolbarView;
	std::unique_ptr<DrivesToolbarView> m_drivesToolbarView;
	std::unique_ptr<Applications::ApplicationToolbarView> m_applicationToolbarView;

	std::unique_ptr<FoldersPaneView> m_foldersPaneView;
	std::unique_ptr<ShellTreeViewV2> m_shellTreeView;

	std::unique_ptr<DisplayWindowView> m_displayWindowView;
	std::unique_ptr<StatusBarView> m_statusBarView;

	WeakPtrFactory<BrowserViewImpl> m_weakPtrFactory{ this };
};
