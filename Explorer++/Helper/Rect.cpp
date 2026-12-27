// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "Rect.h"

Rect::Rect() : RECT()
{
}

Rect::Rect(const RECT &rect) : RECT(rect)
{
}

int Rect::GetWidth() const
{
	return right - left;
}

int Rect::GetHeight() const
{
	return bottom - top;
}

bool Rect::operator==(const Rect &other) const
{
	return left == other.left && top == other.top && right == other.right && bottom == other.bottom;
}
