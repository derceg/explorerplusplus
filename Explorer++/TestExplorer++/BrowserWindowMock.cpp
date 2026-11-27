// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserWindowMock.h"

BrowserWindowMock::BrowserWindowMock() : m_view({ 0, 0, 0, 0 })
{
}

BrowserWindowFakeView *BrowserWindowMock::GetView()
{
	return &m_view;
}

const BrowserWindowFakeView *BrowserWindowMock::GetView() const
{
	return &m_view;
}
