// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "TreeViewTestApi.h"
#include <wil/common.h>

TreeViewTestApi::TreeViewTestApi(const TreeView *treeView) : m_treeView(treeView)
{
}

ConstRawTreeViewNodes TreeViewTestApi::GetAllNodesDepthFirst()
{
	ConstRawTreeViewNodes nodes;
	GetAllNodesDepthFirst(TreeView_GetRoot(m_treeView->GetHWND()), nodes);
	return nodes;
}

void TreeViewTestApi::GetAllNodesDepthFirst(HTREEITEM firstSiblingHandle,
	ConstRawTreeViewNodes &nodes)
{
	for (auto siblingHandle = firstSiblingHandle; siblingHandle != nullptr;
		siblingHandle = TreeView_GetNextSibling(m_treeView->GetHWND(), siblingHandle))
	{
		nodes.push_back(m_treeView->GetNodeForHandle(siblingHandle));

		if (auto childHandle = TreeView_GetChild(m_treeView->GetHWND(), siblingHandle))
		{
			GetAllNodesDepthFirst(childHandle, nodes);
		}
	}
}

std::wstring TreeViewTestApi::GetDisplayedNodeText(const TreeViewNode *node)
{
	wchar_t text[260];

	TVITEM tvItem = {};
	tvItem.mask = TVIF_HANDLE | TVIF_TEXT;
	tvItem.hItem = m_treeView->GetHandleForNode(node);
	tvItem.pszText = text;
	tvItem.cchTextMax = std::size(text);
	auto res = TreeView_GetItem(m_treeView->GetHWND(), &tvItem);
	CHECK(res);

	return text;
}

HWND TreeViewTestApi::GetEditControl()
{
	return m_treeView->GetEditControl();
}

bool TreeViewTestApi::IsNodeGhosted(const TreeViewNode *node)
{
	UINT state =
		TreeView_GetItemState(m_treeView->GetHWND(), m_treeView->GetHandleForNode(node), TVIS_CUT);
	return WI_IsFlagSet(state, TVIS_CUT);
}

bool TreeViewTestApi::IsExpanderShown(const TreeViewNode *node)
{
	TVITEM tvItem = {};
	tvItem.mask = TVIF_HANDLE | TVIF_CHILDREN;
	tvItem.hItem = m_treeView->GetHandleForNode(node);
	auto res = TreeView_GetItem(m_treeView->GetHWND(), &tvItem);
	CHECK(res);
	return tvItem.cChildren != 0;
}
