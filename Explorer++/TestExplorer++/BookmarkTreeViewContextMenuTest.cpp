// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "Bookmarks/UI/BookmarkTreeViewContextMenu.h"
#include "AcceleratorManager.h"
#include "Bookmarks/BookmarkTree.h"
#include "MainResource.h"
#include "ResourceLoaderFake.h"
#include "RootMenuViewTestApi.h"
#include "TestMenuView.h"
#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace testing;

namespace
{

class BookmarkTreeViewContextMenuDelegateMock : public BookmarkTreeViewContextMenuDelegate
{
public:
	MOCK_METHOD(void, StartRenamingFolder, (BookmarkItem * folder), (override));
	MOCK_METHOD(void, CreateFolder, (BookmarkItem * parentFolder, size_t index), (override));
};

}

class BookmarkTreeViewContextMenuTest : public Test
{
protected:
	BookmarkTreeViewContextMenuTest() :
		m_bookmarkTree(&m_resourceLoader),
		m_targetFolder(m_bookmarkTree.AddBookmarkItem(m_bookmarkTree.GetBookmarksToolbarFolder(),
			std::make_unique<BookmarkItem>(L"Target folder"), 0)),
		m_contextMenu(&m_menuView, &m_acceleratorManager, &m_delegate, &m_bookmarkTree,
			m_targetFolder->GetWeakPtr(), &m_resourceLoader)
	{
	}

	ResourceLoaderFake m_resourceLoader;
	AcceleratorManager m_acceleratorManager;

	BookmarkTree m_bookmarkTree;
	BookmarkItem *m_targetFolder = nullptr;

	BookmarkTreeViewContextMenuDelegateMock m_delegate;

	TestMenuView m_menuView;
	BookmarkTreeViewContextMenu m_contextMenu;
};

TEST_F(BookmarkTreeViewContextMenuTest, Selection)
{
	EXPECT_CALL(m_delegate, StartRenamingFolder(m_targetFolder));
	RootMenuViewTestApi::SelectItem(&m_menuView, BookmarkTreeViewContextMenu::Item::Rename, false,
		false);

	EXPECT_CALL(m_delegate, CreateFolder(m_targetFolder, m_targetFolder->GetChildren().size()));
	RootMenuViewTestApi::SelectItem(&m_menuView, BookmarkTreeViewContextMenu::Item::NewFolder,
		false, false);

	MockFunction<void(const std::wstring &guid)> removedCallback;
	boost::signals2::scoped_connection connection =
		m_bookmarkTree.bookmarkItemRemovedSignal.AddObserver(removedCallback.AsStdFunction());

	EXPECT_CALL(removedCallback, Call(m_targetFolder->GetGUID()));
	RootMenuViewTestApi::SelectItem(&m_menuView, BookmarkTreeViewContextMenu::Item::Delete, false,
		false);
}

TEST_F(BookmarkTreeViewContextMenuTest, SelectionAfterTargetFolderDestroyed)
{
	m_bookmarkTree.RemoveBookmarkItem(m_targetFolder);

	EXPECT_CALL(m_delegate, StartRenamingFolder(_)).Times(0);
	RootMenuViewTestApi::SelectItem(&m_menuView, BookmarkTreeViewContextMenu::Item::Rename, false,
		false);
}
