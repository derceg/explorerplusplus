// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Browser.h"
#include "BrowserViewFake.h"
#include "RebarBandStorageData.h"
#include "TabStorage.h"
#include "WindowStorage.h"
#include <gmock/gmock.h>

class BrowserMock : public Browser
{
public:
	BrowserMock();
	~BrowserMock();

	// Browser
	BrowserViewFake *GetView() override;
	const BrowserViewFake *GetView() const override;
	MOCK_METHOD(BrowserCommandController *, GetCommandController, (), (override));
	MOCK_METHOD(void, OnActivated, (), (override));
	MOCK_METHOD(BrowserPane *, GetActivePane, (), (override));
	MOCK_METHOD(const BrowserPane *, GetActivePane, (), (const, override));
	MOCK_METHOD(TabBar *, GetActiveTabBar, (), (override));
	MOCK_METHOD(const TabBar *, GetActiveTabBar, (), (const, override));
	MOCK_METHOD(Tab *, CreateTabFromPreservedTab, (const PreservedTab *tab), (override));
	MOCK_METHOD(void, OpenDefaultItem, (OpenFolderDisposition openFolderDisposition), (override));
	MOCK_METHOD(void, OpenItem,
		(const std::wstring &itemPath, OpenFolderDisposition openFolderDisposition), (override));
	MOCK_METHOD(void, OpenItem,
		(PCIDLIST_ABSOLUTE pidlItem, OpenFolderDisposition openFolderDisposition), (override));
	MOCK_METHOD(void, OpenFileItem, (const std::wstring &itemPath, const std::wstring &parameters),
		(override));
	MOCK_METHOD(void, OpenFileItem, (PCIDLIST_ABSOLUTE pidlItem, const std::wstring &parameters),
		(override));
	MOCK_METHOD(ShellBrowser *, GetActiveShellBrowser, (), (override));
	MOCK_METHOD(const ShellBrowser *, GetActiveShellBrowser, (), (const, override));
	MOCK_METHOD(WindowStorageData, GetStorageData, (), (const, override));
	MOCK_METHOD(void, TryClose, (), (override));
	MOCK_METHOD(void, Close, (), (override));

	// MenuHelpTextHost
	MOCK_METHOD(void, NotifyTopLevelMenuShown, (), (override));
	MOCK_METHOD(void, NotifyTopLevelMenuClosed, (), (override));
	MOCK_METHOD(void, SetMenuHelpText, (const std::wstring &text), (override));

private:
	BrowserViewFake m_view;
};
