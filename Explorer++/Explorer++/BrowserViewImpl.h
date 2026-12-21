// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserView.h"
#include "BrowserWindow.h"
#include "DisplayWindowView.h"
#include "LayoutDefaults.h"
#include "Literals.h"
#include "Tab.h"
#include "WindowStorage.h"
#include "../Helper/DropTargetDelegate.h"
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
class BookmarksToolbarView;
struct Config;
class DrivesToolbarView;
class FoldersPaneView;
class MainRebarView;
class MainToolbarView;
class MenuView;
class NavigationEvents;
class NavigationRequest;
class ResourceLoader;
class Runtime;
class ShellBrowser;
class ShellBrowserEvents;
class StatusBarView;
class TabEvents;
class ThemeManager;
class ThemeWindowTracker;
class WindowThemeManager;

namespace Applications
{

class ApplicationToolbarView;

}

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

	BrowserViewImpl(BrowserWindow *browser, const RECT &bounds, const PanelSizes &layoutSizes,
		AppServices *appServices);
	~BrowserViewImpl();

	MenuView *GetMainMenuView() const;

	MainRebarView *GetMainRebarView() const;
	BookmarksToolbarView *GetBookmarksToolbarView() const;
	DrivesToolbarView *GetDrivesToolbarView() const;
	Applications::ApplicationToolbarView *GetApplicationToolbarView() const;

	FoldersPaneView *GetFoldersPaneView() const;
	DisplayWindowView *GetDisplayWindowView() const;
	StatusBarView *GetStatusBarView() const;

	void Show(WindowShowState showState);
	void RedrawMenuBar();

	const PanelSizes &GetPanelSizes() const;

	// BrowserView
	bool IsActive() const override;
	void Activate() override;
	MainToolbarView *GetMainToolbarView() const override;
	AddressBarView *GetAddressBarView() const override;
	void FocusNextWindow(FocusChangeDirection direction) override;

	// ViewBase
	void InvalidateLayout() override;

private:
	static constexpr UINT WM_APP_CLOSE = WM_APP + 1;

	static constexpr int TREEVIEW_MINIMUM_WIDTH = 70_px;
	static constexpr double TREEVIEW_MAXIMUM_WIDTH_PERCENTAGE = 0.8;

	static constexpr int DISPLAY_WINDOW_MINIMUM_WIDTH = 70_px;
	static constexpr int DISPLAY_WINDOW_MINIMUM_HEIGHT = 70_px;

	struct PanelLayout
	{
		RECT mainRebar;
		std::optional<RECT> foldersPane;
		std::optional<RECT> tabBarBacking;
		RECT tabContent;
		std::optional<RECT> displayWindow;
		std::optional<RECT> statusBar;
	};

	static HWND CreateBrowserWindow(const RECT &bounds);
	static ATOM RegisterBrowserWindowClass(HINSTANCE instance);

	void SetUpWindowTitleListeners(TabEvents *tabEvents, ShellBrowserEvents *shellBrowserEvents,
		NavigationEvents *navigationEvents);
	void SetUpTabBarVisibilityListeners(TabEvents *tabEvents);
	void SetUpLayoutListeners(TabEvents *tabEvents);

	void CreateViews(const ThemeManager *themeManager);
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

	void OnBrowserLifecycleStateChanged(BrowserWindow::LifecycleState updatedState);
	void UpdateWindowText();
	void OnTabSelected(const Tab &tab, const Tab *optPreviousTab);

	// DropTargetDelegate
	DWORD DragEnter(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect) override;
	DWORD DragOver(DWORD keyState, POINT pt, DWORD effect) override;
	void DragLeave() override;
	DWORD Drop(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect) override;

	PanelSizes m_panelSizes;
	const WindowSubclass m_subclass;
	BrowserWindow *const m_browser;
	AppController *const m_appController;
	const Runtime *const m_runtime;
	const Config *const m_config;
	WindowThemeManager *const m_windowThemeManager;
	Plugins::PluginCommandManager *const m_pluginCommandManager;
	const ResourceLoader *const m_resourceLoader;
	HWND m_lastFocusedWindow = nullptr;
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
	std::unique_ptr<DisplayWindowView> m_displayWindowView;
	std::unique_ptr<StatusBarView> m_statusBarView;

	WeakPtrFactory<BrowserViewImpl> m_weakPtrFactory{ this };
};
