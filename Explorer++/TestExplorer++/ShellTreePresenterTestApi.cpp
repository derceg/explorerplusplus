// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellTreePresenterTestApi.h"
#include "ShellEntry.h"
#include "ShellTreePresenter.h"
#include "ShellTreeViewV2.h"

ShellTreePresenterTestApi::ShellTreePresenterTestApi(ShellTreePresenter *presenter) :
	m_presenter(presenter)
{
}

ShellEntry *ShellTreePresenterTestApi::GetShellEntryForPidl(const PidlAbsolute &pidl) const
{
	auto *shellEntry = m_presenter->m_shellEntryCollection.MaybeGetEntryForPidl(pidl);
	CHECK(shellEntry);
	return shellEntry;
}

const PidlAbsolute &ShellTreePresenterTestApi::GetSelectedPidl() const
{
	const auto *shellEntry =
		m_presenter->m_adapter.GetShellEntryForNode(m_presenter->m_view->GetSelectedNode());
	return shellEntry->GetPidl();
}

TreeViewDelegate *ShellTreePresenterTestApi::GetDelegate()
{
	return m_presenter;
}

ShellTreeViewAdapter *ShellTreePresenterTestApi::GetAdaptor()
{
	return &m_presenter->m_adapter;
}

const ShellTreeViewAdapter *ShellTreePresenterTestApi::GetAdaptor() const
{
	return &m_presenter->m_adapter;
}
