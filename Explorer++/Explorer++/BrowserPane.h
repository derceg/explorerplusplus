// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserPaneView.h"
#include "TabBar.h"
#include "TabBarBacking.h"

class AppServices;
class BrowserWindow;
class ShellBrowserFactory;
class ViewBase;

// Each browser pane contains a set of tabs, with each tab showing a file listing.
class BrowserPane
{
public:
	BrowserPane(ViewBase *parent, BrowserWindow *browser, ShellBrowserFactory *shellBrowserFactory,
		AppServices *appServices);

	BrowserPaneView *GetView();
	TabBar *GetTabBar();

private:
	BrowserPaneView m_view;
	TabBar m_tabBar;
	TabBarBacking m_tabBarBacking;
};
