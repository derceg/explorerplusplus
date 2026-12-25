// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BrowserPane.h"
#include "AppServices.h"

BrowserPane::BrowserPane(ViewBase *parent, Browser *browser,
	ShellBrowserFactory *shellBrowserFactory, AppServices *appServices) :
	m_view(parent, appServices->GetThemeManager(), appServices->GetConfig(),
		appServices->GetResourceLoader()),
	m_tabBar(m_view.GetTabBarView(), browser, shellBrowserFactory, appServices),
	m_tabBarBacking(m_view.GetTabBarBackingView(), browser, &m_tabBar, appServices)
{
}

BrowserPaneView *BrowserPane::GetView()
{
	return &m_view;
}

TabBar *BrowserPane::GetTabBar()
{
	return &m_tabBar;
}

const TabBar *BrowserPane::GetTabBar() const
{
	return &m_tabBar;
}
