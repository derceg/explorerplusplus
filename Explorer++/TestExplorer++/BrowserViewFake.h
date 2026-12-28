// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "BrowserView.h"

class BrowserViewFake : public BrowserView
{
public:
	BrowserViewFake(const RECT &bounds);

	// BrowserView
	bool IsActive() const override;
	void Activate() override;
	MenuView *GetMainMenuView() const override;
	MainRebarView *GetMainRebarView() const override;
	MainToolbarView *GetMainToolbarView() const override;
	AddressBarView *GetAddressBarView() const override;
	BookmarksToolbarView *GetBookmarksToolbarView() const override;
	DrivesToolbarView *GetDrivesToolbarView() const override;
	Applications::ApplicationToolbarView *GetApplicationToolbarView() const override;
	FoldersPaneView *GetFoldersPaneView() const override;
	ShellTreeViewV2 *GetShellTreeView() const override;
	DisplayWindowView *GetDisplayWindowView() const override;
	StatusBarView *GetStatusBarView() const override;
	void FocusNextWindow(FocusChangeDirection direction) override;
	void OnTargetFocused(FocusTarget target) override;

	void SetActive(bool active);
	int GetActivationCount() const;

private:
	static constexpr wchar_t CLASS_NAME[] = L"TestExplorer++BrowserWindowClass";

	static HWND CreateBrowserWindow(const RECT &bounds);
	static void RegisterBrowserWindowClass();

	bool m_active = false;
	int m_activationCount = 0;
};
