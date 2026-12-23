// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BrowserFactoryImpl.h"
#include "BrowserImpl.h"
#include <algorithm>

BrowserFactoryImpl::BrowserFactoryImpl(ShellBrowserFactory *shellBrowserFactory,
	AppServices *appServices) :
	m_shellBrowserFactory(shellBrowserFactory),
	m_appServices(appServices)
{
}

BrowserFactoryImpl::~BrowserFactoryImpl() = default;

Browser *BrowserFactoryImpl::CreateBrowser(const WindowStorageData &storageData)
{
	auto browser = std::make_unique<BrowserImpl>(storageData, m_shellBrowserFactory, m_appServices,
		std::bind_front(&BrowserFactoryImpl::OnBrowserClosed, this));
	auto *rawBrowser = browser.get();
	m_browsers.push_back(std::move(browser));
	return rawBrowser;
}

void BrowserFactoryImpl::OnBrowserClosed(BrowserImpl *browser)
{
	auto itr = std::ranges::find_if(m_browsers,
		[browser](const auto &ownedBrowser) { return ownedBrowser.get() == browser; });
	CHECK(itr != m_browsers.end());
	m_browsers.erase(itr);
}
