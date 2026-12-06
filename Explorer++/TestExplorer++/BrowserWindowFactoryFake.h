// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserWindowFactory.h"
#include "BrowserWindowFake.h"
#include <memory>
#include <vector>

class AppServices;
class ShellBrowserFactory;

class BrowserWindowFactoryFake : public BrowserWindowFactory
{
public:
	BrowserWindowFactoryFake(ShellBrowserFactory *shellBrowserFactory, AppServices *appServices);

	// BrowserWindowFactory
	BrowserWindowFake *CreateBrowserWindow(const WindowStorageData &storageData) override;

private:
	void OnBrowserClosed(BrowserWindowFake *browser);

	ShellBrowserFactory *const m_shellBrowserFactory;
	AppServices *const m_appServices;
	std::vector<std::unique_ptr<BrowserWindowFake>> m_browsers;
};
