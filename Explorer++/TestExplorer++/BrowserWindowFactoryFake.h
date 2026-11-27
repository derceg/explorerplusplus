// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserWindowFactory.h"
#include "BrowserWindowFake.h"
#include <memory>
#include <vector>

class AppServices;

class BrowserWindowFactoryFake : public BrowserWindowFactory
{
public:
	BrowserWindowFactoryFake(AppServices *appServices);

	// BrowserWindowFactory
	BrowserWindowFake *CreateBrowserWindow(const WindowStorageData &storageData) override;

private:
	void OnBrowserClosed(BrowserWindowFake *browser);

	AppServices *const m_appServices;
	std::vector<std::unique_ptr<BrowserWindowFake>> m_browsers;
};
