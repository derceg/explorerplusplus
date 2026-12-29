// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "Browser.h"
#include "ShellEntryCollection.h"
#include "ShellTreeViewAdapter.h"
#include "TreeViewDelegate.h"
#include <boost/signals2.hpp>
#include <vector>

class AppServices;
struct Config;
class NavigationEvents;
class PidlAbsolute;
class ShellTreeViewV2;
class TabEvents;

// Manages a TreeView instance that contains a hierarchical set of shell folders.
class ShellTreePresenter : private TreeViewDelegate
{
public:
	ShellTreePresenter(ShellTreeViewV2 *view, const std::vector<PidlAbsolute> &rootPidls,
		Browser *browser, AppServices *appServices);

private:
	friend class ShellTreePresenterTestApi;

	void SetUpRootNodes(const std::vector<PidlAbsolute> &rootPidls);
	void AddSelectionObservers(NavigationEvents *navigationEvents, TabEvents *tabEvents);
	void OnBrowserLifecycleStateChanged(Browser::LifecycleState updatedState);
	void UpdateSelection();

	// TreeViewDelegate
	void OnNodeMiddleClicked(TreeViewNode *targetNode, const MouseEvent &event) override;
	void OnBeginDrag(TreeViewNode *targetNode) override;
	void OnBeginRightButtonDrag(TreeViewNode *targetNode) override;

	void StartDrag(TreeViewNode *targetNode);

	ShellTreeViewV2 *const m_view;
	Browser *const m_browser;
	const Config *const m_config;
	ShellEntryCollection m_shellEntryCollection;
	ShellTreeViewAdapter m_adapter;
	std::vector<boost::signals2::scoped_connection> m_connections;
};
