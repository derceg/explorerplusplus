// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserViewImplTestApi.h"
#include "BrowserViewImpl.h"

BrowserViewImplTestApi::BrowserViewImplTestApi(BrowserViewImpl *view) : m_view(view)
{
}

void BrowserViewImplTestApi::Activate()
{
	m_view->OnActivate(WA_ACTIVE, false);
}

void BrowserViewImplTestApi::Deactivate()
{
	m_view->OnActivate(WA_INACTIVE, false);
}
