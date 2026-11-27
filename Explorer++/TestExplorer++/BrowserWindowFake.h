// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserWindow.h"
#include "BrowserWindowFakeView.h"
#include "ShellBrowserFactoryFake.h"
#include "TabBar.h"
#include "TabBarView.h"
#include "../Helper/Pidl.h"
#include <functional>

class AppServices;
class BrowserList;
struct Config;
struct WindowStorageData;

class BrowserWindowFake : public BrowserWindow
{
public:
	using ClosedCallback = std::function<void(BrowserWindowFake *browser)>;

	BrowserWindowFake(const WindowStorageData &storageData, AppServices *appServices,
		ClosedCallback closedCallback);

	// BrowserWindow
	BrowserView *GetView() override;
	const BrowserView *GetView() const override;
	BrowserCommandController *GetCommandController() override;
	void OnActivated() override;
	BrowserPane *GetActivePane() const override;
	TabBar *GetActiveTabBar() override;
	const TabBar *GetActiveTabBar() const override;
	void FocusActiveTab() override;
	Tab *CreateTabFromPreservedTab(const PreservedTab *tab) override;
	void OpenDefaultItem(OpenFolderDisposition openFolderDisposition) override;
	void OpenItem(const std::wstring &itemPath,
		OpenFolderDisposition openFolderDisposition) override;
	void OpenItem(PCIDLIST_ABSOLUTE pidlItem, OpenFolderDisposition openFolderDisposition) override;
	void OpenFileItem(const std::wstring &itemPath, const std::wstring &parameters) override;
	void OpenFileItem(PCIDLIST_ABSOLUTE pidlItem, const std::wstring &parameters) override;
	ShellBrowser *GetActiveShellBrowser() override;
	const ShellBrowser *GetActiveShellBrowser() const override;
	WindowStorageData GetStorageData() const override;
	void TryClose() override;
	void Close() override;

	using BrowserWindow::SetLifecycleState;

	// MenuHelpTextHost
	void NotifyTopLevelMenuShown() override;
	void NotifyTopLevelMenuClosed() override;
	void SetMenuHelpText(const std::wstring &text) override;

	void SetWorkspaceBounds(const RECT &bounds);
	[[nodiscard]] int AddTabAndReturnId(const std::wstring &path,
		const TabSettings &tabSettings = {}, PidlAbsolute *outputPidl = nullptr);
	Tab *AddTab(const std::wstring &path, const TabSettings &tabSettings = {},
		PidlAbsolute *outputPidl = nullptr);
	Tab *AddTab(const PidlAbsolute &pidl, const TabSettings &tabSettings = {});

private:
	ClosedCallback m_closedCallback;
	BrowserWindowFakeView m_view;
	const Config *const m_config;
	BrowserList *const m_browserList;

	ShellBrowserFactoryFake m_shellBrowserFactory;

	TabBarView m_tabBarView;
	TabBar m_tabBar;
};
