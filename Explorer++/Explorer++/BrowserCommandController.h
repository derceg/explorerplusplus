// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Literals.h"
#include "NavigationHelper.h"
#include "../Helper/ShellHelper.h"
#include <boost/core/noncopyable.hpp>

class AppServices;
class BrowserWindow;
struct Config;
class ShellBrowser;

class BrowserCommandController : private boost::noncopyable
{
public:
	BrowserCommandController(BrowserWindow *browser, AppServices *appServices);

	bool IsCommandEnabled(int command) const;
	void ExecuteCommand(int command,
		OpenFolderDisposition disposition = OpenFolderDisposition::CurrentTab);

private:
	// When changing the font size, it will be decreased/increased by this amount.
	static constexpr int FONT_SIZE_CHANGE_DELTA = 1_pt;

	enum class FontSizeType
	{
		Decrease,
		Increase
	};

	bool IsCommandContextSensitive(int command) const;

	bool CanStartCommandPrompt() const;
	bool CanChangeMainFontSize(FontSizeType sizeType) const;
	bool CanAutoArrange() const;

	void OnNewTab();
	void OnCloseTab();
	void OnCloneWindow();
	void StartCommandPrompt(LaunchProcessFlags flags = LaunchProcessFlags::None);
	void CopyFolderPath() const;
	void OnChangeMainFontSize(FontSizeType sizeType);
	void OnResetMainFontSize();
	void OnSelectColumns();
	void OnChangeDisplayColors();
	void GoBack(OpenFolderDisposition disposition);
	void GoForward(OpenFolderDisposition disposition);
	void GoUp(OpenFolderDisposition disposition);
	void GoToPath(const std::wstring &path, OpenFolderDisposition disposition);
	void GoToKnownFolder(REFKNOWNFOLDERID knownFolderId, OpenFolderDisposition disposition);
	void OnSearch();
	void OnCustomizeColors();
	void OnRunScript();
	void OnShowOptions();
	void OnSearchTabs();
	void OnOpenOnlineDocumentation();
	void OnCheckForUpdates();
	void OnAbout();
	void OnDuplicateTab();
	void OnSelectTabAtIndex(int index);
	void OnSelectLastTab();

	ShellBrowser *GetActiveShellBrowser();
	const ShellBrowser *GetActiveShellBrowser() const;

	BrowserWindow *const m_browser;
	AppServices *const m_appServices;
	Config *const m_config;
};
