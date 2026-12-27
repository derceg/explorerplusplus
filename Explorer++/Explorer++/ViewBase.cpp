// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ViewBase.h"
#include "../Helper/Rect.h"
#include "../Helper/ScopedDropTargetRegistration.h"
#include "../Helper/WindowSubclass.h"

ViewBase::ViewBase(HWND hwnd, ViewBase *parent) : m_parent(parent), m_hwnd(hwnd)
{
	AddSubclass(
		std::make_unique<WindowSubclass>(m_hwnd, std::bind_front(&ViewBase::WndProc, this)));
}

ViewBase::~ViewBase() = default;

HWND ViewBase::GetHWND() const
{
	// If this CHECK is triggered, it means a window has been destroyed early, while a derived class
	// or outside client is still trying to access it.
	CHECK(m_hwnd);

	return m_hwnd;
}

Rect ViewBase::GetBounds() const
{
	if (m_parent)
	{
		return GetBoundsRelativeTo(m_parent);
	}

	return GetBoundsInScreen();
}

Rect ViewBase::GetBoundsRelativeTo(const ViewBase *view) const
{
	auto bounds = GetBoundsInScreen();

	SetLastError(0);
	auto res = MapWindowPoints(nullptr, view->GetHWND(), reinterpret_cast<POINT *>(&bounds), 2);
	CHECK(!(res == 0 && GetLastError() != 0));

	return bounds;
}

Rect ViewBase::GetBoundsInScreen() const
{
	Rect bounds;
	auto res = GetWindowRect(GetHWND(), &bounds);
	CHECK(res);
	return bounds;
}

Rect ViewBase::GetClientBounds() const
{
	Rect bounds;
	auto res = GetClientRect(GetHWND(), &bounds);
	CHECK(res);
	return bounds;
}

bool ViewBase::IsVisible() const
{
	return IsWindowVisible(GetHWND());
}

bool ViewBase::IsVisibleInWindow() const
{
	if (!m_parent)
	{
		return true;
	}

	return HasVisibleStyle() && m_parent->IsVisibleInWindow();
}

bool ViewBase::HasVisibleStyle() const
{
	auto style = GetWindowLongPtr(GetHWND(), GWL_STYLE);
	CHECK(style != 0);

	return WI_IsFlagSet(style, WS_VISIBLE);
}

void ViewBase::Show()
{
	ShowWindow(GetHWND(), SW_SHOW);
}

void ViewBase::Hide()
{
	ShowWindow(GetHWND(), SW_HIDE);
}

bool ViewBase::HasFocus() const
{
	return GetFocus() == GetHWND();
}

bool ViewBase::ContainsFocus() const
{
	return HasFocus() || IsChild(GetHWND(), GetFocus());
}

void ViewBase::Focus()
{
	if (!IsVisibleInWindow())
	{
		return;
	}

	SetFocus(GetFocusTarget());
}

HWND ViewBase::GetFocusTarget() const
{
	return GetHWND();
}

void ViewBase::InvalidateLayout()
{
	if (m_parent)
	{
		m_parent->InvalidateLayout();
	}
}

void ViewBase::EnableDropTarget(DropTargetDelegate *dropTargetDelegate)
{
	m_dropTargetRegistration =
		std::make_unique<ScopedDropTargetRegistration>(GetHWND(), dropTargetDelegate);
}

void ViewBase::DisableDropTarget()
{
	m_dropTargetRegistration.reset();
}

void ViewBase::Destroy()
{
	auto res = DestroyWindow(GetHWND());
	CHECK(res);
}

bool ViewBase::IsDestroyed() const
{
	return m_hwnd == nullptr;
}

void ViewBase::AddSubclass(std::unique_ptr<WindowSubclass> subclass)
{
	m_windowSubclasses.push_back(std::move(subclass));
}

LRESULT ViewBase::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_NCDESTROY:
		OnNcDestroy();
		break;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

void ViewBase::OnNcDestroy()
{
	// A derived class might subclass:
	//
	// 1. The window itself.
	// 2. One or more of the window's children.
	// 3. The parent window.
	//
	// Case 3 is risky, since this class is designed to be held for the lifetime of the parent. That
	// means that the window being managed here can be destroyed while this class temporarily
	// remains live (and the other children of the parent window are destroyed). Which then means
	// that a parent window subclass can continue to receive messages even after the window has been
	// destroyed. Attempting to call GetHWND() in that situation is going to trigger a CHECK
	// failure, since the window is gone.
	//
	// Therefore, clearing the subclasses here ensures that a derived class isn't going to continue
	// to process window messages after the window is destroyed.
	m_windowSubclasses.clear();

	DisableDropTarget();

	m_hwnd = nullptr;
}
