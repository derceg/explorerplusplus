// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellBrowser/ShellBrowserFactory.h"

class NavigationEvents;

class ShellBrowserFactoryFake : public ShellBrowserFactory
{
public:
	ShellBrowserFactoryFake(NavigationEvents *navigationEvents);

	// ShellBrowserFactory
	std::unique_ptr<ShellBrowser> Create(BrowserWindow *browser, const PidlAbsolute &initialPidl,
		const FolderSettings &folderSettings, const FolderColumns *initialColumns) override;
	std::unique_ptr<ShellBrowser> CreateFromPreserved(BrowserWindow *browser,
		const PreservedShellBrowser &preservedShellBrowser) override;

private:
	NavigationEvents *const m_navigationEvents;
};
