// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "UniqueThreadId.h"

class WeakState
{
public:
	WeakState();

	void Invalidate();
	bool IsValid() const;

private:
	bool m_isValid = true;
	const UniqueThreadId m_originalThreadId;
};
