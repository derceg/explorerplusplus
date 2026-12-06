// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellTreeViewAdapter.h"
#include "ShellEntry.h"
#include "ShellEntryCollection.h"
#include "ShellTreeViewNode.h"
#include <memory>

ShellTreeViewAdapter::ShellTreeViewAdapter(ShellEntryCollection *shellEntryCollection,
	const Runtime *runtime, IconFetcher *iconFetcher) :
	m_shellEntryCollection(shellEntryCollection),
	m_runtime(runtime),
	m_iconFetcher(iconFetcher)
{
	FAIL_FAST_IF_FAILED(SHGetDesktopFolder(&m_desktopFolder));

	m_connections.push_back(m_shellEntryCollection->entryAddedSignal.AddObserver(
		std::bind_front(&ShellTreeViewAdapter::OnShellEntryAdded, this)));
	m_connections.push_back(m_shellEntryCollection->entryRemovedSignal.AddObserver(
		std::bind_front(&ShellTreeViewAdapter::OnShellEntryRemoved, this)));

	AddNodesForTopLevelEntries();
}

void ShellTreeViewAdapter::OnNodeExpanding(TreeViewNode *node)
{
	auto *shellEntry = GetShellEntryForNode(node);
	shellEntry->LoadChildren();
}

void ShellTreeViewAdapter::OnNodeCollapsing(TreeViewNode *node)
{
	auto *shellEntry = GetShellEntryForNode(node);
	shellEntry->UnloadChildren();
}

void ShellTreeViewAdapter::AddNodesForTopLevelEntries()
{
	for (auto *topLevelEntry : m_shellEntryCollection->GetTopLevelEntries())
	{
		AddNodesForEntryAndDescendants(topLevelEntry);
	}
}

void ShellTreeViewAdapter::AddNodesForEntryAndDescendants(ShellEntry *shellEntry)
{
	for (auto *currentShellEntry : shellEntry->GetEntriesDepthFirst())
	{
		AddNodeForEntry(currentShellEntry);
	}
}

void ShellTreeViewAdapter::AddNodeForEntry(ShellEntry *shellEntry)
{
	auto node = std::make_unique<ShellTreeViewNode>(shellEntry, m_runtime, m_iconFetcher);

	auto [itr, didInsert] = m_shellEntryToNodeMap.insert({ shellEntry, node.get() });
	CHECK(didInsert);

	AddNode(GetParentNode(shellEntry->GetParent()), std::move(node));
}

void ShellTreeViewAdapter::OnShellEntryAdded(ShellEntry *shellEntry)
{
	AddNodesForEntryAndDescendants(shellEntry);
}

void ShellTreeViewAdapter::OnShellEntryRemoved(ShellEntry *shellEntry)
{
	RemoveNode(GetNodeForShellEntry(shellEntry));

	for (const auto *currentEntry : shellEntry->GetEntriesDepthFirst())
	{
		auto numErased = m_shellEntryToNodeMap.erase(currentEntry);
		CHECK_EQ(numErased, 1u);
	}
}

std::weak_ordering ShellTreeViewAdapter::CompareNodes(const TreeViewNode *first,
	const TreeViewNode *second) const
{
	const auto *firstShellEntry = GetShellEntryForNode(first);
	const auto *secondShellEntry = GetShellEntryForNode(second);

	if (!firstShellEntry->GetParent() && !secondShellEntry->GetParent())
	{
		return m_shellEntryCollection->GetTopLevelEntryIndex(firstShellEntry)
			<=> m_shellEntryCollection->GetTopLevelEntryIndex(secondShellEntry);
	}

	HRESULT hr = m_desktopFolder->CompareIDs(0, firstShellEntry->GetPidl().Raw(),
		secondShellEntry->GetPidl().Raw());

	if (FAILED(hr))
	{
		return std::weak_ordering::equivalent;
	}

	return static_cast<short>(HRESULT_CODE(hr)) <=> 0;
}

TreeViewNode *ShellTreeViewAdapter::GetParentNode(const ShellEntry *parentShellEntry)
{
	if (parentShellEntry)
	{
		return GetNodeForShellEntry(parentShellEntry);
	}

	return GetRoot();
}

ShellEntry *ShellTreeViewAdapter::GetShellEntryForNode(TreeViewNode *node)
{
	return const_cast<ShellEntry *>(std::as_const(*this).GetShellEntryForNode(node));
}

const ShellEntry *ShellTreeViewAdapter::GetShellEntryForNode(const TreeViewNode *node) const
{
	CHECK(!IsRoot(node));
	return static_cast<const ShellTreeViewNode *>(node)->GetShellEntry();
}

ShellTreeViewNode *ShellTreeViewAdapter::GetNodeForShellEntry(const ShellEntry *shellEntry)
{
	return const_cast<ShellTreeViewNode *>(std::as_const(*this).GetNodeForShellEntry(shellEntry));
}

const ShellTreeViewNode *ShellTreeViewAdapter::GetNodeForShellEntry(
	const ShellEntry *shellEntry) const
{
	auto itr = m_shellEntryToNodeMap.find(shellEntry);
	CHECK(itr != m_shellEntryToNodeMap.end());
	return itr->second;
}
