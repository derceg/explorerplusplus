// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "ShellTreePresenter.h"
#include "BrowserFake.h"
#include "BrowserTestBase.h"
#include "ShellEntry.h"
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
		m_testApi(m_view)
	{
	}

	void VerifyViewItems(const ShellTreePresenter *presenter,
		const std::vector<PidlAbsolute> &expectedItems)
	{
		const auto treeViewItems = m_testApi.GetAllNodesDepthFirst();
		ASSERT_EQ(treeViewItems.size(), expectedItems.size());

		const auto *adaptor = presenter->GetAdaptorForTesting();

		for (const auto &[treeViewItem, expectedItem] :
			boost::combine(treeViewItems, expectedItems))
		{
			auto *shellEntry = adaptor->GetShellEntryForNode(treeViewItem);

			EXPECT_EQ(shellEntry->GetPidl(), expectedItem);
			EXPECT_EQ(m_testApi.GetDisplayedNodeText(treeViewItem),
				GetDisplayNameWithFallback(expectedItem.Raw(), SHGDN_NORMAL));
		}
	}

	BrowserFake *const m_browser;
	ShellTreeViewV2 *const m_view;
	TreeViewTestApi m_testApi;
};

TEST_F(ShellTreePresenterTest, InitialItems)
{
	auto *fileSystem = m_shellContext.GetFileSystem();

	auto root = fileSystem->GetRoot();
	auto folder2 = fileSystem->AddFolder(root, L"Folder 2");
	fileSystem->AddFile(root, L"File");
	auto folder1 = fileSystem->AddFolder(root, L"Folder 1");

	std::vector<PidlAbsolute> rootPidls = { root };
	ShellTreePresenter presenter(m_view, rootPidls, &m_appServices);

	VerifyViewItems(&presenter, { root, folder1, folder2 });
}
