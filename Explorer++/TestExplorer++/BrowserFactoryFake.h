// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserFactory.h"
#include "BrowserFake.h"
#include <memory>
#include <vector>

class AppServices;
class ShellBrowserFactory;

class BrowserFactoryFake : public BrowserFactory
{
public:
	BrowserFactoryFake(BrowserFake::ViewType viewType, ShellBrowserFactory *shellBrowserFactory,
		AppServices *appServices);
	~BrowserFactoryFake();

	// BrowserFactory
	BrowserFake *CreateBrowser(const WindowStorageData &storageData) override;

	void CloseAllBrowsers();

private:
	void OnBrowserClosed(BrowserFake *browser);

	BrowserFake::ViewType m_viewType;
	ShellBrowserFactory *const m_shellBrowserFactory;
	AppServices *const m_appServices;
	std::vector<std::unique_ptr<BrowserFake>> m_browsers;
};
