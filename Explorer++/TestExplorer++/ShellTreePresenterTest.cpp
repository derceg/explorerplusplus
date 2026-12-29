// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellTreePresenter.h"
#include "BrowserFake.h"
#include "BrowserTestBase.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellEntry.h"
#include "ShellTreePresenterTestApi.h"
#include "ShellTreeViewNode.h"
#include "ShellTreeViewV2.h"
#include "TreeViewTestApi.h"
#include <boost/range/combine.hpp>
#include <gtest/gtest.h>

class ShellTreePresenterTest : public BrowserTestBase
{
protected:
	ShellTreePresenterTest() :
		BrowserTestBase({ Feature::ShellTreeViewV2 }),
		m_browser(AddBrowser()),
		m_view(m_browser->GetView()->GetShellTreeView()),
		m_viewTestApi(m_view)
	{
	}

	void VerifyViewItems(const ShellTreePresenterTestApi *presenterTestApi,
		const std::vector<PidlAbsolute> &expectedItems)
	{
		const auto treeViewItems = m_viewTestApi.GetAllNodesDepthFirst();
		ASSERT_EQ(treeViewItems.size(), expectedItems.size());

		const auto *adaptor = presenterTestApi->GetAdaptor();

		for (const auto &[treeViewItem, expectedItem] :
			boost::combine(treeViewItems, expectedItems))
		{
			auto *shellEntry = adaptor->GetShellEntryForNode(treeViewItem);

			EXPECT_EQ(shellEntry->GetPidl(), expectedItem);
			EXPECT_EQ(m_viewTestApi.GetDisplayedNodeText(treeViewItem),
				GetDisplayNameWithFallback(expectedItem.Raw(), SHGDN_NORMAL));
		}
	}

	BrowserFake *const m_browser;
	ShellTreeViewV2 *const m_view;
	TreeViewTestApi m_viewTestApi;
};

TEST_F(ShellTreePresenterTest, InitialItems)
{
	auto *fileSystem = m_shellContext.GetFileSystem();

	auto rootPidl = fileSystem->GetRoot();
	auto folder2Pidl = fileSystem->AddFolder(rootPidl, L"Folder 2");
	fileSystem->AddFile(rootPidl, L"File");
	auto folder1Pidl = fileSystem->AddFolder(rootPidl, L"Folder 1");

	std::vector<PidlAbsolute> rootPidls = { rootPidl };
	ShellTreePresenter presenter(m_view, rootPidls, m_browser, &m_appServices);
	ShellTreePresenterTestApi presenterTestApi(&presenter);

	VerifyViewItems(&presenterTestApi, { rootPidl, folder1Pidl, folder2Pidl });
}

TEST_F(ShellTreePresenterTest, SelectionWhenStartupFinished)
{
	auto *fileSystem = m_shellContext.GetFileSystem();

	auto rootPidl = fileSystem->GetRoot();
	auto folderPidl = fileSystem->AddFolder(rootPidl, L"Folder");

	m_browser->AddTab(folderPidl);

	std::vector<PidlAbsolute> rootPidls = { rootPidl };
	ShellTreePresenter presenter(m_view, rootPidls, m_browser, &m_appServices);
	ShellTreePresenterTestApi presenterTestApi(&presenter);

	// Initially, the root node should be selected.
	const auto *adaptor = presenterTestApi.GetAdaptor();
	const auto *rootShellEntry = presenterTestApi.GetShellEntryForPidl(rootPidl);
	EXPECT_EQ(m_view->GetSelectedNode(), adaptor->GetNodeForShellEntry(rootShellEntry));

	m_browser->SetLifecycleState(Browser::LifecycleState::Main);

	// Once the browser enters the main lifecycle state, the active folder should be selected.
	const auto *folderShellEntry = presenterTestApi.GetShellEntryForPidl(folderPidl);
	EXPECT_EQ(m_view->GetSelectedNode(), adaptor->GetNodeForShellEntry(folderShellEntry));
}

TEST_F(ShellTreePresenterTest, OnNodeMiddleClicked)
{
	m_browser->AddTab(L"c:\\");

	auto *fileSystem = m_shellContext.GetFileSystem();

	auto rootPidl = fileSystem->GetRoot();
	auto folderPidl = fileSystem->AddFolder(rootPidl, L"Folder");

	std::vector<PidlAbsolute> rootPidls = { rootPidl };
	ShellTreePresenter presenter(m_view, rootPidls, m_browser, &m_appServices);
	ShellTreePresenterTestApi presenterTestApi(&presenter);

	const auto *folderShellEntry = presenterTestApi.GetShellEntryForPidl(folderPidl);

	auto *delegate = presenterTestApi.GetDelegate();
	auto *adaptor = presenterTestApi.GetAdaptor();
	delegate->OnNodeMiddleClicked(adaptor->GetNodeForShellEntry(folderShellEntry),
		{ { 0, 0 }, false, false });
	ASSERT_EQ(m_browser->GetActiveTabBar()->GetNumTabs(), 2);

	const auto &tab2 = m_browser->GetActiveTabBar()->GetTabByIndex(1);
	EXPECT_EQ(tab2.GetShellBrowser()->GetDirectory(), folderPidl);
}
