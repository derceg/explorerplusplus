// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellBrowserFactoryFake.h"
#include "ShellBrowserFake.h"

ShellBrowserFactoryFake::ShellBrowserFactoryFake(const ShellEnumerator *shellEnumerator,
	const ShellLinkResolver *shellLinkResolver, NavigationEvents *navigationEvents,
	const Config *config) :
	m_shellEnumerator(shellEnumerator),
	m_shellLinkResolver(shellLinkResolver),
	m_navigationEvents(navigationEvents),
	m_config(config)
{
}

std::unique_ptr<ShellBrowser> ShellBrowserFactoryFake::Create(BrowserWindow *browser,
	const PidlAbsolute &initialPidl, const FolderSettings &folderSettings,
	const FolderColumns *initialColumns)
{
	UNREFERENCED_PARAMETER(initialPidl);

	return std::make_unique<ShellBrowserFake>(browser, m_shellEnumerator, m_shellLinkResolver,
		m_navigationEvents, m_config, folderSettings, initialColumns);
}

std::unique_ptr<ShellBrowser> ShellBrowserFactoryFake::CreateFromPreserved(BrowserWindow *browser,
	const PreservedShellBrowser &preservedShellBrowser)
{
	return std::make_unique<ShellBrowserFake>(browser, preservedShellBrowser, m_shellEnumerator,
		m_shellLinkResolver, m_navigationEvents, m_config);
}
