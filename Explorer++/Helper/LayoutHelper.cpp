// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "LayoutHelper.h"
#include "WindowHelper.h"
#include <algorithm>

LayoutRect::LayoutRect(const RECT &bounds) : m_remaining(bounds)
{
}

RECT LayoutRect::TakeLeft(int width)
{
	width = std::min(width, GetRectWidth(&m_remaining));

	RECT result = m_remaining;
	result.right = result.left + width;

	m_remaining.left += width;

	return result;
}

RECT LayoutRect::TakeTop(int height)
{
	height = std::min(height, GetRectHeight(&m_remaining));

	RECT result = m_remaining;
	result.bottom = result.top + height;

	m_remaining.top += height;

	return result;
}

RECT LayoutRect::TakeRight(int width)
{
	width = std::min(width, GetRectWidth(&m_remaining));

	RECT result = m_remaining;
	result.left = result.right - width;

	m_remaining.right -= width;

	return result;
}

RECT LayoutRect::TakeBottom(int height)
{
	height = std::min(height, GetRectHeight(&m_remaining));

	RECT result = m_remaining;
	result.top = result.bottom - height;

	m_remaining.bottom -= height;

	return result;
}

RECT LayoutRect::GetRemaining() const
{
	return m_remaining;
}

RECT CenterVertically(const RECT &rect, int height)
{
	RECT result = rect;
	result.top += (GetRectHeight(&result) - height) / 2;
	result.bottom = result.top + height;
	return result;
}
