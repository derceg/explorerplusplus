// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellTreeViewNode.h"
#include "IconFetcher.h"
#include "RuntimeHelper.h"
#include "ShellEntry.h"
#include "../Helper/ScopedStopSource.h"
#include "../Helper/ShellHelper.h"

ShellTreeViewNode::ShellTreeViewNode(ShellEntry *shellEntry, const Runtime *runtime,
	IconFetcher *iconFetcher) :
	m_shellEntry(shellEntry),
	m_runtime(runtime),
	m_iconFetcher(iconFetcher),
	m_scopedStopSource(std::make_unique<ScopedStopSource>())
{
	CHECK(m_shellEntry->HasAttributes(SFGAO_FOLDER));

	m_connections.push_back(shellEntry->renamedSignal.AddObserver(
		std::bind_front(&ShellTreeViewNode::OnShellEntryRenamedOrUpdated, this)));
	m_connections.push_back(shellEntry->updatedSignal.AddObserver(
		std::bind_front(&ShellTreeViewNode::OnShellEntryRenamedOrUpdated, this)));
}

ShellTreeViewNode::~ShellTreeViewNode() = default;

std::wstring ShellTreeViewNode::GetText() const
{
	return GetDisplayNameWithFallback(m_shellEntry->GetPidl().Raw(), SHGDN_NORMAL);
}

std::optional<std::wstring> ShellTreeViewNode::MaybeGetEditingText() const
{
	std::wstring editingName;
	HRESULT hr = GetDisplayName(m_shellEntry->GetPidl().Raw(), SHGDN_FOREDITING, editingName);

	if (FAILED(hr))
	{
		return std::nullopt;
	}

	return editingName;
}

std::optional<int> ShellTreeViewNode::GetIconIndex() const
{
	if (!m_iconInfo)
	{
		m_iconInfo = ShellIconInfo{ DetermineIconIndex(), 0 };
	}

	return m_iconInfo->iconIndex;
}

std::optional<int> ShellTreeViewNode::GetOverlayIconIndex() const
{
	if (!m_iconInfo)
	{
		return std::nullopt;
	}

	return m_iconInfo->overlayIndex;
}

bool ShellTreeViewNode::CanRename() const
{
	return m_shellEntry->HasAttributes(SFGAO_CANRENAME);
}

bool ShellTreeViewNode::CanRemove() const
{
	return m_shellEntry->HasAttributes(SFGAO_CANDELETE);
}

bool ShellTreeViewNode::IsGhosted() const
{
	return m_shellEntry->HasAttributes(SFGAO_HIDDEN) || m_cut;
}

bool ShellTreeViewNode::IsFile() const
{
	return false;
}

bool ShellTreeViewNode::GetMayLazyLoadChildren() const
{
	if (m_shellEntry->AreChildrenLoaded())
	{
		return false;
	}

	if (!m_subFolderCheckStarted)
	{
		CheckForSubFolders(m_weakPtrFactory.GetMutableWeakPtr());

		m_subFolderCheckStarted = true;
	}

	return m_hasSubFolder;
}

void ShellTreeViewNode::SetCut(bool cut)
{
	if (cut == m_cut)
	{
		return;
	}

	m_cut = cut;
	NotifyUpdated();
}

ShellEntry *ShellTreeViewNode::GetShellEntry()
{
	return m_shellEntry;
}

const ShellEntry *ShellTreeViewNode::GetShellEntry() const
{
	return m_shellEntry;
}

void ShellTreeViewNode::OnShellEntryRenamedOrUpdated()
{
	// This will stop any in-progress icon or subfolder state requests.
	m_scopedStopSource = std::make_unique<ScopedStopSource>();

	m_iconInfo.reset();
	m_subFolderCheckStarted = false;

	NotifyUpdated();
}

int ShellTreeViewNode::DetermineIconIndex() const
{
	auto cachedIconIndex = m_iconFetcher->MaybeGetCachedIconIndex(m_shellEntry->GetPidl().Raw());
	int iconIndex;

	if (cachedIconIndex)
	{
		iconIndex = *cachedIconIndex;
	}
	else
	{
		iconIndex = m_iconFetcher->GetDefaultIconIndex(m_shellEntry->GetPidl().Raw());
	}

	// This is done unconditionally, to ensure that the icon overlay index is retrieved.
	RetrieveUpdatedIcon(m_weakPtrFactory.GetMutableWeakPtr());

	return iconIndex;
}

concurrencpp::null_result ShellTreeViewNode::RetrieveUpdatedIcon(
	WeakPtr<ShellTreeViewNode> weakSelf)
{
	auto pidl = weakSelf->m_shellEntry->GetPidl();
	auto *runtime = weakSelf->m_runtime;
	auto iconFetcher = weakSelf->m_iconFetcher;
	auto stopToken = weakSelf->m_scopedStopSource->GetToken();

	auto iconInfo = co_await iconFetcher->GetIconIndexAsync(pidl.Raw(), stopToken);

	if (!iconInfo)
	{
		co_return;
	}

	co_await ResumeOnUiThread(runtime);

	if (stopToken.stop_requested() || !weakSelf)
	{
		co_return;
	}

	if (iconInfo == weakSelf->m_iconInfo)
	{
		co_return;
	}

	weakSelf->m_iconInfo = iconInfo;

	weakSelf->NotifyUpdated();
}

concurrencpp::null_result ShellTreeViewNode::CheckForSubFolders(WeakPtr<ShellTreeViewNode> weakSelf)
{
	auto pidl = weakSelf->m_shellEntry->GetPidl();
	auto *runtime = weakSelf->m_runtime;
	auto stopToken = weakSelf->m_scopedStopSource->GetToken();

	co_await ResumeOnComStaThread(runtime);

	bool hasSubFolder = DoesItemHaveAttributes(pidl.Raw(), SFGAO_HASSUBFOLDER);

	co_await ResumeOnUiThread(runtime);

	if (stopToken.stop_requested() || !weakSelf)
	{
		co_return;
	}

	if (hasSubFolder == weakSelf->m_hasSubFolder)
	{
		co_return;
	}

	weakSelf->m_hasSubFolder = hasSubFolder;
	weakSelf->NotifyUpdated();
}
