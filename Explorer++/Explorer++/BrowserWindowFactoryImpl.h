// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserWindowFactory.h"
#include <memory>
#include <vector>

class AppServices;
class Explorerplusplus;
class ShellBrowserFactory;

class BrowserWindowFactoryImpl : public BrowserWindowFactory
{
public:
	BrowserWindowFactoryImpl(ShellBrowserFactory *shellBrowserFactory, AppServices *appServices);
	~BrowserWindowFactoryImpl();

	BrowserWindow *CreateBrowserWindow(const WindowStorageData &storageData) override;

private:
	void OnBrowserClosed(Explorerplusplus *browser);

	ShellBrowserFactory *const m_shellBrowserFactory;
	AppServices *const m_appServices;
	std::vector<std::unique_ptr<Explorerplusplus>> m_browsers;
};
