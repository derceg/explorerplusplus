// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserMock.h"

BrowserMock::BrowserMock() : m_view({ 0, 0, 0, 0 })
{
}

BrowserMock::~BrowserMock()
{
	m_view.Destroy();
}

BrowserViewFake *BrowserMock::GetView()
{
	return &m_view;
}

const BrowserViewFake *BrowserMock::GetView() const
{
	return &m_view;
}
