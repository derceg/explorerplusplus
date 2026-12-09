// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserView.h"
#include "BrowserWindow.h"
#include "Tab.h"
#include "WindowStorage.h"
#include "../Helper/DropTargetDelegate.h"
#include "../Helper/WindowSubclass.h"
#include <boost/signals2.hpp>
#include <memory>
#include <optional>

class AddressBarView;
class AppController;
class AppServices;
class BookmarksToolbarView;
class BrowserPaneView;
struct Config;
class DisplayWindowView;
class DrivesToolbarView;
class FoldersPaneView;
class MainRebarView;
class MainToolbarView;
class MenuView;
class NavigationRequest;
class ResourceLoader;
class ShellBrowser;
class StatusBarView;
class ThemeWindowTracker;
class WindowThemeManager;

namespace Applications
{

class ApplicationToolbarView;

}

class BrowserViewImpl : public BrowserView, private DropTargetDelegate
{
public:
	static constexpr wchar_t WINDOW_CLASS_NAME[] = L"Explorer++";

	BrowserViewImpl(BrowserWindow *browser, const RECT &bounds, AppServices *appServices);
	~BrowserViewImpl();

	MenuView *GetMainMenuView() const;

	MainRebarView *GetMainRebarView() const;
	BookmarksToolbarView *GetBookmarksToolbarView() const;
	DrivesToolbarView *GetDrivesToolbarView() const;
	Applications::ApplicationToolbarView *GetApplicationToolbarView() const;

	FoldersPaneView *GetFoldersPaneView() const;
	BrowserPaneView *GetBrowserPaneView() const;
	DisplayWindowView *GetDisplayWindowView() const;
	StatusBarView *GetStatusBarView() const;

	void Show(WindowShowState showState);
	void RedrawMenuBar();

	// BrowserView
	bool IsActive() const override;
	void Activate() override;
	MainToolbarView *GetMainToolbarView() const override;
	AddressBarView *GetAddressBarView() const override;
	void FocusNextWindow(FocusChangeDirection direction) override;

private:
	static constexpr UINT WM_APP_CLOSE = WM_APP + 1;

	static HWND CreateBrowserWindow(const RECT &bounds);
	static ATOM RegisterBrowserWindowClass(HINSTANCE instance);

	void CreateMainRebarAndChildren();

	LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	bool OnActivate(int activationState, bool minimized);
	std::optional<UINT> MaybeGetCommandForAppCommand(UINT appCommand);
	void OnDpiChanged(const RECT *updatedWindowRect);

	void OnBrowserLifecycleStateChanged(BrowserWindow::LifecycleState updatedState);

	void UpdateWindowText();

	void OnTabSelected(const Tab &tab, const Tab *optPreviousTab);

	// DropTargetDelegate
	DWORD DragEnter(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect) override;
	DWORD DragOver(DWORD keyState, POINT pt, DWORD effect) override;
	void DragLeave() override;
	DWORD Drop(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect) override;

	const WindowSubclass m_subclass;
	BrowserWindow *const m_browser;
	AppController *const m_appController;
	const Config *const m_config;
	WindowThemeManager *const m_windowThemeManager;
	const ResourceLoader *const m_resourceLoader;
	HWND m_lastFocusedWindow = nullptr;
	std::vector<boost::signals2::scoped_connection> m_connections;

	std::unique_ptr<ThemeWindowTracker> m_themeWindowTracker;

	std::unique_ptr<MenuView> m_mainMenuView;

	// Main rebar
	std::unique_ptr<MainRebarView> m_mainRebarView;
	std::unique_ptr<MainToolbarView> m_mainToolbarView;
	std::unique_ptr<AddressBarView> m_addressBarView;
	std::unique_ptr<BookmarksToolbarView> m_bookmarksToolbarView;
	std::unique_ptr<DrivesToolbarView> m_drivesToolbarView;
	std::unique_ptr<Applications::ApplicationToolbarView> m_applicationToolbarView;

	std::unique_ptr<FoldersPaneView> m_foldersPaneView;
	std::unique_ptr<BrowserPaneView> m_browserPaneView;
	std::unique_ptr<DisplayWindowView> m_displayWindowView;
	std::unique_ptr<StatusBarView> m_statusBarView;
};
