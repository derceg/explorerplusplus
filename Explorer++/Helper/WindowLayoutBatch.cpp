// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "WindowLayoutBatch.h"
#include "WindowHelper.h"
#include <wil/common.h>

void WindowLayoutBatch::SetBounds(HWND hwnd, const RECT &bounds)
{
	m_changes[hwnd].bounds = bounds;
}

void WindowLayoutBatch::SetVisible(HWND hwnd, bool visible)
{
	m_changes[hwnd].visible = visible;
}

void WindowLayoutBatch::PlaceOrHide(HWND hwnd, const std::optional<RECT> &bounds)
{
	auto &change = m_changes[hwnd];
	change.bounds = bounds;
	change.visible = bounds.has_value();
}

void WindowLayoutBatch::Apply()
{
	if (m_changes.empty())
	{
		return;
	}

	auto deferInfo = BeginDeferWindowPos(static_cast<int>(m_changes.size()));
	CHECK(deferInfo);

	for (const auto &[hwnd, change] : m_changes)
	{
		UINT flags = SWP_NOZORDER | SWP_NOACTIVATE;
		RECT bounds = {};

		if (change.bounds)
		{
			bounds = *change.bounds;
		}
		else
		{
			WI_SetAllFlags(flags, SWP_NOMOVE | SWP_NOSIZE);
		}

		if (change.visible)
		{
			WI_SetAllFlags(flags, *change.visible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
		}

		deferInfo = DeferWindowPos(deferInfo, hwnd, nullptr, bounds.left, bounds.top,
			GetRectWidth(&bounds), GetRectHeight(&bounds), flags);
		CHECK(deferInfo);
	}

	auto res = EndDeferWindowPos(deferInfo);
	CHECK(res);
}
