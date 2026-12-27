// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

class BrowserViewImpl;

class BrowserViewImplTestApi
{
public:
	BrowserViewImplTestApi(BrowserViewImpl *view);

	void Activate();
	void Deactivate();

private:
	BrowserViewImpl *const m_view;
};
