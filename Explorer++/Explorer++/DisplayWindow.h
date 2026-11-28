// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "DisplayWindowViewDelegate.h"
#include <boost/signals2.hpp>
#include <vector>

class AcceleratorManager;
class AppServices;
class BrowserWindow;
struct Config;
class DisplayWindowView;
class IconFetcher;
class ResourceLoader;
class ShellBrowser;
class ShellBrowserImpl;

class DisplayWindow : private DisplayWindowViewDelegate
{
public:
	DisplayWindow(DisplayWindowView *view, BrowserWindow *browser, AppServices *appServices);

private:
	void UpdateView();
	void UpdateViewForZeroFiles(const ShellBrowser *shellBrowser);
	void UpdateViewForOneFile(const ShellBrowserImpl *shellBrowser);
	void UpdateViewForMultipleFiles(const ShellBrowserImpl *shellBrowser);

	// DisplayWindowViewDelegate
	void OnThumbnailImageClicked(const std::wstring &filePath) override;
	void OnShowIconContextMenu(const POINT &ptScreen) override;
	void OnShowBackgroundContextMenu(const POINT &ptScreen) override;

	DisplayWindowView *const m_view;
	BrowserWindow *const m_browser;
	IconFetcher *const m_iconFetcher;
	Config *const m_config;
	const AcceleratorManager *const m_acceleratorManager;
	const ResourceLoader *const m_resourceLoader;
	std::vector<boost::signals2::scoped_connection> m_connections;
};
