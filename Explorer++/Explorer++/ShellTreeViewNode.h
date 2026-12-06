// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "TreeViewNode.h"
#include "../Helper/ShellHelper.h"
#include "../Helper/WeakPtr.h"
#include "../Helper/WeakPtrFactory.h"
#include <boost/signals2.hpp>
#include <concurrencpp/concurrencpp.h>
#include <memory>
#include <optional>
#include <vector>

class IconFetcher;
class Runtime;
class ScopedStopSource;
class ShellEntry;

class ShellTreeViewNode : public TreeViewNode
{
public:
	ShellTreeViewNode(ShellEntry *shellEntry, const Runtime *runtime, IconFetcher *iconFetcher);
	~ShellTreeViewNode();

	// TreeViewNode
	std::wstring GetText() const override;
	std::optional<std::wstring> MaybeGetEditingText() const override;
	std::optional<int> GetIconIndex() const override;
	std::optional<int> GetOverlayIconIndex() const override;
	bool CanRename() const override;
	bool CanRemove() const override;
	bool IsGhosted() const override;
	bool IsFile() const override;
	bool GetMayLazyLoadChildren() const override;

	// Indicates whether the associated shell item was cut and placed on the clipboard.
	void SetCut(bool cut);

	ShellEntry *GetShellEntry();
	const ShellEntry *GetShellEntry() const;

private:
	void OnShellEntryRenamedOrUpdated();

	int DetermineIconIndex() const;
	static concurrencpp::null_result RetrieveUpdatedIcon(WeakPtr<ShellTreeViewNode> weakSelf);

	static concurrencpp::null_result CheckForSubFolders(WeakPtr<ShellTreeViewNode> weakSelf);

	ShellEntry *const m_shellEntry;
	const Runtime *const m_runtime;
	IconFetcher *const m_iconFetcher;
	mutable std::optional<ShellIconInfo> m_iconInfo;
	bool m_hasSubFolder = true;
	mutable bool m_subFolderCheckStarted = false;
	bool m_cut = false;
	std::unique_ptr<ScopedStopSource> m_scopedStopSource;
	std::vector<boost::signals2::scoped_connection> m_connections;

	WeakPtrFactory<ShellTreeViewNode> m_weakPtrFactory{ this };
};
