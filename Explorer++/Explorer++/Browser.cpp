// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "Browser.h"
#include "ShellBrowser/ShellBrowser.h"

Browser::Browser() : m_id(idCounter++), m_commandTargetManager(this)
{
}

int Browser::GetId() const
{
	return m_id;
}

Browser::LifecycleState Browser::GetLifecycleState() const
{
	return m_lifecycleState;
}

void Browser::SetLifecycleState(LifecycleState state)
{
	if (state == LifecycleState::Main)
	{
		CHECK(m_lifecycleState == LifecycleState::Starting);
	}
	else if (state == LifecycleState::WillClose)
	{
		CHECK(m_lifecycleState == LifecycleState::Main);
	}
	else if (state == LifecycleState::Closing)
	{
		CHECK(m_lifecycleState == LifecycleState::WillClose);
	}
	else
	{
		CHECK(false);
	}

	m_lifecycleState = state;

	m_lifecycleStateChangedSignal(state);
}

boost::signals2::connection Browser::AddLifecycleStateChangedObserver(
	const LifecycleStateChangedSignal::slot_type &observer)
{
	return m_lifecycleStateChangedSignal.connect(observer);
}

BrowserCommandTargetManager *Browser::GetCommandTargetManager()
{
	return &m_commandTargetManager;
}

bool Browser::IsShellBrowserActive(const ShellBrowser *shellBrowser) const
{
	return shellBrowser == GetActiveShellBrowser();
}

void Browser::OpenDefaultItem()
{
	OpenDefaultItem(OpenFolderDisposition::CurrentTab);
}

void Browser::OpenItem(const std::wstring &itemPath)
{
	OpenItem(itemPath, OpenFolderDisposition::CurrentTab);
}

void Browser::OpenItem(PCIDLIST_ABSOLUTE pidlItem)
{
	OpenItem(pidlItem, OpenFolderDisposition::CurrentTab);
}
