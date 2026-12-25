// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Browser.h"
#include "BrowserPane.h"
#include "../Helper/Pidl.h"
#include <functional>
#include <memory>

class AppServices;
class BrowserList;
class BrowserView;
struct Config;
class ShellBrowserFactory;
struct WindowStorageData;

class BrowserFake : public Browser
{
public:
	using ClosedCallback = std::function<void(BrowserFake *browser)>;

	enum class ViewType
	{
		Fake,
		Real
	};

	BrowserFake(const WindowStorageData &storageData, ViewType viewType,
		ShellBrowserFactory *shellBrowserFactory, AppServices *appServices,
		ClosedCallback closedCallback);
	~BrowserFake();

	// Browser
	BrowserView *GetView() override;
	const BrowserView *GetView() const override;
	BrowserCommandController *GetCommandController() override;
	void OnActivated() override;
	BrowserPane *GetActivePane() override;
	const BrowserPane *GetActivePane() const override;
	TabBar *GetActiveTabBar() override;
	const TabBar *GetActiveTabBar() const override;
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

	using Browser::SetLifecycleState;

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
	std::unique_ptr<BrowserView> CreateView(const WindowStorageData &storageData, ViewType viewType,
		AppServices *appServices);

	ClosedCallback m_closedCallback;
	std::unique_ptr<BrowserView> m_view;
	const Config *const m_config;
	BrowserList *const m_browserList;

	BrowserPane m_browserPane;
};
