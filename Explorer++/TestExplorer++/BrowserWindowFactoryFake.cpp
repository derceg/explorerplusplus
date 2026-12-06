// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserWindowFactoryFake.h"

BrowserWindowFactoryFake::BrowserWindowFactoryFake(ShellBrowserFactory *shellBrowserFactory,
	AppServices *appServices) :
	m_shellBrowserFactory(shellBrowserFactory),
	m_appServices(appServices)
{
}

BrowserWindowFake *BrowserWindowFactoryFake::CreateBrowserWindow(
	const WindowStorageData &storageData)
{
	auto browser = std::make_unique<BrowserWindowFake>(storageData, m_shellBrowserFactory,
		m_appServices, std::bind_front(&BrowserWindowFactoryFake::OnBrowserClosed, this));
	auto *rawBrowser = browser.get();
	m_browsers.push_back(std::move(browser));
	return rawBrowser;
}

void BrowserWindowFactoryFake::OnBrowserClosed(BrowserWindowFake *browser)
{
	auto itr = std::ranges::find_if(m_browsers,
		[browser](const auto &ownedBrowser) { return ownedBrowser.get() == browser; });
	CHECK(itr != m_browsers.end());
	m_browsers.erase(itr);
}
