// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

class Browser;
struct WindowStorageData;

class BrowserFactory
{
public:
	virtual ~BrowserFactory() = default;

	virtual Browser *CreateBrowser(const WindowStorageData &storageData) = 0;
};
