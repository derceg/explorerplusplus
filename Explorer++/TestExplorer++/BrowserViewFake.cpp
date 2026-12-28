// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserViewFake.h"

BrowserViewFake::BrowserViewFake(const RECT &bounds) : BrowserView(CreateBrowserWindow(bounds))
{
}

HWND BrowserViewFake::CreateBrowserWindow(const RECT &bounds)
{
	static bool classRegistered = false;

	if (!classRegistered)
	{
		RegisterBrowserWindowClass();

		classRegistered = true;
	}

	HWND hwnd = CreateWindow(CLASS_NAME, L"", WS_OVERLAPPEDWINDOW | WS_DISABLED, CW_USEDEFAULT,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, GetModuleHandle(nullptr),
		nullptr);
	CHECK(hwnd);

	WINDOWPLACEMENT placement = {};
	placement.length = sizeof(placement);
	BOOL res = GetWindowPlacement(hwnd, &placement);
	CHECK(res);

	placement.showCmd = SW_HIDE;
	placement.rcNormalPosition = bounds;
	res = SetWindowPlacement(hwnd, &placement);
	CHECK(res);

	return hwnd;
}

void BrowserViewFake::RegisterBrowserWindowClass()
{
	WNDCLASS windowClass = {};
	windowClass.lpfnWndProc = DefWindowProc;
	windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	windowClass.lpszClassName = CLASS_NAME;
	windowClass.hInstance = GetModuleHandle(nullptr);
	windowClass.style = 0;
	auto atom = RegisterClass(&windowClass);
	CHECK(atom);
}

bool BrowserViewFake::IsActive() const
{
	return m_active;
}

void BrowserViewFake::Activate()
{
	m_activationCount++;
}

MenuView *BrowserViewFake::GetMainMenuView() const
{
	return nullptr;
}

MainRebarView *BrowserViewFake::GetMainRebarView() const
{
	return nullptr;
}

MainToolbarView *BrowserViewFake::GetMainToolbarView() const
{
	return nullptr;
}

AddressBarView *BrowserViewFake::GetAddressBarView() const
{
	return nullptr;
}

BookmarksToolbarView *BrowserViewFake::GetBookmarksToolbarView() const
{
	return nullptr;
}

DrivesToolbarView *BrowserViewFake::GetDrivesToolbarView() const
{
	return nullptr;
}

Applications::ApplicationToolbarView *BrowserViewFake::GetApplicationToolbarView() const
{
	return nullptr;
}

FoldersPaneView *BrowserViewFake::GetFoldersPaneView() const
{
	return nullptr;
}

ShellTreeViewV2 *BrowserViewFake::GetShellTreeView() const
{
	return nullptr;
}

DisplayWindowView *BrowserViewFake::GetDisplayWindowView() const
{
	return nullptr;
}

StatusBarView *BrowserViewFake::GetStatusBarView() const
{
	return nullptr;
}

void BrowserViewFake::FocusNextWindow(FocusChangeDirection direction)
{
	UNREFERENCED_PARAMETER(direction);
}

void BrowserViewFake::OnTargetFocused(FocusTarget target)
{
	UNREFERENCED_PARAMETER(target);
}

void BrowserViewFake::SetActive(bool active)
{
	m_active = active;
}

int BrowserViewFake::GetActivationCount() const
{
	return m_activationCount;
}
