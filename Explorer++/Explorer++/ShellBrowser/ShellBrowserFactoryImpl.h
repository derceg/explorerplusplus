// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellBrowserFactory.h"

class AppServices;

class ShellBrowserFactoryImpl : public ShellBrowserFactory
{
public:
	ShellBrowserFactoryImpl(AppServices *appServices, HINSTANCE resourceInstance);

	// ShellBrowserFactory
	std::unique_ptr<ShellBrowser> Create(BrowserWindow *browser, const PidlAbsolute &initialPidl,
		const FolderSettings &folderSettings, const FolderColumns *initialColumns) override;
	std::unique_ptr<ShellBrowser> CreateFromPreserved(BrowserWindow *browser,
		const PreservedShellBrowser &preservedShellBrowser) override;

private:
	AppServices *const m_appServices;
	const HINSTANCE m_resourceInstance;
};
