// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "WindowSubclass.h"

WindowSubclass::WindowSubclass(HWND hwnd, Subclass subclass) :
	m_hwnd(hwnd),
	m_subclass(subclass),
	m_subclassId(m_subclassIdCounter++)
{
	// This call should always succeed, so if it fails, it likely indicates a programming error. For
	// example, the window handle could be invalid, or the caller could be invoking this method on a
	// different thread to the thread the window was created on.
	m_subclassInstalled =
		SetWindowSubclass(hwnd, SubclassProcStub, m_subclassId, reinterpret_cast<DWORD_PTR>(this));
	CHECK(m_subclassInstalled);
}

WindowSubclass::~WindowSubclass()
{
	RemoveSubclass();
}

LRESULT CALLBACK WindowSubclass::SubclassProcStub(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
	UINT_PTR subclassId, DWORD_PTR data)
{
	UNREFERENCED_PARAMETER(subclassId);

	auto *subclassWrapper = reinterpret_cast<WindowSubclass *>(data);

	if (msg == WM_NCDESTROY)
	{
		subclassWrapper->RemoveSubclass();
	}

	return subclassWrapper->m_subclass(hwnd, msg, wParam, lParam);
}

void WindowSubclass::RemoveSubclass()
{
	if (!m_subclassInstalled)
	{
		return;
	}

	auto res = RemoveWindowSubclass(m_hwnd, SubclassProcStub, m_subclassId);
	CHECK(res);

	m_subclassInstalled = false;
}
