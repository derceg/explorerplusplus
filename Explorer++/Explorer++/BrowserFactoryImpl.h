// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserFactory.h"
#include <memory>
#include <vector>

class AppServices;
class BrowserImpl;
class ShellBrowserFactory;

class BrowserFactoryImpl : public BrowserFactory
{
public:
	BrowserFactoryImpl(ShellBrowserFactory *shellBrowserFactory, AppServices *appServices);
	~BrowserFactoryImpl();

	Browser *CreateBrowser(const WindowStorageData &storageData) override;

private:
	void OnBrowserClosed(BrowserImpl *browser);

	ShellBrowserFactory *const m_shellBrowserFactory;
	AppServices *const m_appServices;
	std::vector<std::unique_ptr<BrowserImpl>> m_browsers;
};
