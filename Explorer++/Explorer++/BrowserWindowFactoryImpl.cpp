// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BrowserWindowFactoryImpl.h"
#include "Explorer++.h"
#include <algorithm>

BrowserWindowFactoryImpl::BrowserWindowFactoryImpl(AppServices *appServices,
	HINSTANCE resourceInstance) :
	m_appServices(appServices),
	m_resourceInstance(resourceInstance)
{
}

BrowserWindowFactoryImpl::~BrowserWindowFactoryImpl() = default;

BrowserWindow *BrowserWindowFactoryImpl::CreateBrowserWindow(const WindowStorageData &storageData)
{
	auto browser = std::make_unique<Explorerplusplus>(storageData, m_appServices,
		m_resourceInstance, std::bind_front(&BrowserWindowFactoryImpl::OnBrowserClosed, this));
	auto *rawBrowser = browser.get();
	m_browsers.push_back(std::move(browser));
	return rawBrowser;
}

void BrowserWindowFactoryImpl::OnBrowserClosed(Explorerplusplus *browser)
{
	auto itr = std::ranges::find_if(m_browsers,
		[browser](const auto &ownedBrowser) { return ownedBrowser.get() == browser; });
	CHECK(itr != m_browsers.end());
	m_browsers.erase(itr);
}
