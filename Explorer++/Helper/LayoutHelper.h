// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

class LayoutRect
{
public:
	LayoutRect(const RECT &bounds);

	RECT TakeLeft(int width);
	RECT TakeTop(int height);
	RECT TakeRight(int width);
	RECT TakeBottom(int height);

	RECT GetRemaining() const;

private:
	RECT m_remaining;
};

RECT CenterVertically(const RECT &rect, int height);
