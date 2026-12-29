// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellEntryCollection.h"
#include "ShellTreeViewAdapter.h"
#include "TreeViewDelegate.h"
#include <vector>

class AppServices;
class Browser;
class PidlAbsolute;
class ShellTreeViewV2;

// Manages a TreeView instance that contains a hierarchical set of shell folders.
class ShellTreePresenter : private TreeViewDelegate
{
public:
	ShellTreePresenter(ShellTreeViewV2 *view, const std::vector<PidlAbsolute> &rootPidls,
		Browser *browser, AppServices *appServices);

private:
	friend class ShellTreePresenterTestApi;

	void SetUpRootNodes(const std::vector<PidlAbsolute> &rootPidls);

	// TreeViewDelegate
	void OnNodeMiddleClicked(TreeViewNode *targetNode, const MouseEvent &event) override;
	void OnBeginDrag(TreeViewNode *targetNode) override;
	void OnBeginRightButtonDrag(TreeViewNode *targetNode) override;

	void StartDrag(TreeViewNode *targetNode);

	ShellTreeViewV2 *const m_view;
	Browser *const m_browser;
	ShellEntryCollection m_shellEntryCollection;
	ShellTreeViewAdapter m_adapter;
};
