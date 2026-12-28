// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "TreeViewAdapter.h"
#include <boost/signals2.hpp>
#include <wil/com.h>
#include <ShObjIdl.h>
#include <unordered_map>
#include <vector>

class IconFetcher;
class Runtime;
class ShellEntry;
class ShellEntryCollection;
class ShellTreeViewNode;

class ShellTreeViewAdapter : public TreeViewAdapter
{
public:
	ShellTreeViewAdapter(ShellEntryCollection *shellEntryCollection, const Runtime *runtime,
		IconFetcher *iconFetcher);

	// TreeViewAdapter
	void OnNodeExpanding(TreeViewNode *node) override;
	void OnNodeCollapsing(TreeViewNode *node) override;

	ShellEntry *GetShellEntryForNode(TreeViewNode *node);
	const ShellEntry *GetShellEntryForNode(const TreeViewNode *node) const;

	ShellTreeViewNode *GetNodeForShellEntry(const ShellEntry *shellEntry);
	const ShellTreeViewNode *GetNodeForShellEntry(const ShellEntry *shellEntry) const;

private:
	void AddNodesForTopLevelEntries();
	void AddNodesForEntryAndDescendants(ShellEntry *shellEntry);
	void AddNodeForEntry(ShellEntry *shellEntry);

	void OnShellEntryAdded(ShellEntry *shellEntry);
	void OnShellEntryRemoved(ShellEntry *shellEntry);

	// TreeViewAdapter
	std::weak_ordering CompareNodes(const TreeViewNode *first,
		const TreeViewNode *second) const override;

	TreeViewNode *GetParentNode(const ShellEntry *parentShellEntry);

	ShellEntryCollection *const m_shellEntryCollection;
	const Runtime *const m_runtime;
	IconFetcher *const m_iconFetcher;
	std::unordered_map<const ShellEntry *, ShellTreeViewNode *> m_shellEntryToNodeMap;
	wil::com_ptr_nothrow<IShellFolder> m_desktopFolder;
	std::vector<boost::signals2::scoped_connection> m_connections;
};
