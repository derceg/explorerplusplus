// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "AddressBarView.h"
#include "BrowserTestBase.h"
#include "BrowserView.h"
#include "BrowserViewImplTestApi.h"
#include "DisplayWindowView.h"
#include "FoldersPaneView.h"
#include "MainRebarView.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellBrowserView.h"
#include "ShellTreeViewV2.h"
#include "StatusBarView.h"
#include "../Helper/Rect.h"
#include <gtest/gtest.h>

class BrowserViewImplTest : public BrowserTestBase
{
protected:
	BrowserViewImplTest() :
		BrowserTestBase({ Feature::ShellTreeViewV2 }),
		m_browser(AddBrowser()),
		m_browserView(m_browser->GetView()),
		m_testApi(m_browserView)
	{
	}

	BrowserFake *const m_browser;
	BrowserViewImpl *const m_browserView;
	BrowserViewImplTestApi m_testApi;
};

TEST_F(BrowserViewImplTest, ListViewVisibility)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	auto *tab2 = m_browser->AddTab(L"d:\\");

	m_browser->GetActiveTabBar()->SelectTab(*tab1);
	EXPECT_TRUE(tab1->GetShellBrowser()->GetView()->IsVisibleInWindow());
	EXPECT_FALSE(tab2->GetShellBrowser()->GetView()->IsVisibleInWindow());

	m_browser->GetActiveTabBar()->SelectTab(*tab2);
	EXPECT_FALSE(tab1->GetShellBrowser()->GetView()->IsVisibleInWindow());
	EXPECT_TRUE(tab2->GetShellBrowser()->GetView()->IsVisibleInWindow());
}

TEST_F(BrowserViewImplTest, ChildViewVisibility)
{
	m_browser->AddTab(L"c:\\");

	m_browser->SetLifecycleState(Browser::LifecycleState::Main);

	struct ViewVisibility
	{
		ViewBase *view = nullptr;
		ValueWrapper<bool> *visibilityOption = nullptr;
	};

	ViewVisibility viewVisibilities[] = {
		{ m_browserView->GetFoldersPaneView(), &m_config.showFolders },
		{ m_browserView->GetDisplayWindowView(), &m_config.showDisplayWindow },
		{ m_browserView->GetStatusBarView(), &m_config.showStatusBar },
	};

	for (const auto &[view, visibilityOption] : viewVisibilities)
	{
		*visibilityOption = true;
		EXPECT_TRUE(view->IsVisibleInWindow());

		*visibilityOption = false;
		EXPECT_FALSE(view->IsVisibleInWindow());
	}
}

TEST_F(BrowserViewImplTest, NewTabFocus)
{
	m_browser->AddTab(L"c:\\");

	m_browser->SetLifecycleState(Browser::LifecycleState::Main);

	auto *addressBarView = m_browserView->GetAddressBarView();
	addressBarView->Focus();
	ASSERT_TRUE(addressBarView->ContainsFocus());

	auto *tab2 = m_browser->AddTab(L"d:\\", { .selected = true });
	EXPECT_TRUE(tab2->GetShellBrowser()->GetView()->ContainsFocus());
}

TEST_F(BrowserViewImplTest, FocusAfterTabSwitch)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	auto *tab2 = m_browser->AddTab(L"d:\\");

	m_browser->SetLifecycleState(Browser::LifecycleState::Main);

	m_browser->GetActiveTabBar()->SelectTab(*tab1);

	auto *addressBarView = m_browserView->GetAddressBarView();
	addressBarView->Focus();
	ASSERT_TRUE(addressBarView->ContainsFocus());

	m_browser->GetActiveTabBar()->SelectTab(*tab2);
	ASSERT_TRUE(tab2->GetShellBrowser()->GetView()->ContainsFocus());

	// The address bar was focused when tab1 was originally selected, so it should be re-focused
	// when tab1 is selected again.
	m_browser->GetActiveTabBar()->SelectTab(*tab1);
	EXPECT_TRUE(addressBarView->ContainsFocus());

	// In contrast, focus was assigned to the listview when tab2 was selected, so focus should
	// switch back to that.
	m_browser->GetActiveTabBar()->SelectTab(*tab2);
	EXPECT_TRUE(tab2->GetShellBrowser()->GetView()->ContainsFocus());

	addressBarView->Focus();
	ASSERT_TRUE(addressBarView->ContainsFocus());

	// The focus for tab2 was updated to the address bar, so that should be reflected when switching
	// away from and then back to the tab.
	m_browser->GetActiveTabBar()->SelectTab(*tab1);
	m_browser->GetActiveTabBar()->SelectTab(*tab2);
	EXPECT_TRUE(addressBarView->ContainsFocus());

	auto *shellTreeView = m_browserView->GetShellTreeView();
	shellTreeView->Focus();
	ASSERT_TRUE(shellTreeView->ContainsFocus());

	// Treeview focus shouldn't be considered when switching tabs. So, if the treeview has focus
	// when switching to another tab, the focus should be set to the listview when switching back.
	m_browser->GetActiveTabBar()->SelectTab(*tab1);
	m_browser->GetActiveTabBar()->SelectTab(*tab2);
	EXPECT_TRUE(tab2->GetShellBrowser()->GetView()->ContainsFocus());
}

