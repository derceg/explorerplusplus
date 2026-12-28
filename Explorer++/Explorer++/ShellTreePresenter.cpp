// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellTreePresenter.h"
#include "AppServices.h"
#include "ShellTreeViewNode.h"
#include "ShellTreeViewV2.h"
#include "TestHelper.h"

ShellTreePresenter::ShellTreePresenter(ShellTreeViewV2 *view,
	const std::vector<PidlAbsolute> &rootPidls, AppServices *appServices) :
	m_view(view),
	m_shellEntryCollection(appServices->GetShellContext(), ShellItemFilter::ItemType::FoldersOnly,
		ShellItemFilter::HiddenItemPolicy::Include),
	m_adapter(&m_shellEntryCollection, appServices->GetRuntime(), appServices->GetIconFetcher())
{
	m_view->SetAdapter(&m_adapter);

	SetUpRootNodes(rootPidls);
}

void ShellTreePresenter::SetUpRootNodes(const std::vector<PidlAbsolute> &rootPidls)
{
	for (const auto &rootPidl : rootPidls)
	{
		auto *topLevelItem = m_shellEntryCollection.AddTopLevelEntry(rootPidl);
		m_view->ExpandNode(m_adapter.GetNodeForShellEntry(topLevelItem));
	}
}

const ShellTreeViewAdapter *ShellTreePresenter::GetAdaptorForTesting() const
{
	CHECK(IsInTest());
	return &m_adapter;
}
