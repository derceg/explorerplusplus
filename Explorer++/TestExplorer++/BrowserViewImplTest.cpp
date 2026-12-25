// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "AddressBarView.h"
#include "BrowserTestBase.h"
#include "BrowserView.h"
#include "DisplayWindowView.h"
#include "FoldersPaneView.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellBrowserView.h"
#include "StatusBarView.h"
#include <gtest/gtest.h>

class BrowserViewImplTest : public BrowserTestBase
{
protected:
	BrowserViewImplTest() :
		BrowserTestBase(BrowserFake::ViewType::Real),
		m_browser(AddBrowser()),
		m_browserView(m_browser->GetView())
	{
	}

	BrowserFake *const m_browser;
	BrowserView *const m_browserView;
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
	auto *tab1 = m_browser->AddTab(L"c:\\");
	EXPECT_TRUE(tab1->GetShellBrowser()->GetView()->ContainsFocus());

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
}

TEST_F(BrowserViewImplTest, HiddenViewCannotReceiveFocus)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	auto *tab2 = m_browser->AddTab(L"d:\\");

	m_browser->GetActiveTabBar()->SelectTab(*tab1);
	ASSERT_TRUE(tab1->GetShellBrowser()->GetView()->ContainsFocus());

	// tab2 is hidden, so it shouldn't be possible for it to receive focus.
	tab2->GetShellBrowser()->GetView()->Focus();
	EXPECT_FALSE(tab2->GetShellBrowser()->GetView()->ContainsFocus());
	EXPECT_TRUE(tab1->GetShellBrowser()->GetView()->ContainsFocus());
}
