// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserWindowFactory.h"
#include <memory>
#include <vector>

class AppServices;
class Explorerplusplus;

class BrowserWindowFactoryImpl : public BrowserWindowFactory
{
public:
	BrowserWindowFactoryImpl(AppServices *appServices, HINSTANCE resourceInstance);
	~BrowserWindowFactoryImpl();

	BrowserWindow *CreateBrowserWindow(const WindowStorageData &storageData) override;

private:
	void OnBrowserClosed(Explorerplusplus *browser);

	AppServices *const m_appServices;
	const HINSTANCE m_resourceInstance;
	std::vector<std::unique_ptr<Explorerplusplus>> m_browsers;
};
