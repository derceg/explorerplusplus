// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "WeakState.h"

WeakState::WeakState() : m_originalThreadId(UniqueThreadId::GetForCurrentThread())
{
}

void WeakState::Invalidate()
{
	DCHECK(m_isValid);
	CHECK(UniqueThreadId::GetForCurrentThread() == m_originalThreadId);
	m_isValid = false;
}

bool WeakState::IsValid() const
{
	CHECK(UniqueThreadId::GetForCurrentThread() == m_originalThreadId);
	return m_isValid;
}
