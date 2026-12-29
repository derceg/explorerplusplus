// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellTreePresenter.h"
#include "BrowserFake.h"
#include "BrowserTestBase.h"
#include "PidlTestHelper.h"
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

TEST_F(ShellTreePresenterTest, InitialSelection)
{
	auto *fileSystem = m_shellContext.GetFileSystem();

	auto rootPidl = fileSystem->GetRoot();
	auto folderPidl = fileSystem->AddFolder(rootPidl, L"Folder");

	m_browser->AddTab(folderPidl);

	std::vector<PidlAbsolute> rootPidls = { rootPidl };
	ShellTreePresenter presenter(m_view, rootPidls, m_browser, &m_appServices);
	ShellTreePresenterTestApi presenterTestApi(&presenter);

	// Initially, the root node should be selected.
	EXPECT_EQ(presenterTestApi.GetSelectedPidl(), rootPidl);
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

class ShellTreePresenterSelectionTest : public ShellTreePresenterTest
{
protected:
	ShellTreePresenterSelectionTest() :
		m_rootPidl(m_shellContext.GetFileSystem()->GetRoot()),
		m_folder1Pidl(m_shellContext.GetFileSystem()->AddFolder(m_rootPidl, L"Folder 1")),
		m_folder2Pidl(m_shellContext.GetFileSystem()->AddFolder(m_rootPidl, L"Folder 2")),
		m_tab(m_browser->AddTab(m_folder1Pidl)),
		m_presenter(m_view, { m_rootPidl }, m_browser, &m_appServices),
		m_presenterTestApi(&m_presenter)
	{
		m_config.showFolders = true;
		m_config.synchronizeTreeview = true;

		m_browser->SetLifecycleState(Browser::LifecycleState::Main);
	}

	const PidlAbsolute m_rootPidl;
	const PidlAbsolute m_folder1Pidl;
	const PidlAbsolute m_folder2Pidl;
	Tab *const m_tab;
	ShellTreePresenter m_presenter;
	ShellTreePresenterTestApi m_presenterTestApi;
};

TEST_F(ShellTreePresenterSelectionTest, SelectionWhenStartupFinished)
{
	// Once the browser enters the main lifecycle state, the active folder should be selected.
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder1Pidl);
}

TEST_F(ShellTreePresenterSelectionTest, SelectionWhenSynchronizationEnabled)
{
	m_config.synchronizeTreeview = false;

	NavigateTab(m_tab, m_folder2Pidl);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder1Pidl);

	m_config.synchronizeTreeview = true;
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder2Pidl);
}

TEST_F(ShellTreePresenterSelectionTest, SelectionWhenFoldersPaneShown)
{
	m_config.showFolders = false;

	NavigateTab(m_tab, m_folder2Pidl);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder1Pidl);

	m_config.showFolders = true;
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder2Pidl);
}

TEST_F(ShellTreePresenterSelectionTest, SelectionAfterNavigation)
{
	NavigateTab(m_tab, m_folder2Pidl);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder2Pidl);

	// tab2 isn't selected, so navigations in that tab should be ignored.
	auto *tab2 = m_browser->AddTab(m_rootPidl);
	NavigateTab(tab2, m_folder1Pidl);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder2Pidl);
}

TEST_F(ShellTreePresenterSelectionTest, SelectionAfterTabSwitch)
{
	// The new tab isn't selected, so the treeview selection should remain unchanged.
	auto *tab2 = m_browser->AddTab(m_folder2Pidl);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder1Pidl);

	m_browser->GetActiveTabBar()->SelectTab(*tab2);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder2Pidl);

	m_browser->GetActiveTabBar()->SelectTab(*m_tab);
	EXPECT_EQ(m_presenterTestApi.GetSelectedPidl(), m_folder1Pidl);
}
