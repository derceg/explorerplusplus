// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "TreeView.h"

class TreeViewTestApi
{
public:
	TreeViewTestApi(const TreeView *treeView);

	ConstRawTreeViewNodes GetAllNodesDepthFirst();
	std::wstring GetDisplayedNodeText(const TreeViewNode *node);
	HWND GetEditControl();
	bool IsNodeGhosted(const TreeViewNode *node);
	bool IsExpanderShown(const TreeViewNode *node);

private:
	void GetAllNodesDepthFirst(HTREEITEM firstSiblingHandle, ConstRawTreeViewNodes &nodes);

	const TreeView *const m_treeView;
};