TEST_F(BrowserViewImplTest, HiddenViewCannotReceiveFocus)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	auto *tab2 = m_browser->AddTab(L"d:\\");

	m_browser->SetLifecycleState(Browser::LifecycleState::Main);

	m_browser->GetActiveTabBar()->SelectTab(*tab1);
	tab1->GetShellBrowser()->GetView()->Focus();
	ASSERT_TRUE(tab1->GetShellBrowser()->GetView()->ContainsFocus());

	// tab2 is hidden, so it shouldn't be possible for it to receive focus.
	tab2->GetShellBrowser()->GetView()->Focus();
	EXPECT_FALSE(tab2->GetShellBrowser()->GetView()->ContainsFocus());
	EXPECT_TRUE(tab1->GetShellBrowser()->GetView()->ContainsFocus());
}

TEST_F(BrowserViewImplTest, RestoreFocusOnActivation)
{
	auto *tab = m_browser->AddTab(L"c:\\");

	m_browser->SetLifecycleState(Browser::LifecycleState::Main);

	// TODO: AddressBar typically makes this call. However, in the tests here, only the views are
	// available, the controllers aren't currently constructed. If the controllers become available,
	// this call should be removed and replaced with a call to set the focus to the address bar
	// view.
	m_browserView->OnTargetFocused(BrowserView::FocusTarget::AddressBar);

	SetFocus(nullptr);
	ASSERT_EQ(GetFocus(), nullptr);

	// When the browser window is activated, focus should be restored to the window that last had
	// focus.
	m_testApi.Activate();
	EXPECT_TRUE(m_browserView->GetAddressBarView()->ContainsFocus());

	m_browserView->OnTargetFocused(BrowserView::FocusTarget::ListView);

	SetFocus(nullptr);
	ASSERT_EQ(GetFocus(), nullptr);

	m_testApi.Activate();
	EXPECT_TRUE(tab->GetShellBrowser()->GetView()->ContainsFocus());

	m_browserView->OnTargetFocused(BrowserView::FocusTarget::TreeView);

	SetFocus(nullptr);
	ASSERT_EQ(GetFocus(), nullptr);

	m_testApi.Activate();
	EXPECT_TRUE(m_browserView->GetShellTreeView()->ContainsFocus());
}

class BrowserViewImplLayoutTest : public BrowserViewImplTest
{
protected:
	BrowserViewImplLayoutTest() : m_tab(m_browser->AddTab(L"c:\\"))
	{
		m_browser->SetLifecycleState(Browser::LifecycleState::Main);
	}

	Tab *const m_tab;
};

TEST_F(BrowserViewImplLayoutTest, MainRebarLayout)
{
	auto browserClientBounds = m_browserView->GetClientBounds();
	auto mainRebarBounds = m_browserView->GetMainRebarView()->GetBounds();

	// The main rebar should be anchored to the top of the browser window and span its width.
	EXPECT_EQ(mainRebarBounds.left, browserClientBounds.left);
	EXPECT_EQ(mainRebarBounds.right, browserClientBounds.right);
	EXPECT_EQ(mainRebarBounds.top, browserClientBounds.top);
}

