// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <memory>
#include <vector>

class DropTargetDelegate;
struct Rect;
class ScopedDropTargetRegistration;
class WindowSubclass;

class ViewBase
{
public:
	ViewBase(HWND hwnd, ViewBase *parent);
	virtual ~ViewBase();

	HWND GetHWND() const;

	// Returns the bounds of the view in parent client coordinates, or screen coordinates for a
	// top-level view.
	Rect GetBounds() const;

	// Returns the bounds of the view in the specified view's client coordinates.
	Rect GetBoundsRelativeTo(const ViewBase *view) const;

	// Returns the bounds of the view in screen coordinates.
	Rect GetBoundsInScreen() const;

	// Returns the client rectangle in local client coordinates.
	Rect GetClientBounds() const;

	// Returns true if this view and its parents are all visible.
	bool IsVisible() const;

	// Returns true if this view and its parents are all visible, excluding the top-level view. That
	// is, this will return true even if the top-level view is hidden.
	bool IsVisibleInWindow() const;

	void Show();
	void Hide();

	// Returns true if this view has focus.
	bool HasFocus() const;

	// Returns true if this view has focus, or one of its children has focus.
	bool ContainsFocus() const;

	void Focus();

	virtual void InvalidateLayout();

	void EnableDropTarget(DropTargetDelegate *dropTargetDelegate);
	void DisableDropTarget();

	void Destroy();
	bool IsDestroyed() const;

protected:
	void AddSubclass(std::unique_ptr<WindowSubclass> subclass);

private:
	bool HasVisibleStyle() const;

	virtual HWND GetFocusTarget() const;

	LRESULT WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	void OnNcDestroy();

	ViewBase *const m_parent;
	HWND m_hwnd = nullptr;
	std::vector<std::unique_ptr<WindowSubclass>> m_windowSubclasses;
	std::unique_ptr<ScopedDropTargetRegistration> m_dropTargetRegistration;
};
