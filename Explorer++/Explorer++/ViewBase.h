// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <memory>
#include <vector>

class DropTargetDelegate;
class ScopedDropTargetRegistration;
class WindowSubclass;

class ViewBase
{
public:
	ViewBase(HWND hwnd, ViewBase *parent);
	virtual ~ViewBase();

	HWND GetHWND() const;

	void Show();
	void Hide();

	void Focus();

	virtual void InvalidateLayout();

	void EnableDropTarget(DropTargetDelegate *dropTargetDelegate);
	void DisableDropTarget();

	void Destroy();

protected:
	void AddSubclass(std::unique_ptr<WindowSubclass> subclass);

private:
	LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	void OnNcDestroy();

	ViewBase *const m_parent;
	HWND m_hwnd = nullptr;
	std::vector<std::unique_ptr<WindowSubclass>> m_windowSubclasses;
	std::unique_ptr<ScopedDropTargetRegistration> m_dropTargetRegistration;
};
