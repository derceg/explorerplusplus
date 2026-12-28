// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ViewBase.h"

class AddressBarView;
class BookmarksToolbarView;
class DisplayWindowView;
class DrivesToolbarView;
class FoldersPaneView;
class MainRebarView;
class MainToolbarView;
class MenuView;
class ShellTreeViewV2;
class StatusBarView;

namespace Applications
{

class ApplicationToolbarView;

}

class BrowserView : public ViewBase
{
public:
	enum class FocusChangeDirection
	{
		Previous,
		Next
	};

	enum class FocusTarget
	{
		AddressBar,
		TreeView,
		ListView
	};

	BrowserView(HWND hwnd) : ViewBase(hwnd, nullptr)
	{
	}

	~BrowserView()
	{
		CHECK(IsDestroyed());
	}

	virtual bool IsActive() const = 0;
	virtual void Activate() = 0;

	virtual MenuView *GetMainMenuView() const = 0;

	virtual MainRebarView *GetMainRebarView() const = 0;
	virtual MainToolbarView *GetMainToolbarView() const = 0;
	virtual AddressBarView *GetAddressBarView() const = 0;
	virtual BookmarksToolbarView *GetBookmarksToolbarView() const = 0;
	virtual DrivesToolbarView *GetDrivesToolbarView() const = 0;
	virtual Applications::ApplicationToolbarView *GetApplicationToolbarView() const = 0;

	virtual FoldersPaneView *GetFoldersPaneView() const = 0;
	virtual ShellTreeViewV2 *GetShellTreeView() const = 0;

	virtual DisplayWindowView *GetDisplayWindowView() const = 0;
	virtual StatusBarView *GetStatusBarView() const = 0;

	virtual void FocusNextWindow(FocusChangeDirection direction) = 0;
	virtual void OnTargetFocused(FocusTarget target) = 0;
};
