// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "LayoutHelper.h"
#include "WindowHelper.h"
#include <algorithm>

LayoutRect::LayoutRect(const Rect &bounds) : m_remaining(bounds)
{
}

Rect LayoutRect::TakeLeft(int width)
{
	width = std::min(width, GetRectWidth(&m_remaining));

	Rect result = m_remaining;
	result.right = result.left + width;

	m_remaining.left += width;

	return result;
}

Rect LayoutRect::TakeTop(int height)
{
	height = std::min(height, GetRectHeight(&m_remaining));

	Rect result = m_remaining;
	result.bottom = result.top + height;

	m_remaining.top += height;

	return result;
}

Rect LayoutRect::TakeRight(int width)
{
	width = std::min(width, GetRectWidth(&m_remaining));

	Rect result = m_remaining;
	result.left = result.right - width;

	m_remaining.right -= width;

	return result;
}

Rect LayoutRect::TakeBottom(int height)
{
	height = std::min(height, GetRectHeight(&m_remaining));

	Rect result = m_remaining;
	result.top = result.bottom - height;

	m_remaining.bottom -= height;

	return result;
}

Rect LayoutRect::GetRemaining() const
{
	return m_remaining;
}

Rect CenterVertically(const Rect &rect, int height)
{
	Rect result = rect;
	result.top += (GetRectHeight(&result) - height) / 2;
	result.bottom = result.top + height;
	return result;
}
