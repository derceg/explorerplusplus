// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellTreePresenter.h"
#include "AppServices.h"
#include "Browser.h"
#include "MouseEvent.h"
#include "ShellEntry.h"
#include "ShellTreeViewNode.h"
#include "ShellTreeViewV2.h"
#include "../Helper/DragDropHelper.h"

ShellTreePresenter::ShellTreePresenter(ShellTreeViewV2 *view,
	const std::vector<PidlAbsolute> &rootPidls, Browser *browser, AppServices *appServices) :
	m_view(view),
	m_browser(browser),
	m_shellEntryCollection(appServices->GetShellContext(), ShellItemFilter::ItemType::FoldersOnly,
		ShellItemFilter::HiddenItemPolicy::Include),
	m_adapter(&m_shellEntryCollection, appServices->GetRuntime(), appServices->GetIconFetcher())
{
	m_view->SetAdapter(&m_adapter);
	m_view->SetDelegate(this);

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

void ShellTreePresenter::OnNodeMiddleClicked(TreeViewNode *targetNode, const MouseEvent &event)
{
	const auto *shellEntry = m_adapter.GetShellEntryForNode(targetNode);
	const auto &pidl = shellEntry->GetPidl();
	m_browser->OpenItem(pidl.Raw(), DetermineOpenDisposition(true, event.ctrlKey, event.shiftKey));
}

void ShellTreePresenter::OnBeginDrag(TreeViewNode *targetNode)
{
	StartDrag(targetNode);
}

void ShellTreePresenter::OnBeginRightButtonDrag(TreeViewNode *targetNode)
{
	StartDrag(targetNode);
}

void ShellTreePresenter::StartDrag(TreeViewNode *targetNode)
{
	const auto *shellEntry = m_adapter.GetShellEntryForNode(targetNode);
	StartDragForShellItems({ shellEntry->GetPidl().Raw() });
}
