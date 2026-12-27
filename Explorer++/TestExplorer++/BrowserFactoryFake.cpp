// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserFactoryFake.h"

BrowserFactoryFake::BrowserFactoryFake(BrowserFake::ViewType viewType,
	ShellBrowserFactory *shellBrowserFactory, AppServices *appServices) :
	m_viewType(viewType),
	m_shellBrowserFactory(shellBrowserFactory),
	m_appServices(appServices)
{
}

BrowserFactoryFake::~BrowserFactoryFake()
{
	CHECK(m_browsers.empty());
}

BrowserFake *BrowserFactoryFake::CreateBrowser(const WindowStorageData &storageData)
{
	auto browser = std::make_unique<BrowserFake>(storageData, m_viewType, m_shellBrowserFactory,
		m_appServices, std::bind_front(&BrowserFactoryFake::OnBrowserClosed, this));
	auto *rawBrowser = browser.get();
	m_browsers.push_back(std::move(browser));
	return rawBrowser;
}

void BrowserFactoryFake::OnBrowserClosed(BrowserFake *browser)
{
	auto itr = std::ranges::find_if(m_browsers,
		[browser](const auto &ownedBrowser) { return ownedBrowser.get() == browser; });
	CHECK(itr != m_browsers.end());
	m_browsers.erase(itr);
}

void BrowserFactoryFake::CloseAllBrowsers()
{
	while (!m_browsers.empty())
	{
		m_browsers.back()->Close();
	}
}