TEST_F(BrowserViewImplLayoutTest, FoldersPaneLayout)
{
	m_config.showFolders = true;

	auto browserClientBounds = m_browserView->GetClientBounds();
	auto foldersPaneBounds = m_browserView->GetFoldersPaneView()->GetBounds();
	auto tabContentBounds = m_tab->GetShellBrowser()->GetView()->GetBounds();

	// The folders pane should be anchored to the left edge of the browser window and be immediately
	// followed by the tab contents on the right.
	EXPECT_EQ(foldersPaneBounds.left, browserClientBounds.left);
	EXPECT_GT(foldersPaneBounds.GetWidth(), 0);
	EXPECT_EQ(foldersPaneBounds.right, tabContentBounds.left);
}

TEST_F(BrowserViewImplLayoutTest, HidingFoldersPaneExpandsTabContents)
{
	m_config.showFolders = true;

	auto initialTabContentBounds = m_tab->GetShellBrowser()->GetView()->GetBounds();

	m_config.showFolders = false;

	auto browserClientBounds = m_browserView->GetClientBounds();
	auto updatedTabContentBounds = m_tab->GetShellBrowser()->GetView()->GetBounds();

	// When the folders pane is disabled, the contents of a tab should start from the left edge of
	// the browser window.
	EXPECT_LT(updatedTabContentBounds.left, initialTabContentBounds.left);
	EXPECT_EQ(updatedTabContentBounds.left, browserClientBounds.left);
	EXPECT_EQ(updatedTabContentBounds.right, initialTabContentBounds.right);
	EXPECT_EQ(updatedTabContentBounds.top, initialTabContentBounds.top);
	EXPECT_EQ(updatedTabContentBounds.bottom, initialTabContentBounds.bottom);
}

TEST_F(BrowserViewImplLayoutTest, TabContentLayoutWithoutSidePanels)
{
	m_config.showFolders = false;
	m_config.showDisplayWindow = false;

	auto browserClientBounds = m_browserView->GetClientBounds();
	auto tabContentBounds = m_tab->GetShellBrowser()->GetView()->GetBounds();

	// If there are no views on the left or the right, the tab contents should span the width of the
	// browser window.
	EXPECT_EQ(tabContentBounds.left, browserClientBounds.left);
	EXPECT_EQ(tabContentBounds.right, browserClientBounds.right);
}

TEST_F(BrowserViewImplLayoutTest, HorizontalDisplayWindowLayout)
{
	m_config.showStatusBar = true;
	m_config.showDisplayWindow = true;
	m_config.displayWindowVertical = false;

	auto browserClientBounds = m_browserView->GetClientBounds();
	auto displayWindowBounds = m_browserView->GetDisplayWindowView()->GetBounds();
	auto statusBarBounds = m_browserView->GetStatusBarView()->GetBounds();

	EXPECT_EQ(displayWindowBounds.left, browserClientBounds.left);
	EXPECT_EQ(displayWindowBounds.right, browserClientBounds.right);
	EXPECT_EQ(displayWindowBounds.bottom, statusBarBounds.top);
	EXPECT_GT(displayWindowBounds.GetHeight(), 0);
}

TEST_F(BrowserViewImplLayoutTest, VerticalDisplayWindowLayout)
{
	m_config.showDisplayWindow = true;
	m_config.displayWindowVertical = true;

	auto browserClientBounds = m_browserView->GetClientBounds();
	auto displayWindowBounds = m_browserView->GetDisplayWindowView()->GetBounds();
	auto tabContentBounds = m_tab->GetShellBrowser()->GetView()->GetBounds();

	EXPECT_EQ(displayWindowBounds.right, browserClientBounds.right);
	EXPECT_EQ(displayWindowBounds.left, tabContentBounds.right);
	EXPECT_GT(displayWindowBounds.GetWidth(), 0);
}

TEST_F(BrowserViewImplLayoutTest, StatusBarLayout)
{
	m_config.showStatusBar = true;

	auto browserClientBounds = m_browserView->GetClientBounds();
	auto statusBarBounds = m_browserView->GetStatusBarView()->GetBounds();

	// The status bar should be anchored to the bottom of the browser window and span its width.
	EXPECT_EQ(statusBarBounds.left, browserClientBounds.left);
	EXPECT_EQ(statusBarBounds.right, browserClientBounds.right);
	EXPECT_EQ(statusBarBounds.bottom, browserClientBounds.bottom);
	EXPECT_GT(statusBarBounds.GetHeight(), 0);
}
