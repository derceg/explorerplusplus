// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellBrowser/ShellBrowserFactory.h"

struct Config;
class NavigationEvents;
class ShellEnumerator;
class ShellLinkResolver;

class ShellBrowserFactoryFake : public ShellBrowserFactory
{
public:
	ShellBrowserFactoryFake(const ShellEnumerator *shellEnumerator,
		const ShellLinkResolver *shellLinkResolver, NavigationEvents *navigationEvents,
		const Config *config);

	// ShellBrowserFactory
	std::unique_ptr<ShellBrowser> Create(BrowserWindow *browser, const PidlAbsolute &initialPidl,
		const FolderSettings &folderSettings, const FolderColumns *initialColumns) override;
	std::unique_ptr<ShellBrowser> CreateFromPreserved(BrowserWindow *browser,
		const PreservedShellBrowser &preservedShellBrowser) override;

private:
	const ShellEnumerator *const m_shellEnumerator;
	const ShellLinkResolver *const m_shellLinkResolver;
	NavigationEvents *const m_navigationEvents;
	const Config *const m_config;
};
