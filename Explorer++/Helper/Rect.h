// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <windows.h>

struct Rect : RECT
{
	Rect();
	Rect(const RECT &rect);

	int GetWidth() const;
	int GetHeight() const;

	bool operator==(const Rect &other) const;
};
