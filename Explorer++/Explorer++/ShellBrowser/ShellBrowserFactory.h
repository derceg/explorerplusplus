// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "../Helper/Pidl.h"
#include <memory>

class Browser;
struct FolderColumns;
struct FolderSettings;
struct PreservedShellBrowser;
class ShellBrowser;

class ShellBrowserFactory
{
public:
	virtual ~ShellBrowserFactory() = default;

	virtual std::unique_ptr<ShellBrowser> Create(Browser *browser,
		const PidlAbsolute &initialPidl, const FolderSettings &folderSettings,
		const FolderColumns *initialColumns) = 0;
	virtual std::unique_ptr<ShellBrowser> CreateFromPreserved(Browser *browser,
		const PreservedShellBrowser &preservedShellBrowser) = 0;
};
