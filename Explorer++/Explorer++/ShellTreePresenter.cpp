// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellTreePresenter.h"
#include "AppServices.h"
#include "Config.h"
#include "MouseEvent.h"
#include "ShellBrowser/NavigationEvents.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellEntry.h"
#include "ShellTreeViewNode.h"
#include "ShellTreeViewV2.h"
#include "TabEvents.h"
#include "../Helper/DragDropHelper.h"

ShellTreePresenter::ShellTreePresenter(ShellTreeViewV2 *view,
	const std::vector<PidlAbsolute> &rootPidls, Browser *browser, AppServices *appServices) :
	m_view(view),
	m_browser(browser),
	m_config(appServices->GetConfig()),
	m_shellEntryCollection(appServices->GetShellContext(), ShellItemFilter::ItemType::FoldersOnly,
		ShellItemFilter::HiddenItemPolicy::Include),
	m_adapter(&m_shellEntryCollection, appServices->GetRuntime(), appServices->GetIconFetcher())
{
	m_view->SetAdapter(&m_adapter);
	m_view->SetDelegate(this);

	SetUpRootNodes(rootPidls);

	AddSelectionObservers(appServices->GetNavigationEvents(), appServices->GetTabEvents());
}

void ShellTreePresenter::SetUpRootNodes(const std::vector<PidlAbsolute> &rootPidls)
{
	for (const auto &rootPidl : rootPidls)
	{
		auto *topLevelItem = m_shellEntryCollection.AddTopLevelEntry(rootPidl);
		m_view->ExpandNode(m_adapter.GetNodeForShellEntry(topLevelItem));
	}
}

void ShellTreePresenter::AddSelectionObservers(NavigationEvents *navigationEvents,
	TabEvents *tabEvents)
{
	m_connections.push_back(m_browser->AddLifecycleStateChangedObserver(
		std::bind_front(&ShellTreePresenter::OnBrowserLifecycleStateChanged, this)));

	m_connections.push_back(m_config->synchronizeTreeview.addObserver(
		std::bind(&ShellTreePresenter::UpdateSelection, this)));

	m_connections.push_back(
		m_config->showFolders.addObserver(std::bind(&ShellTreePresenter::UpdateSelection, this)));

	m_connections.push_back(navigationEvents->AddCommittedObserver(
		std::bind(&ShellTreePresenter::UpdateSelection, this),
		NavigationEventScope::ForActiveShellBrowser(*m_browser)));

	// When manually selecting an item in the treeview, a navigation will be initiated. It's
	// possible that navigation may fail, in which case, the selection will be reset by this
	// observer.
	m_connections.push_back(
		navigationEvents->AddFailedObserver(std::bind(&ShellTreePresenter::UpdateSelection, this),
			NavigationEventScope::ForActiveShellBrowser(*m_browser)));

	m_connections.push_back(navigationEvents->AddCancelledObserver(
		std::bind(&ShellTreePresenter::UpdateSelection, this),
		NavigationEventScope::ForActiveShellBrowser(*m_browser)));

	m_connections.push_back(
		tabEvents->AddSelectedObserver(std::bind(&ShellTreePresenter::UpdateSelection, this),
			TabEventScope::ForBrowser(*m_browser)));
}

void ShellTreePresenter::OnBrowserLifecycleStateChanged(Browser::LifecycleState updatedState)
{
	if (updatedState != Browser::LifecycleState::Main)
	{
		return;
	}

	// Updating the treeview selection is relatively expensive (as parent folders can need to be
	// enumerated), so it's not done at all during startup. Therefore, the selection will be set a
	// single time, once the application initialization is complete and all tabs have been restored.
	UpdateSelection();
}

void ShellTreePresenter::UpdateSelection()
{
	if (m_browser->GetLifecycleState() != Browser::LifecycleState::Main
		|| !m_config->synchronizeTreeview.get() || !m_config->showFolders.get())
	{
		return;
	}

	const auto *shellBrowser = m_browser->GetActiveShellBrowser();

	// When locating a folder in the treeview, each of the parent folders has to be enumerated. UNC
	// paths are contained within the Network folder and that folder can take a significant amount
	// of time to enumerate (e.g. 30 seconds).
	//
	// Therefore, locating a UNC path can take a non-trivial amount of time, as the Network folder
	// will have to be enumerated first. As that work is all done on the main thread, the
	// application will hang while the enumeration completes, something that's especially noticeable
	// on startup.
	//
	// Note that mapped drives don't have that specific issue, as they're contained within the "This
	// PC" folder. However, there is still the general problem that each parent folder has to be
	// enumerated and all the work is done on the main thread.
	if (PathIsUNC(shellBrowser->GetDirectoryPath().c_str()))
	{
		return;
	}

	const auto *shellEntry =
		m_shellEntryCollection.MaybeLoadEntryForPidl(shellBrowser->GetDirectory());

	if (!shellEntry)
	{
		return;
	}

	m_view->SelectNode(m_adapter.GetNodeForShellEntry(shellEntry));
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
