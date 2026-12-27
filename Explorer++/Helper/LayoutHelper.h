// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Rect.h"

class LayoutRect
{
public:
	LayoutRect(const Rect &bounds);

	Rect TakeLeft(int width);
	Rect TakeTop(int height);
	Rect TakeRight(int width);
	Rect TakeBottom(int height);

	Rect GetRemaining() const;

private:
	Rect m_remaining;
};

Rect CenterVertically(const Rect &rect, int height);
