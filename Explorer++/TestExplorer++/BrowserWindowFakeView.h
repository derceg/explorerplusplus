// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserView.h"
#include <wil/resource.h>

class BrowserWindowFakeView : public BrowserView
{
public:
	BrowserWindowFakeView(const RECT &bounds);

	// BrowserView
	bool IsActive() const override;
	void Activate() override;
	MainToolbarView *GetMainToolbarView() const override;
	AddressBarView *GetAddressBarView() const override;
	void FocusNextWindow(FocusChangeDirection direction) override;

	void SetActive(bool active);
	int GetActivationCount() const;

private:
	static constexpr wchar_t CLASS_NAME[] = L"TestExplorer++BrowserWindowClass";

	static HWND CreateBrowserWindow(const RECT &bounds);
	static void RegisterBrowserWindowClass();

	wil::unique_hwnd m_ownedWindow;
	bool m_active = false;
	int m_activationCount = 0;
};
